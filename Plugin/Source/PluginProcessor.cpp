/*
  ==============================================================================
    Axeia Vocal - PluginProcessor.cpp

    Real-time rules for everything reached from processBlock(): no allocation,
    no locks, no system calls. All memory is allocated in prepareToPlay().
  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace axeia
{

using FilterDesign = juce::dsp::IIR::ArrayCoefficients<float>;

namespace
{
    constexpr double twoPi = juce::MathConstants<double>::twoPi;

    float mix (float a, float b, float t) noexcept { return a + (b - a) * t; }

    /** Keeps filter frequencies valid at low sample rates. */
    float safeFrequency (double sampleRate, float hz) noexcept
    {
        return juce::jmin (hz, (float) (sampleRate * 0.45));
    }

    float onePoleCoefficient (double sampleRate, double seconds) noexcept
    {
        return (float) (1.0 - std::exp (-1.0 / (sampleRate * seconds)));
    }

    /** Gives both channels one shared second-order coefficient object, so that
        later updates can be written in place without allocating. */
    void prepareFilterPair (std::array<juce::dsp::IIR::Filter<float>, 2>& filters,
                            const juce::dsp::ProcessSpec& spec)
    {
        juce::dsp::IIR::Coefficients<float>::Ptr shared
            = new juce::dsp::IIR::Coefficients<float> (1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);

        for (auto& filter : filters)
        {
            filter.coefficients = shared;
            filter.prepare ({ spec.sampleRate, spec.maximumBlockSize, 1 });
        }
    }

    // Semitones above the root, one bit per note.
    constexpr std::array<int, 6> scaleMasks
    {
        0b111111111111, // Chromatic
        0b101010110101, // Major            0 2 4 5 7 9 11
        0b010110101101, // Natural Minor    0 2 3 5 7 8 10
        0b100110101101, // Harmonic Minor   0 2 3 5 7 8 11
        0b001010010101, // Major Pentatonic 0 2 4 7 9
        0b010010101001  // Minor Pentatonic 0 3 5 7 10
    };

    bool isInScale (int note, int key, int scale) noexcept
    {
        const auto degree = (((note - key) % 12) + 12) % 12;
        return ((scaleMasks[(size_t) scale] >> degree) & 1) != 0;
    }

    int findNearestNote (float note, int key, int scale) noexcept
    {
        const auto centre = juce::roundToInt (note);
        auto best = centre;
        auto bestDistance = 100.0f;

        for (int candidate = centre - 4; candidate <= centre + 4; ++candidate)
        {
            const auto distance = std::abs ((float) candidate - note);

            if (distance < bestDistance && isInScale (candidate, key, scale))
            {
                best = candidate;
                bestDistance = distance;
            }
        }

        return best;
    }
}

juce::StringArray getKeyNames()
{
    return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
}

juce::StringArray getScaleNames()
{
    return { "Chromatic", "Major", "Minor", "Harmonic Minor", "Major Pentatonic", "Minor Pentatonic" };
}

float getRetuneMs (float amount, const VocalDspSettings& dsp) noexcept
{
    constexpr auto slowest = 150.0f, hardTuneStart = 0.8f, hardTuneMs = 5.0f;

    // Natural at low settings, then hard tune from 80%, which reaches the preset's
    // own time (0 to 5 ms) at 100%.
    if (amount < hardTuneStart)
        return slowest * std::pow (hardTuneMs / slowest, amount / hardTuneStart);

    return mix (hardTuneMs, dsp.retuneMs, (amount - hardTuneStart) / (1.0f - hardTuneStart));
}

//==============================================================================
void RingBuffer::prepare (int minimumSize)
{
    const auto size = juce::nextPowerOfTwo (juce::jmax (8, minimumSize + 4));
    data.assign ((size_t) size, 0.0f);
    mask = size - 1;
    writeIndex = 0;
}

void RingBuffer::clear() noexcept
{
    std::fill (data.begin(), data.end(), 0.0f);
}

float RingBuffer::readLinear (float delaySamples) const noexcept
{
    const auto whole = (int) delaySamples;
    return mix (read (whole), read (whole + 1), delaySamples - (float) whole);
}

//==============================================================================
void PitchTracker::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    decimation = juce::jmax (1, juce::roundToInt (sampleRate / 12000.0));

    const auto decimatedRate = sampleRate / decimation;
    minLag = juce::jmax (2, (int) (decimatedRate / maxFrequency));
    maxLag = (int) std::ceil (decimatedRate / minFrequency) + 1;
    windowLength = (int) (decimatedRate * 0.016);
    hopSize = juce::jmax (1, (int) (sampleRate * 0.005));

    const auto frameLength = (windowLength + maxLag + 3) * decimation;
    history.prepare (juce::jmax (frameLength, (int) (5.0 * sampleRate / minFrequency))); // the shifter looks further back
    frame.assign ((size_t) frameLength, 0.0f);
    difference.assign ((size_t) maxLag + 2, 0.0f);

    lowpass.coefficients = new juce::dsp::IIR::Coefficients<float> (
        FilterDesign::makeLowPass (sampleRate, safeFrequency (sampleRate, 2000.0f)));
    lowpass.prepare ({ sampleRate, 1, 1 });
    reset();
}

void PitchTracker::reset() noexcept
{
    lowpass.reset();
    history.clear();
    hopCounter = 0;
    frequency = 0.0f;
}

bool PitchTracker::pushSample (float monoSample) noexcept
{
    history.push (lowpass.processSample (monoSample));

    if (++hopCounter < hopSize)
        return false;

    hopCounter = 0;
    analyse();
    return true;
}

void PitchTracker::analyse() noexcept
{
    const auto previousFrequency = frequency;
    frequency = 0.0f;

    for (size_t i = 0; i < frame.size(); ++i)
        frame[i] = history.read ((int) i);

    auto energy = 0.0f;

    for (int i = 0; i < windowLength; ++i)
        energy += juce::square (frame[(size_t) (i * decimation)]);

    if (energy < 1.0e-6f * (float) windowLength) // about -60 dBFS RMS
        return;

    // Coarse search on every n-th sample: cumulative mean normalised difference.
    auto runningSum = 0.0f;
    difference[0] = 1.0f;

    for (int lag = 1; lag <= maxLag + 1; ++lag)
    {
        auto sum = 0.0f;

        for (int i = 0; i < windowLength; ++i)
            sum += juce::square (frame[(size_t) (i * decimation)] - frame[(size_t) ((i + lag) * decimation)]);

        runningSum += sum;
        difference[(size_t) lag] = runningSum > 0.0f ? sum * (float) lag / runningSum : 1.0f;
    }

    constexpr auto startThreshold = 0.15f, holdThreshold = 0.35f;
    int coarseLag = 0;

    const auto findDipFrom = [this] (int lag) noexcept
    {
        while (lag < maxLag && difference[(size_t) lag + 1] < difference[(size_t) lag])
            ++lag;

        return lag;
    };

    for (int lag = minLag; lag <= maxLag && coarseLag == 0; ++lag)
        if (difference[(size_t) lag] < startThreshold)
            coarseLag = findDipFrom (lag);

    // Breathy or rough singing gives a weaker match. Once a note is running, accept
    // that too, as long as the pitch is close to the previous one.
    if (coarseLag == 0 && previousFrequency > 0.0f)
    {
        const auto previousLag = (float) (sampleRate / decimation) / previousFrequency;
        const auto first = juce::jmax (minLag, (int) (previousLag * 0.84f));
        const auto last  = juce::jmin (maxLag, (int) std::ceil (previousLag * 1.19f));
        auto bestDifference = holdThreshold;

        for (int lag = first; lag <= last; ++lag)
        {
            if (difference[(size_t) lag] < bestDifference)
            {
                bestDifference = difference[(size_t) lag];
                coarseLag = lag;
            }
        }
    }

    if (coarseLag == 0)
        return;

    // Fine search around the coarse result, at the full sample rate.
    const auto stride = juce::jmax (1, decimation / 4);
    const auto fineWindow = windowLength * decimation;

    const auto fineDifference = [&] (int lag) noexcept
    {
        auto sum = 0.0f;

        for (int i = 0; i < fineWindow; i += stride)
            sum += juce::square (frame[(size_t) i] - frame[(size_t) (i + lag)]);

        return sum;
    };

    const auto firstLag = (coarseLag - 1) * decimation;
    const auto lastLag  = (coarseLag + 1) * decimation;
    auto bestLag = firstLag;
    auto bestValue = fineDifference (firstLag);

    for (int lag = firstLag + 1; lag <= lastLag; ++lag)
    {
        const auto value = fineDifference (lag);

        if (value < bestValue)
        {
            bestValue = value;
            bestLag = lag;
        }
    }

    // Parabolic interpolation between whole-sample lags.
    const auto before = fineDifference (bestLag - 1);
    const auto after  = fineDifference (bestLag + 1);
    const auto curvature = before - 2.0f * bestValue + after;
    const auto offset = curvature > 1.0e-12f
                      ? juce::jlimit (-0.5f, 0.5f, 0.5f * (before - after) / curvature)
                      : 0.0f;

    frequency = (float) (sampleRate / ((double) bestLag + offset));
}

//==============================================================================
SincReader::SincReader()
{
    table.resize ((size_t) ((numPhases + 1) * numTaps));

    for (int phase = 0; phase <= numPhases; ++phase)
    {
        auto* row = table.data() + phase * numTaps;
        auto sum = 0.0;

        for (int tap = 0; tap < numTaps; ++tap)
        {
            // Distance from the read position, which lies between the two middle taps.
            const auto x = tap - (numTaps / 2 - 1) - (double) phase / numPhases;
            const auto sinc = std::abs (x) < 1.0e-9 ? 1.0 : std::sin (juce::MathConstants<double>::pi * x)
                                                                / (juce::MathConstants<double>::pi * x);
            const auto window = std::cos (juce::MathConstants<double>::halfPi * x / (numTaps / 2));
            const auto value = sinc * window * window;
            row[tap] = (float) value;
            sum += value;
        }

        for (int tap = 0; tap < numTaps; ++tap)
            row[tap] = (float) (row[tap] / sum);
    }
}

float SincReader::read (const RingBuffer& buffer, double delaySamples) const noexcept
{
    const auto whole = (int) delaySamples;
    const auto phase = (delaySamples - whole) * numPhases;
    const auto row = (int) phase;
    const auto fraction = (float) (phase - row);
    const auto* a = table.data() + row * numTaps;
    const auto* b = a + numTaps;
    const auto first = whole - (numTaps / 2 - 1);
    auto sum = 0.0f;

    for (int tap = 0; tap < numTaps; ++tap)
        sum += buffer.read (first + tap) * mix (a[tap], b[tap], fraction);

    return sum;
}

//==============================================================================
void PitchShifter::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    maxPeriod = sampleRate / 65.0;
    maxAge = 4.0 * maxPeriod;

    for (auto& buffer : buffers)
        buffer.prepare ((int) maxAge + 2 * SincReader::numTaps);

    reset();
}

void PitchShifter::reset() noexcept
{
    for (auto& buffer : buffers)
        buffer.clear();

    markerAge = newDelay = oldDelay = SincReader::minimumDelay + 1.0;
    voiced = false;
    newRate = oldRate = 1.0;
    grainPosition = 0.0;
    grainLength = sampleRate * 0.005;
}

double PitchShifter::findCycleOffset (const PitchTracker& tracker, double age, double expectedOffset,
                                      double inputPeriod) const noexcept
{
    // The detected period is a few milliseconds old, so the whole number of cycles is
    // refined here by matching the waveform around both positions.
    const auto& history = tracker.getHistory();
    const auto base = (int) age;
    const auto length = (int) inputPeriod;
    const auto stride = juce::jmax (1, tracker.getDecimation() / 4);
    const auto centre = juce::roundToInt (expectedOffset);
    const auto radius = juce::jmax (3, (int) std::ceil (0.07 * std::abs (expectedOffset)));
    const auto highest = history.getSize() - length - 2;

    const auto similarity = [&] (int offset) noexcept
    {
        const auto other = base - offset;

        if (other < 0 || other > highest || base > highest)
            return -1.0f;

        auto product = 0.0f, energy = 1.0e-9f;

        for (int i = 0; i < length; i += stride)
        {
            const auto y = history.read (other + i);
            product += history.read (base + i) * y;
            energy += y * y;
        }

        return product / std::sqrt (energy);
    };

    auto best = centre;
    auto bestSimilarity = similarity (centre);

    const auto search = [&] (int from, int to, int step) noexcept
    {
        for (int offset = from; offset <= to; offset += step)
        {
            const auto value = similarity (offset);

            if (value > bestSimilarity)
            {
                bestSimilarity = value;
                best = offset;
            }
        }
    };

    search (centre - radius, centre + radius, stride);

    if (stride > 1)
        search (best - stride + 1, best + stride - 1, 1);

    // No real match, or only a slope: trust the detector instead.
    if (bestSimilarity <= 0.0f || std::abs (best - centre) >= radius)
        return expectedOffset;

    const auto before = similarity (best - 1);
    const auto after = similarity (best + 1);
    const auto curvature = before - 2.0f * bestSimilarity + after;
    const auto fraction = curvature < -1.0e-12f ? juce::jlimit (-0.5f, 0.5f, 0.5f * (before - after) / curvature) : 0.0f;
    return (double) best + fraction;
}

void PitchShifter::startGrain (const PitchTracker& tracker, double lateness, double inputPeriod,
                               double outputPeriod, double formantRatio) noexcept
{
    oldDelay = newDelay;
    oldRate = newRate;

    // Everything below is worked out for the exact start time, which lies
    // "lateness" (less than one sample) in the past.
    auto startDelay = 0.0;

    if (inputPeriod > 0.0)
    {
        newRate = formantRatio;
        grainLength = juce::jlimit (8.0, maxPeriod * 1.5, outputPeriod);

        // A grain lasts two output periods and is loudest in the middle.
        const auto middle = newRate * grainLength;

        // Raised formants play faster than the input arrives, so they need a head start.
        const auto nearest = SincReader::minimumDelay + 1.0 + juce::jmax (0.0, newRate - 1.0) * 2.1 * grainLength;
        auto age = markerAge - lateness;

        if (! voiced)
        {
            // A new note: put the marker where the current position becomes a valid start.
            age = newDelay - middle;
            age += inputPeriod * std::ceil (juce::jmax (0.0, 1.0 - age) / inputPeriod);
            voiced = true;
        }
        else
        {
            // Move the marker to the most recent cycle that has been fully recorded.
            const auto numCycles = std::floor ((age - 2.0) / (inputPeriod * 1.08));

            if (numCycles > 0.0)
                age -= findCycleOffset (tracker, age, numCycles * inputPeriod, inputPeriod);
        }

        age = juce::jlimit (0.0, maxAge, age);
        markerAge = age + lateness;

        startDelay = age + middle;
        startDelay -= inputPeriod * std::floor ((startDelay - nearest) / inputPeriod);
        startDelay = juce::jlimit (nearest, maxAge, startDelay);
    }
    else
    {
        // Unvoiced: carry on from the same position, which is an exact pass-through.
        voiced = false;
        newRate = 1.0;
        grainLength = sampleRate * 0.005;
        startDelay = juce::jlimit ((double) SincReader::minimumDelay + 1.0, maxAge, newDelay);
    }

    newDelay = startDelay + (1.0 - newRate) * lateness;
    grainPosition = lateness;
}

void PitchShifter::process (float& left, float& right, const PitchTracker& tracker,
                            double inputPeriod, double outputPeriod, double formantRatio) noexcept
{
    buffers[0].push (left);
    buffers[1].push (right);

    markerAge += 1.0;
    newDelay += 1.0 - newRate;
    oldDelay += 1.0 - oldRate;
    grainPosition += 1.0;

    if (grainPosition >= grainLength)
        startGrain (tracker, juce::jmin (0.999, grainPosition - grainLength), inputPeriod, outputPeriod, formantRatio);

    // Only a safety net; normal operation stays inside these limits.
    const auto lowest = (double) SincReader::minimumDelay;
    newDelay = juce::jlimit (lowest, maxAge, newDelay);
    oldDelay = juce::jlimit (lowest, maxAge, oldDelay);

    const auto fade = (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi * grainPosition / grainLength));
    left  = mix (reader.read (buffers[0], oldDelay), reader.read (buffers[0], newDelay), fade);
    right = mix (reader.read (buffers[1], oldDelay), reader.read (buffers[1], newDelay), fade);
}

//==============================================================================
void TuneStage::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    tracker.prepare (sampleRate);
    shifter.prepare (sampleRate);
    prepareFilterPair (bodyFilter, spec);
    prepareFilterPair (formantFilter, spec);
    doubler.setMaximumDelayInSamples ((int) (sampleRate * 0.03) + 4);
    doubler.prepare (spec);
    reset();
}

void TuneStage::reset() noexcept
{
    tracker.reset();
    shifter.reset();

    for (auto* pair : { &bodyFilter, &formantFilter })
        for (auto& filter : *pair)
            filter.reset();

    doubler.reset();
    targetNote = -1;
    detectedNote = -1.0f;
    targetCorrection = correction = engage = 0.0f;
    toneAmount = -1.0f;
    lfoPhase = 0.0;
}

void TuneStage::updateCorrection (float amount, int key, int scale) noexcept
{
    const auto frequency = tracker.getFrequency();

    if (frequency <= 0.0f)
    {
        // Breaths and consonants pass through; the next note starts fresh.
        detectedNote = -1.0f;
        targetNote = -1;
        targetCorrection = correction = 0.0f;
        return;
    }

    detectedNote = 69.0f + 12.0f * std::log2 (frequency / 440.0f);
    const auto nearest = findNearestNote (detectedNote, key, scale);

    // Hysteresis stops the target flickering between two neighbouring notes.
    const auto keepCurrent = targetNote >= 0
                          && isInScale (targetNote, key, scale)
                          && std::abs ((float) targetNote - detectedNote)
                                 < std::abs ((float) nearest - detectedNote) + 0.15f;

    if (! keepCurrent)
        targetNote = nearest;

    // Depth reaches 100% at the middle of the knob; the rest only adds speed.
    const auto depth = juce::jmin (1.0f, amount * 2.0f);
    targetCorrection = juce::jlimit (-4.0f, 4.0f, ((float) targetNote - detectedNote) * depth);
}

void TuneStage::updateTone (float amount, const VocalDspSettings& dsp, int revision) noexcept
{
    if (std::abs (amount - toneAmount) < 1.0e-4f && revision == lastRevision)
        return;

    toneAmount = amount;
    lastRevision = revision;

    // Eases the first-formant region and lifts the "singer's formant".
    *bodyFilter[0].coefficients = FilterDesign::makePeakFilter (
        sampleRate, safeFrequency (sampleRate, 550.0f), 0.8f, juce::Decibels::decibelsToGain (-1.5f * amount));
    *formantFilter[0].coefficients = FilterDesign::makePeakFilter (
        sampleRate, safeFrequency (sampleRate, 2800.0f), 0.9f, juce::Decibels::decibelsToGain (dsp.formantDb * amount));
}

void TuneStage::process (float* left, float* right, int numSamples,
                         float amount, int key, int scale, bool stereoOutput,
                         const VocalDspSettings& dsp, int revision) noexcept
{
    updateTone (amount, dsp, revision);

    const auto retuneMs = getRetuneMs (amount, dsp);
    const auto retune = retuneMs > 0.05f ? onePoleCoefficient (sampleRate, retuneMs * 0.001) : 1.0f;
    auto inputPeriod = 0.0, outputPeriod = 0.0;
    const auto engageStep = (float) (1.0 / (0.02 * sampleRate));
    const auto engageTarget = amount > 0.001f ? 1.0f : 0.0f;

    const auto lfo = (float) std::sin (lfoPhase);
    const auto lfoDepth = (float) (sampleRate * 0.0009); // about +/- 7 cents of detune
    const auto doubleLeft  = (float) (sampleRate * 0.011) + lfoDepth * lfo;
    const auto doubleRight = (float) (sampleRate * 0.017) - lfoDepth * lfo;
    const auto doubleGain = stereoOutput ? dsp.doublerMix * amount : 0.0f;
    const auto formantRatio = std::exp2 ((double) (dsp.formantShift * amount) / 12.0);

    lfoPhase += twoPi * 0.7 * numSamples / sampleRate;

    if (lfoPhase >= twoPi)
        lfoPhase -= twoPi;

    for (int i = 0; i < numSamples; ++i)
    {
        const auto newEstimate = tracker.pushSample (0.5f * (left[i] + right[i]));

        if (newEstimate)
            updateCorrection (amount, key, scale);

        correction += (targetCorrection - correction) * retune;

        // Once per chunk is often enough, except right after a new estimate.
        if (i == 0 || newEstimate)
        {
            const auto frequency = tracker.getFrequency();
            inputPeriod = frequency > 0.0f ? sampleRate / frequency : 0.0;
            outputPeriod = inputPeriod / std::exp2 ((double) correction / 12.0);
        }

        // Runs all the time so that its buffer is already full when TUNE is raised.
        auto l = left[i], r = right[i];
        shifter.process (l, r, tracker, inputPeriod, outputPeriod, formantRatio);

        engage = engageTarget > engage ? juce::jmin (engageTarget, engage + engageStep)
                                       : juce::jmax (engageTarget, engage - engageStep);
        l = mix (left[i], l, engage);
        r = mix (right[i], r, engage);

        l = formantFilter[0].processSample (bodyFilter[0].processSample (l));
        r = formantFilter[1].processSample (bodyFilter[1].processSample (r));

        const auto mid = 0.5f * (l + r);
        doubler.pushSample (0, mid);
        doubler.pushSample (1, mid);
        left[i]  = l + doubleGain * doubler.popSample (0, doubleLeft);
        right[i] = r + doubleGain * doubler.popSample (1, doubleRight);
    }
}

//==============================================================================
void CleanupStage::prepare (const juce::dsp::ProcessSpec& spec)
{
    highpass.prepare (spec);
    highpass.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    highpass.setCutoffFrequency (20.0f);

    crossover.prepare (spec);
    crossover.setCutoffFrequency (safeFrequency (spec.sampleRate, 5500.0f));

    const juce::dsp::ProcessSpec mono { spec.sampleRate, spec.maximumBlockSize, 1 };

    for (auto* envelope : { &sibilanceEnvelope, &fullEnvelope })
    {
        envelope->prepare (mono);
        envelope->setAttackTime (1.0f);
        envelope->setReleaseTime (40.0f);
    }

    reset();
}

void CleanupStage::reset() noexcept
{
    highpass.reset();
    crossover.reset();
    sibilanceEnvelope.reset();
    fullEnvelope.reset();
    lastAmount = -1.0f;
}

void CleanupStage::process (float* left, float* right, int numSamples, float amount,
                            const VocalDspSettings& dsp, int revision) noexcept
{
    if (std::abs (amount - lastAmount) > 1.0e-4f || revision != lastRevision)
    {
        lastAmount = amount;
        lastRevision = revision;

        // 20 Hz up to the preset's cutoff, kept low over the first half of the knob.
        highpass.setCutoffFrequency (20.0f * std::pow (dsp.highpassHz / 20.0f, std::pow (amount, 1.5f)));
    }

    const auto maxReductionDb = dsp.deEssDb * amount;

    for (int i = 0; i < numSamples; ++i)
    {
        float lowL, highL, lowR, highR;
        crossover.processSample (0, highpass.processSample (0, left[i]),  lowL, highL);
        crossover.processSample (1, highpass.processSample (1, right[i]), lowR, highR);

        // Compares the sibilance band with the whole signal, so the de-esser
        // behaves the same for quiet and loud singers.
        const auto sibilance = sibilanceEnvelope.processSample (0, juce::jmax (std::abs (highL), std::abs (highR)));
        const auto full = fullEnvelope.processSample (0, juce::jmax (std::abs (lowL + highL), std::abs (lowR + highR)));

        auto gain = 1.0f;

        if (maxReductionDb > 0.0f && full > 1.0e-4f)
        {
            const auto balanceDb = juce::Decibels::gainToDecibels (sibilance / full);
            const auto reductionDb = juce::jlimit (0.0f, maxReductionDb, balanceDb + 10.0f);
            gain = juce::Decibels::decibelsToGain (-reductionDb);
        }

        left[i]  = lowL + highL * gain;
        right[i] = lowR + highR * gain;
    }
}

//==============================================================================
void ToneStage::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    prepareFilterPair (warmth, spec);
    prepareFilterPair (presence, spec);
    prepareFilterPair (air, spec);

    for (auto* filter : { &phoneHighpass, &phoneLowpass })
        filter->prepare (spec);

    phoneHighpass.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    phoneHighpass.setCutoffFrequency (700.0f);
    phoneLowpass.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    phoneLowpass.setCutoffFrequency (safeFrequency (sampleRate, 3400.0f));

    dcBlocker.prepare (spec);
    dcBlocker.setType (juce::dsp::FirstOrderTPTFilterType::highpass);
    dcBlocker.setCutoffFrequency (15.0f);

    levelFollower.prepare ({ sampleRate, spec.maximumBlockSize, 1 });
    levelFollower.setAttackTime (0.5f);
    levelFollower.setReleaseTime (180.0f);

    tapeFilter.prepare (spec);
    tapeFilter.setType (juce::dsp::FirstOrderTPTFilterType::lowpass);
    tapeFilter.setCutoffFrequency (safeFrequency (sampleRate, 5000.0f));
    reset();
}

void ToneStage::reset() noexcept
{
    for (auto* pair : { &warmth, &presence, &air })
        for (auto& filter : *pair)
            filter.reset();

    phoneHighpass.reset();
    phoneLowpass.reset();
    dcBlocker.reset();
    levelFollower.reset();
    tapeFilter.reset();
    lastAmount = -1.0f;
}

void ToneStage::updateFilters (float amount, const VocalDspSettings& dsp, int revision) noexcept
{
    if (std::abs (amount - lastAmount) < 1.0e-4f && revision == lastRevision)
        return;

    lastAmount = amount;
    lastRevision = revision;

    *warmth[0].coefficients = FilterDesign::makePeakFilter (
        sampleRate, safeFrequency (sampleRate, 200.0f), 0.7f, juce::Decibels::decibelsToGain (dsp.warmthDb * amount));
    *presence[0].coefficients = FilterDesign::makePeakFilter (
        sampleRate, safeFrequency (sampleRate, 4000.0f), 0.7f, juce::Decibels::decibelsToGain (dsp.presenceDb * amount));
    *air[0].coefficients = FilterDesign::makeHighShelf (
        sampleRate, safeFrequency (sampleRate, 10000.0f), 0.7f, juce::Decibels::decibelsToGain (dsp.airDb * amount));
}

void ToneStage::process (float* left, float* right, int numSamples, float amount,
                         const VocalDspSettings& dsp, int revision) noexcept
{
    updateFilters (amount, dsp, revision);

    const auto phone = dsp.phoneMix * amount;
    const auto fullDrive = dsp.saturationDrive * amount;

    const auto equalise = [&] (size_t channel, float x) noexcept
    {
        x = air[channel].processSample (presence[channel].processSample (warmth[channel].processSample (x)));

        // Telephone: fades from the full range to a 700 Hz - 3.4 kHz band. The top end
        // fades later than the low end, so that moderate settings keep their air.
        const auto withoutLows = phoneHighpass.processSample ((int) channel, x);
        const auto band = phoneLowpass.processSample ((int) channel, withoutLows);
        return x + phone * (1.6f * band - x + (1.0f - phone) * (withoutLows - band));
    };

    for (int i = 0; i < numSamples; ++i)
    {
        std::array<float, 2> samples { equalise (0, left[i]), equalise (1, right[i]) };

        // Driving relative to the voice's own level gives quiet and loud recordings
        // the same amount of grit. Background noise below about -55 dB is left alone.
        const auto level = levelFollower.processSample (0, juce::jmax (std::abs (samples[0]), std::abs (samples[1]), 1.0e-6f));
        const auto drive = fullDrive * juce::jmin (1.0f, level * 560.0f);

        if (drive > 0.01f)
        {
            constexpr auto bias = 0.25f; // asymmetry adds even harmonics, like tape and tubes
            const auto offset = std::tanh (bias * drive);
            const auto scale = level / (std::tanh (drive * (1.0f + bias)) - offset);

            for (int channel = 0; channel < 2; ++channel)
            {
                // Only content below about 5 kHz is saturated, which keeps aliasing
                // low without oversampling, since that would add latency.
                auto& x = samples[(size_t) channel];
                const auto low = tapeFilter.processSample (channel, x);
                const auto shaped = scale * (std::tanh (drive * (low / level + bias)) - offset);
                x += dcBlocker.processSample (channel, shaped - low);
            }
        }
        else
        {
            for (int channel = 0; channel < 2; ++channel)
            {
                tapeFilter.processSample (channel, samples[(size_t) channel]);
                samples[(size_t) channel] += dcBlocker.processSample (channel, 0.0f);
            }
        }

        left[i]  = samples[0];
        right[i] = samples[1];
    }
}

//==============================================================================
void CompressorStage::prepare (const juce::dsp::ProcessSpec& spec)
{
    envelope.prepare ({ spec.sampleRate, spec.maximumBlockSize, 1 });
    reset();
}

void CompressorStage::reset() noexcept
{
    envelope.reset();
    gainReduction = 0.0f;
    lastRevision = -1;
}

void CompressorStage::process (float* left, float* right, int numSamples, float amount,
                               const VocalDspSettings& dsp, int revision) noexcept
{
    if (revision != lastRevision)
    {
        lastRevision = revision;
        envelope.setAttackTime (dsp.attackMs);
        envelope.setReleaseTime (dsp.releaseMs);
    }

    constexpr auto knee = 10.0f;
    const auto threshold = mix (-12.0f, dsp.thresholdDb, amount);
    const auto slope = 1.0f - 1.0f / mix (1.0f, dsp.ratio, juce::jmin (1.0f, amount * 1.5f)); // full ratio from 67%
    const auto makeup = juce::Decibels::decibelsToGain (-threshold * slope * 0.44f);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto level = envelope.processSample (0, juce::jmax (std::abs (left[i]), std::abs (right[i])));
        const auto over = juce::Decibels::gainToDecibels (level) - threshold;

        // Quadratic soft knee.
        if (over <= -0.5f * knee)       gainReduction = 0.0f;
        else if (over >= 0.5f * knee)   gainReduction = slope * over;
        else                            gainReduction = slope * juce::square (over + 0.5f * knee) / (2.0f * knee);

        const auto gain = makeup * juce::Decibels::decibelsToGain (-gainReduction);
        left[i]  *= gain;
        right[i] *= gain;
    }
}

//==============================================================================
void ReverbStage::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    static constexpr std::array<double, numLines> lineMs { 29.7, 37.1, 41.1, 43.7, 53.3, 59.9, 67.1, 73.3 };
    static constexpr std::array<std::array<double, numDiffusers>, 2> diffuserMs
    { {
        { 4.77, 3.59, 12.73, 9.31 },
        { 4.91, 3.43, 12.11, 9.73 }
    } };

    const auto toSamples = [this] (double ms) { return ms * 0.001 * sampleRate; };

    preDelayLength = juce::jmax (1, (int) toSamples (18.0));
    modulationDepth = (float) toSamples (0.15);

    for (size_t channel = 0; channel < 2; ++channel)
    {
        preDelay[channel].prepare (preDelayLength);

        for (size_t i = 0; i < numDiffusers; ++i)
        {
            diffuserLengths[channel][i] = juce::jmax (1, (int) toSamples (diffuserMs[channel][i]));
            diffusers[channel][i].prepare (diffuserLengths[channel][i]);
        }
    }

    for (size_t i = 0; i < numLines; ++i)
    {
        lineLengths[i] = (float) toSamples (lineMs[i]);
        lines[i].prepare ((int) (lineLengths[i] + modulationDepth) + 2);
    }

    inputHighpass.prepare (spec);
    inputHighpass.setType (juce::dsp::FirstOrderTPTFilterType::highpass);
    inputHighpass.setCutoffFrequency (200.0f);

    reset();
}

void ReverbStage::reset() noexcept
{
    for (auto& buffer : preDelay)
        buffer.clear();

    for (auto& channel : diffusers)
        for (auto& buffer : channel)
            buffer.clear();

    for (auto& buffer : lines)
        buffer.clear();

    inputHighpass.reset();
    damping.fill (0.0f);
    lastAmount = -1.0f;
    lfoPhase = 0.0;
}

void ReverbStage::process (const float* inLeft, const float* inRight,
                           float* wetLeft, float* wetRight, int numSamples, float amount,
                           const VocalDspSettings& dsp, int revision) noexcept
{
    if (std::abs (amount - lastAmount) > 1.0e-4f || revision != lastRevision)
    {
        lastAmount = amount;
        lastRevision = revision;
        dampingCoefficient = (float) (1.0 - std::exp (-twoPi * safeFrequency (sampleRate, dsp.reverbToneHz) / sampleRate));

        // From a short plate (a third of the preset's decay) to the full hall.
        const auto decaySeconds = dsp.reverbSeconds * mix (1.0f / 3.0f, 1.0f, amount);

        for (size_t i = 0; i < numLines; ++i)
            feedback[i] = std::pow (10.0f, -3.0f * lineLengths[i] / (decaySeconds * (float) sampleRate));
    }

    std::array<float, numLines> delays;

    for (size_t i = 0; i < numLines; ++i)
        delays[i] = lineLengths[i] - 1.0f
                  + modulationDepth * (float) std::sin (lfoPhase + twoPi * (double) i / numLines);

    lfoPhase += twoPi * 0.7 * numSamples / sampleRate;

    if (lfoPhase >= twoPi)
        lfoPhase -= twoPi;

    const auto wetGain = 0.5f * amount;

    for (int n = 0; n < numSamples; ++n)
    {
        std::array<float, 2> input { inputHighpass.processSample (0, inLeft[n]),
                                     inputHighpass.processSample (1, inRight[n]) };

        for (size_t channel = 0; channel < 2; ++channel)
        {
            preDelay[channel].push (input[channel]);
            auto x = preDelay[channel].read (preDelayLength);

            for (size_t i = 0; i < numDiffusers; ++i)
            {
                constexpr auto g = 0.65f;
                const auto delayed = diffusers[channel][i].read (diffuserLengths[channel][i] - 1);
                const auto v = x - g * delayed;
                diffusers[channel][i].push (v);
                x = delayed + g * v;
            }

            input[channel] = x;
        }

        std::array<float, numLines> taps;
        auto sum = 0.0f;

        for (size_t i = 0; i < numLines; ++i)
        {
            damping[i] += (lines[i].readLinear (delays[i]) - damping[i]) * dampingCoefficient;
            taps[i] = damping[i];
            sum += taps[i] * feedback[i];
        }

        // Householder feedback matrix: lossless mixing between all lines.
        for (size_t i = 0; i < numLines; ++i)
            lines[i].push (0.5f * input[i % 2] + taps[i] * feedback[i] - sum * (2.0f / numLines));

        wetLeft[n]  = wetGain * (taps[0] - taps[2] + taps[4] - taps[6]);
        wetRight[n] = wetGain * (taps[1] - taps[3] + taps[5] - taps[7]);
    }
}

//==============================================================================
void PingPongStage::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    line.setMaximumDelayInSamples ((int) (maxDelaySeconds * sampleRate) + 4);
    line.prepare (spec);

    lowpass.prepare (spec);
    lowpass.setType (juce::dsp::FirstOrderTPTFilterType::lowpass);
    lowpass.setCutoffFrequency (safeFrequency (sampleRate, 4500.0f));

    highpass.prepare (spec);
    highpass.setType (juce::dsp::FirstOrderTPTFilterType::highpass);
    highpass.setCutoffFrequency (200.0f);

    delaySamples.reset (sampleRate, 0.2);
    reset();
}

void PingPongStage::reset() noexcept
{
    line.reset();
    lowpass.reset();
    highpass.reset();
    snapToTempo = true;
}

void PingPongStage::process (const float* inLeft, const float* inRight,
                             float* wetLeft, float* wetRight, int numSamples,
                             float amount, double bpm, const VocalDspSettings& dsp) noexcept
{
    // Halved at very slow tempos so that it always fits the buffer.
    auto seconds = dsp.delayBeats * 60.0 / bpm;

    while (seconds > maxDelaySeconds)
        seconds *= 0.5;

    const auto target = (float) (seconds * sampleRate);

    if (snapToTempo)
    {
        delaySamples.setCurrentAndTargetValue (target);
        snapToTempo = false;
    }
    else
    {
        delaySamples.setTargetValue (target);
    }

    const auto feedbackGain = dsp.delayFeedback * mix (0.5f, 1.0f, amount);
    const auto wetGain = 0.6f * amount;

    for (int n = 0; n < numSamples; ++n)
    {
        const auto time = delaySamples.getNextValue();
        const auto tapL = line.popSample (0, time);
        const auto tapR = line.popSample (1, time);

        // The input enters on the left, then each repeat crosses to the other side.
        const auto input = 0.5f * (inLeft[n] + inRight[n]);
        line.pushSample (0, input + feedbackGain * highpass.processSample (0, lowpass.processSample (0, tapR)));
        line.pushSample (1, highpass.processSample (1, lowpass.processSample (1, tapL)));

        wetLeft[n]  = wetGain * tapL;
        wetRight[n] = wetGain * tapR;
    }
}

//==============================================================================
void ThrowDucker::prepare (const juce::dsp::ProcessSpec& spec)
{
    const juce::dsp::ProcessSpec mono { spec.sampleRate, spec.maximumBlockSize, 1 };
    fastEnvelope.prepare (mono);
    fastEnvelope.setAttackTime (8.0f);
    fastEnvelope.setReleaseTime (160.0f);
    slowEnvelope.prepare (mono);
    slowEnvelope.setAttackTime (30.0f);
    slowEnvelope.setReleaseTime (4000.0f);
    reset();
}

void ThrowDucker::reset() noexcept
{
    fastEnvelope.reset();
    slowEnvelope.reset();
}

void ThrowDucker::process (const float* left, const float* right, float* gains, int numSamples, float amount) noexcept
{
    for (int i = 0; i < numSamples; ++i)
    {
        const auto input = juce::jmax (std::abs (left[i]), std::abs (right[i]));
        const auto now = fastEnvelope.processSample (0, input);
        const auto usual = juce::jmax (1.0e-3f, slowEnvelope.processSample (0, input));

        // 1 while the voice is at its usual level, 0 in the gaps.
        const auto presence = juce::jlimit (0.0f, 1.0f, now / usual * 1.6f - 0.15f);
        gains[i] = 1.0f - 0.85f * amount * presence;
    }
}

//==============================================================================
void OutputLimiter::prepare (double sampleRate) noexcept
{
    releaseCoefficient = onePoleCoefficient (sampleRate, 0.08);
    reset();
}

void OutputLimiter::process (float* left, float* right, int numSamples) noexcept
{
    for (int i = 0; i < numSamples; ++i)
    {
        const auto peak = juce::jmax (std::abs (left[i]), std::abs (right[i]));
        const auto needed = peak > ceiling ? ceiling / peak : 1.0f;

        gain = juce::jmin (needed, gain + (1.0f - gain) * releaseCoefficient);

        // The clamp only removes floating-point rounding error.
        left[i]  = juce::jlimit (-ceiling, ceiling, left[i] * gain);
        right[i] = juce::jlimit (-ceiling, ceiling, right[i] * gain);
    }
}

} // namespace axeia

//==============================================================================
AxeiaVocalAudioProcessor::AxeiaVocalAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AxeiaVocalState", createParameterLayout())
{
    namespace ID = axeia::ParamID;

    macroValues[tuneMacro]        = apvts.getRawParameterValue (ID::tune);
    macroValues[clarityMacro]     = apvts.getRawParameterValue (ID::clarity);
    macroValues[compressionMacro] = apvts.getRawParameterValue (ID::compression);
    macroValues[reverbMacro]      = apvts.getRawParameterValue (ID::reverb);
    macroValues[delayMacro]       = apvts.getRawParameterValue (ID::delay);

    keyValue        = apvts.getRawParameterValue (ID::key);
    scaleValue      = apvts.getRawParameterValue (ID::scale);
    bypassValue     = apvts.getRawParameterValue (ID::bypass);
    bypassParameter = apvts.getParameter (ID::bypass);

    storeDspTarget ({});
    setLatencySamples (0);
}

AxeiaVocalAudioProcessor::~AxeiaVocalAudioProcessor()
{
    cancelPendingUpdate();
}

juce::AudioProcessorValueTreeState::ParameterLayout AxeiaVocalAudioProcessor::createParameterLayout()
{
    namespace ID = axeia::ParamID;
    constexpr int versionHint = 1; // required by Audio Units

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    const auto addMacro = [&] (const char* id, const char* name, float defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, versionHint }, name,
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), defaultValue,
            juce::AudioParameterFloatAttributes().withLabel ("%")));
    };

    addMacro (ID::tune,        "Tune",        30.0f);
    addMacro (ID::clarity,     "Clarity",     40.0f);
    addMacro (ID::compression, "Compression", 40.0f);
    addMacro (ID::reverb,      "Reverb",      20.0f);
    addMacro (ID::delay,       "Delay",       10.0f);

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ID::key, versionHint }, "Key", axeia::getKeyNames(), 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ID::scale, versionHint }, "Scale", axeia::getScaleNames(), 2)); // Minor
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ID::bypass, versionHint }, "Bypass", false));

    return layout;
}

//==============================================================================
bool AxeiaVocalAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mono   = juce::AudioChannelSet::mono();
    const auto stereo = juce::AudioChannelSet::stereo();
    const auto input  = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();

    return (input == mono && (output == mono || output == stereo))
        || (input == stereo && output == stereo);
}

void AxeiaVocalAudioProcessor::prepareToPlay (double sampleRate, int)
{
    // Audio is always handled as stereo in chunks of controlBlockSize, so any
    // host block size works, including blocks larger than announced.
    const juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) axeia::controlBlockSize, 2 };

    tuneStage.prepare (spec);
    cleanupStage.prepare (spec);
    toneStage.prepare (spec);
    compressorStage.prepare (spec);
    reverbStage.prepare (spec);
    pingPongStage.prepare (spec);
    throwDucker.prepare (spec);
    limiter.prepare (sampleRate);

    for (size_t i = 0; i < numMacros; ++i)
    {
        macros[i].reset (sampleRate, 0.05);
        macros[i].setCurrentAndTargetValue (macroValues[i]->load() * 0.01f);
    }

    updateDsp (0, true);

    bypassMix.reset (sampleRate, 0.02);
    bypassMix.setCurrentAndTargetValue (bypassValue->load() > 0.5f ? 1.0f : 0.0f);
    stagesAreClear = true;
}

void AxeiaVocalAudioProcessor::releaseResources() {}

void AxeiaVocalAudioProcessor::reset()
{
    resetStages();
}

void AxeiaVocalAudioProcessor::resetStages() noexcept
{
    tuneStage.reset();
    cleanupStage.reset();
    toneStage.reset();
    compressorStage.reset();
    reverbStage.reset();
    pingPongStage.reset();
    throwDucker.reset();
    limiter.reset();
    stagesAreClear = true;
}

//==============================================================================
void AxeiaVocalAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();
    const auto numInputs  = juce::jmin (getTotalNumInputChannels(),  buffer.getNumChannels());
    const auto numOutputs = juce::jmin (getTotalNumOutputChannels(), buffer.getNumChannels());

    if (numSamples == 0 || numInputs == 0 || numOutputs == 0)
        return;

    if (auto* hostPlayHead = getPlayHead())
        if (const auto position = hostPlayHead->getPosition())
            if (const auto bpm = position->getBpm())
                if (std::isfinite (*bpm) && *bpm > 0.0)
                    lastBpm = juce::jlimit (20.0, 400.0, *bpm);

    for (size_t i = 0; i < numMacros; ++i)
        macros[i].setTargetValue (macroValues[i]->load (std::memory_order_relaxed) * 0.01f);

    bypassMix.setTargetValue (bypassValue->load (std::memory_order_relaxed) > 0.5f ? 1.0f : 0.0f);

    const auto stereoOutput = numOutputs > 1;
    const auto* inLeft  = buffer.getReadPointer (0);
    const auto* inRight = buffer.getReadPointer (numInputs > 1 ? 1 : 0);
    auto* outLeft  = buffer.getWritePointer (0);
    auto* outRight = stereoOutput ? buffer.getWritePointer (1) : nullptr;

    std::array<float, 2> inputPeaks {}, outputPeaks {};

    for (int start = 0; start < numSamples; start += axeia::controlBlockSize)
    {
        const auto length = juce::jmin (axeia::controlBlockSize, numSamples - start);
        std::array<float, axeia::controlBlockSize> dryL {}, dryR {}, wetL, wetR;

        for (int i = 0; i < length; ++i)
        {
            // A single NaN or infinity would otherwise stay in the filters forever.
            const auto l = inLeft[start + i], r = inRight[start + i];
            dryL[(size_t) i] = std::isfinite (l) ? l : 0.0f;
            dryR[(size_t) i] = std::isfinite (r) ? r : 0.0f;
            inputPeaks[0] = juce::jmax (inputPeaks[0], std::abs (dryL[(size_t) i]));
            inputPeaks[1] = juce::jmax (inputPeaks[1], std::abs (dryR[(size_t) i]));
        }

        wetL = dryL;
        wetR = dryR;

        if (bypassMix.isSmoothing() || bypassMix.getCurrentValue() < 1.0f)
        {
            processChunk (wetL.data(), wetR.data(), length, stereoOutput, lastBpm);
            stagesAreClear = false;
        }
        else if (! stagesAreClear)
        {
            resetStages(); // no stale tails when bypass is switched off again
        }

        for (int i = 0; i < length; ++i)
        {
            const auto dryAmount = bypassMix.getNextValue();
            const auto l = axeia::mix (wetL[(size_t) i], dryL[(size_t) i], dryAmount);
            const auto r = axeia::mix (wetR[(size_t) i], dryR[(size_t) i], dryAmount);

            if (stereoOutput)
            {
                outLeft[start + i]  = l;
                outRight[start + i] = r;
            }
            else
            {
                outLeft[start + i] = 0.5f * (l + r);
            }

            outputPeaks[0] = juce::jmax (outputPeaks[0], std::abs (stereoOutput ? l : 0.5f * (l + r)));
            outputPeaks[1] = juce::jmax (outputPeaks[1], std::abs (stereoOutput ? r : 0.5f * (l + r)));
        }
    }

    for (int channel = numOutputs; channel < buffer.getNumChannels(); ++channel)
        buffer.clear (channel, 0, numSamples);

    // Keeps short peaks visible even though the editor reads far less often.
    const auto raise = [] (std::atomic<float>& peak, float newValue) noexcept
    {
        if (newValue > peak.load (std::memory_order_relaxed))
            peak.store (newValue, std::memory_order_relaxed);
    };

    for (size_t i = 0; i < 2; ++i)
    {
        raise (meters.inputPeaks[i], inputPeaks[i]);
        raise (meters.outputPeaks[i], outputPeaks[i]);
    }

    meters.gainReductionDb.store (compressorStage.getGainReduction(), std::memory_order_relaxed);
    meters.detectedNote.store (tuneStage.getDetectedNote(), std::memory_order_relaxed);
}

void AxeiaVocalAudioProcessor::storeDspTarget (const VocalDspSettings& settings) noexcept
{
    for (size_t i = 0; i < vocalDspFields.size(); ++i)
    {
        const auto& field = vocalDspFields[i];
        dspTarget[i].store (juce::jlimit (field.minimum, field.maximum, settings.*field.member),
                            std::memory_order_relaxed);
    }
}

void AxeiaVocalAudioProcessor::updateDsp (int numSamples, bool snap) noexcept
{
    auto changed = false;
    auto coefficient = 1.0f;

    for (size_t i = 0; i < vocalDspFields.size(); ++i)
    {
        const auto& field = vocalDspFields[i];
        const auto target = dspTarget[i].load (std::memory_order_relaxed);
        auto& current = currentDsp.*field.member;

        if (juce::exactlyEqual (current, target))
            continue;

        if (! changed && ! snap)
            coefficient = 1.0f - std::exp (-(float) numSamples / (0.03f * (float) getSampleRate()));

        changed = true;

        // The delay stage has its own smoothing, so the note value can jump.
        const auto jump = snap || field.member == &VocalDspSettings::delayBeats
                       || std::abs (target - current) < 0.001f * (field.maximum - field.minimum);

        current = jump ? target : axeia::mix (current, target, coefficient);
    }

    if (changed)
        ++dspRevision;
}

void AxeiaVocalAudioProcessor::processChunk (float* left, float* right, int numSamples,
                                            bool stereoOutput, double bpm) noexcept
{
    std::array<float, numMacros> amount;

    for (size_t i = 0; i < numMacros; ++i)
        amount[i] = macros[i].skip (numSamples);

    updateDsp (numSamples, false);

    const auto key   = juce::jlimit (0, 11, juce::roundToInt (keyValue->load (std::memory_order_relaxed)));
    const auto scale = juce::jlimit (0, 5,  juce::roundToInt (scaleValue->load (std::memory_order_relaxed)));

    tuneStage.process (left, right, numSamples, amount[tuneMacro], key, scale, stereoOutput,
                       currentDsp, dspRevision);
    cleanupStage.process (left, right, numSamples, amount[clarityMacro], currentDsp, dspRevision);
    toneStage.process (left, right, numSamples, amount[clarityMacro], currentDsp, dspRevision);
    compressorStage.process (left, right, numSamples, amount[compressionMacro], currentDsp, dspRevision);

    // The delay repeats also feed the reverb, so they melt into the hall.
    std::array<float, axeia::controlBlockSize> delayL {}, delayR {}, sendL {}, sendR {}, reverbL {}, reverbR {}, throwGain {};
    pingPongStage.process (left, right, delayL.data(), delayR.data(), numSamples, amount[delayMacro],
                           bpm, currentDsp);

    for (size_t i = 0; i < (size_t) numSamples; ++i)
    {
        sendL[i] = left[i]  + 0.4f * delayL[i];
        sendR[i] = right[i] + 0.4f * delayR[i];
    }

    reverbStage.process (sendL.data(), sendR.data(), reverbL.data(), reverbR.data(), numSamples, amount[reverbMacro],
                         currentDsp, dspRevision);
    throwDucker.process (left, right, throwGain.data(), numSamples, currentDsp.throwAmount);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto n = (size_t) i;
        left[i]  += throwGain[n] * (reverbL[n] + delayL[n]);
        right[i] += throwGain[n] * (reverbR[n] + delayR[n]);
    }

    limiter.process (left, right, numSamples);
}

//==============================================================================
int AxeiaVocalAudioProcessor::getNumArtistPresets()
{
    return ArtistPresets::getCount();
}

juce::String AxeiaVocalAudioProcessor::getArtistPresetName (int index)
{
    return juce::isPositiveAndBelow (index, getNumArtistPresets())
         ? juce::String::fromUTF8 (ArtistPresets::get (index).name)
         : juce::String();
}

void AxeiaVocalAudioProcessor::loadArtistPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumArtistPresets()))
        return;

    if (juce::MessageManager::existsAndIsCurrentThread())
    {
        pendingPreset.store (-1);
        applyArtistPreset (index);
    }
    else
    {
        pendingPreset.store (index);
        triggerAsyncUpdate();
    }
}

void AxeiaVocalAudioProcessor::handleAsyncUpdate()
{
    const auto index = pendingPreset.exchange (-1);

    if (index >= 0)
        applyArtistPreset (index);
}

void AxeiaVocalAudioProcessor::applyArtistPreset (int index)
{
    namespace ID = axeia::ParamID;
    const auto& preset = ArtistPresets::get (index);

    // The audio thread reads all of these as atomics and smooths the changes.
    storeDspTarget (preset.dsp);
    setPlainValue (ID::tune,        preset.tune);
    setPlainValue (ID::clarity,     preset.clarity);
    setPlainValue (ID::compression, preset.compression);
    setPlainValue (ID::reverb,      preset.reverb);
    setPlainValue (ID::delay,       preset.delay);

    currentPreset.store (index);
}

void AxeiaVocalAudioProcessor::setPlainValue (const char* parameterID, float plainValue)
{
    if (auto* parameter = apvts.getParameter (parameterID))
    {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
        parameter->endChangeGesture();
    }
}

//==============================================================================
void AxeiaVocalAudioProcessor::setDspValue (size_t fieldIndex, float newValue) noexcept
{
    const auto& field = vocalDspFields[fieldIndex];

    if (std::isfinite (newValue))
        dspTarget[fieldIndex].store (juce::jlimit (field.minimum, field.maximum, newValue), std::memory_order_relaxed);
}

void AxeiaVocalAudioProcessor::markSessionAsEdited()
{
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

bool AxeiaVocalAudioProcessor::matchesCurrentArtistPreset() const
{
    const auto index = currentPreset.load();

    if (index < 0)
        return false;

    const auto& preset = ArtistPresets::get (index);
    const std::array<float, numMacros> macroTargets { preset.tune, preset.clarity, preset.compression,
                                                      preset.reverb, preset.delay };

    for (size_t i = 0; i < numMacros; ++i)
        if (std::abs (macroValues[i]->load() - macroTargets[i]) > 0.05f)
            return false;

    for (size_t i = 0; i < vocalDspFields.size(); ++i)
    {
        const auto& field = vocalDspFields[i];

        if (std::abs (getDspValue (i) - preset.dsp.*field.member) > 0.0005f * (field.maximum - field.minimum))
            return false;
    }

    return true;
}

void AxeiaVocalAudioProcessor::selectCompareSlot (int slot)
{
    namespace ID = axeia::ParamID;
    static constexpr std::array<const char*, 7> compareParameters
        { ID::tune, ID::clarity, ID::compression, ID::reverb, ID::delay, ID::key, ID::scale };

    if (slot == compareSlot || ! juce::isPositiveAndBelow (slot, (int) compareStates.size()))
        return;

    auto& current = compareStates[(size_t) compareSlot];

    for (size_t i = 0; i < compareParameters.size(); ++i)
        current.parameters[i] = apvts.getRawParameterValue (compareParameters[i])->load();

    for (size_t i = 0; i < vocalDspFields.size(); ++i)
        current.dsp.*vocalDspFields[i].member = getDspValue (i);

    current.preset = currentPreset.load();
    current.isFilled = true;
    compareSlot = slot;

    const auto& next = compareStates[(size_t) slot];

    if (! next.isFilled)
        return; // first visit: carry on from the same sound

    storeDspTarget (next.dsp);

    for (size_t i = 0; i < compareParameters.size(); ++i)
        setPlainValue (compareParameters[i], next.parameters[i]);

    currentPreset.store (next.preset);
    markSessionAsEdited();
}

//==============================================================================
void AxeiaVocalAudioProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    auto state = apvts.copyState();
    state.setProperty ("artistPreset", currentPreset.load(), nullptr);
    state.setProperty ("editorWidth", editorWidth.load(), nullptr);

    for (size_t i = 0; i < vocalDspFields.size(); ++i)
        state.setProperty (vocalDspFields[i].name, dspTarget[i].load(), nullptr);

    if (const auto xml = state.createXml())
        copyXmlToBinary (*xml, destination);
}

void AxeiaVocalAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    const auto state = juce::ValueTree::fromXml (*xml);
    const int preset = state.getProperty ("artistPreset", -1);

    VocalDspSettings dsp; // anything missing or invalid keeps its default

    for (const auto& field : vocalDspFields)
    {
        const auto value = (float) state.getProperty (field.name, dsp.*field.member);

        if (std::isfinite (value))
            dsp.*field.member = value;
    }

    pendingPreset.store (-1); // a restored session wins over a queued preset
    editorWidth.store (state.getProperty ("editorWidth", editorWidth.load()));
    storeDspTarget (dsp);
    apvts.replaceState (state);
    currentPreset.store (juce::isPositiveAndBelow (preset, getNumArtistPresets()) ? preset : -1);
}

//==============================================================================
juce::AudioProcessorEditor* AxeiaVocalAudioProcessor::createEditor()
{
    return new AxeiaVocalAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AxeiaVocalAudioProcessor();
}
