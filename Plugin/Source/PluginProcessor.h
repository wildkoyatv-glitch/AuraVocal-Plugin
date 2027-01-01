/*
  ==============================================================================
    Axeia Vocal - PluginProcessor.h

    Signal flow:
      1. TUNE      PSOLA pitch correction with formant control -> formant-region
                   tone -> stereo micro-doubler
      2. CLEANUP   high-pass 20-250 Hz -> de-esser
      3. TONE      warmth / presence / air EQ -> telephone band -> tape saturation
      4. DYNAMICS  soft-knee vocal compressor
      5. SPACE FX  tempo-synced ping-pong delay -> plate/hall reverb, both of which
                   can duck under the voice and swell in the gaps ("throw")
         OUTPUT    brickwall limiter (last, so reverb and delay are limited too)

    The plugin reports zero latency and uses no lookahead. Pitch correction reads
    from a short buffer, so while TUNE is above 0 the voice lags by a small,
    varying amount (at most about one pitch period plus 1 ms).
  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "ArtistPresets.h"

#include <array>
#include <atomic>
#include <vector>

namespace axeia
{

//==============================================================================
namespace ParamID
{
    inline constexpr const char* tune        = "tune";
    inline constexpr const char* clarity     = "clarity";
    inline constexpr const char* compression = "compression";
    inline constexpr const char* reverb      = "reverb";
    inline constexpr const char* delay       = "delay";
    inline constexpr const char* key         = "key";
    inline constexpr const char* scale       = "scale";
    inline constexpr const char* bypass      = "bypass";
}

/** Names for the KEY and SCALE parameters, in parameter index order. */
juce::StringArray getKeyNames();
juce::StringArray getScaleNames();

/** Retune time in ms for a TUNE position from 0 to 1. */
float getRetuneMs (float amount, const VocalDspSettings&) noexcept;

/*  The stages take their detailed settings from a VocalDspSettings. Its revision
    number changes whenever a value does, which tells them to update filters. */

/** Largest number of samples processed between control updates. */
inline constexpr int controlBlockSize = 16;

//==============================================================================
/** Power-of-two circular buffer. All memory is allocated in prepare(). */
class RingBuffer
{
public:
    void prepare (int minimumSize);
    void clear() noexcept;

    int getSize() const noexcept { return mask + 1; }

    void push (float x) noexcept
    {
        writeIndex = (writeIndex + 1) & mask;
        data[(size_t) writeIndex] = x;
    }

    /** A delay of 0 returns the most recently pushed sample. */
    float read (int delaySamples) const noexcept
    {
        return data[(size_t) ((writeIndex - delaySamples) & mask)];
    }

    float readLinear (float delaySamples) const noexcept;

private:
    std::vector<float> data { 0.0f };
    int mask = 0, writeIndex = 0;
};

//==============================================================================
/** Monophonic pitch detector (YIN) with a full-rate refinement step. */
class PitchTracker
{
public:
    void prepare (double newSampleRate);
    void reset() noexcept;

    /** Returns true when a new estimate is available. */
    bool pushSample (float monoSample) noexcept;

    /** Detected pitch in Hz, or 0 when the input is unvoiced or silent. */
    float getFrequency() const noexcept { return frequency; }

    /** Low-passed mono input. The pitch shifter uses it to line up its grains. */
    const RingBuffer& getHistory() const noexcept { return history; }
    int getDecimation() const noexcept { return decimation; }

private:
    void analyse() noexcept;

    static constexpr float minFrequency = 70.0f, maxFrequency = 1000.0f;

    double sampleRate = 44100.0;
    int decimation = 1, windowLength = 0, minLag = 0, maxLag = 0;
    int hopSize = 1, hopCounter = 0;
    float frequency = 0.0f;

    juce::dsp::IIR::Filter<float> lowpass;
    RingBuffer history;
    std::vector<float> frame, difference;
};

//==============================================================================
/** Reads a RingBuffer between samples with a 16-point windowed sinc, which keeps
    the top octave intact. Needs a delay of at least minimumDelay samples. */
class SincReader
{
public:
    static constexpr int numTaps = 16, minimumDelay = numTaps / 2;

    SincReader();
    float read (const RingBuffer&, double delaySamples) const noexcept;

private:
    static constexpr int numPhases = 256;
    std::vector<float> table;
};

//==============================================================================
/** PSOLA pitch shifter (pitch-synchronous overlap-add).

    The output is a chain of grains, each crossfading into the next over exactly one
    period of the wanted pitch. The loudest point of every grain falls on the same
    place in the input's waveform cycle, so the output has the wanted pitch however
    the singer drifts.
    Grains play at their original speed, which keeps the formants natural; playing
    them faster or slower moves the formants without changing the pitch. */
class PitchShifter
{
public:
    void prepare (double newSampleRate);
    void reset() noexcept;

    /** Periods are in samples. An inputPeriod of 0 means unvoiced, which passes through. */
    void process (float& left, float& right, const PitchTracker&,
                  double inputPeriod, double outputPeriod, double formantRatio) noexcept;

private:
    void startGrain (const PitchTracker&, double lateness, double inputPeriod,
                     double outputPeriod, double formantRatio) noexcept;
    double findCycleOffset (const PitchTracker&, double age, double expectedOffset, double inputPeriod) const noexcept;

    double sampleRate = 44100.0, maxPeriod = 700.0, maxAge = 2000.0;
    std::array<RingBuffer, 2> buffers;
    SincReader reader;

    bool voiced = false;
    double markerAge = 0.0;                     // how long ago a fixed place in the waveform cycle was recorded
    double newDelay = 0.0, oldDelay = 0.0;      // read positions of the two overlapping grains
    double newRate = 1.0, oldRate = 1.0;
    double grainPosition = 0.0, grainLength = 200.0;
};

//==============================================================================
/** Stage 1 */
class TuneStage
{
public:
    void prepare (const juce::dsp::ProcessSpec&);
    void reset() noexcept;
    void process (float* left, float* right, int numSamples,
                  float amount, int key, int scale, bool stereoOutput,
                  const VocalDspSettings& dsp, int revision) noexcept;

    /** Detected pitch as a MIDI note number, or -1 when unvoiced. */
    float getDetectedNote() const noexcept { return detectedNote; }

private:
    void updateCorrection (float amount, int key, int scale) noexcept;
    void updateTone (float amount, const VocalDspSettings& dsp, int revision) noexcept;

    double sampleRate = 44100.0;
    PitchTracker tracker;
    PitchShifter shifter;

    int targetNote = -1;
    float detectedNote = -1.0f; // -1 when unvoiced
    float targetCorrection = 0.0f, correction = 0.0f; // semitones
    float engage = 0.0f;
    float toneAmount = -1.0f;
    int lastRevision = -1;

    std::array<juce::dsp::IIR::Filter<float>, 2> bodyFilter, formantFilter;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> doubler;
    double lfoPhase = 0.0;
};

//==============================================================================
/** Stage 2 */
class CleanupStage
{
public:
    void prepare (const juce::dsp::ProcessSpec&);
    void reset() noexcept;
    void process (float* left, float* right, int numSamples, float amount,
                  const VocalDspSettings& dsp, int revision) noexcept;

private:
    juce::dsp::StateVariableTPTFilter<float> highpass;
    juce::dsp::LinkwitzRileyFilter<float> crossover;
    juce::dsp::BallisticsFilter<float> sibilanceEnvelope, fullEnvelope;
    float lastAmount = -1.0f;
    int lastRevision = -1;
};

//==============================================================================
/** Stage 3 */
class ToneStage
{
public:
    void prepare (const juce::dsp::ProcessSpec&);
    void reset() noexcept;
    void process (float* left, float* right, int numSamples, float amount,
                  const VocalDspSettings& dsp, int revision) noexcept;

private:
    void updateFilters (float amount, const VocalDspSettings& dsp, int revision) noexcept;

    double sampleRate = 44100.0;
    std::array<juce::dsp::IIR::Filter<float>, 2> warmth, presence, air;
    juce::dsp::StateVariableTPTFilter<float> phoneHighpass, phoneLowpass;
    juce::dsp::FirstOrderTPTFilter<float> tapeFilter, dcBlocker;
    juce::dsp::BallisticsFilter<float> levelFollower;
    float lastAmount = -1.0f;
    int lastRevision = -1;
};

//==============================================================================
/** Stage 4 */
class CompressorStage
{
public:
    void prepare (const juce::dsp::ProcessSpec&);
    void reset() noexcept;
    void process (float* left, float* right, int numSamples, float amount,
                  const VocalDspSettings& dsp, int revision) noexcept;

    /** Current gain reduction in dB (0 or positive). */
    float getGainReduction() const noexcept { return gainReduction; }

private:
    juce::dsp::BallisticsFilter<float> envelope;
    float gainReduction = 0.0f;
    int lastRevision = -1;
};

//==============================================================================
/** Stage 5a: 8-line feedback delay network. Produces the wet signal only. */
class ReverbStage
{
public:
    void prepare (const juce::dsp::ProcessSpec&);
    void reset() noexcept;
    void process (const float* inLeft, const float* inRight,
                  float* wetLeft, float* wetRight, int numSamples, float amount,
                  const VocalDspSettings& dsp, int revision) noexcept;

private:
    static constexpr int numLines = 8, numDiffusers = 4;

    double sampleRate = 44100.0;
    std::array<RingBuffer, 2> preDelay;
    std::array<std::array<RingBuffer, numDiffusers>, 2> diffusers;
    std::array<std::array<int, numDiffusers>, 2> diffuserLengths {};
    std::array<RingBuffer, numLines> lines;
    std::array<float, numLines> lineLengths {}, feedback {}, damping {};
    juce::dsp::FirstOrderTPTFilter<float> inputHighpass;
    int preDelayLength = 1;
    float dampingCoefficient = 0.5f, modulationDepth = 0.0f, lastAmount = -1.0f;
    int lastRevision = -1;
    double lfoPhase = 0.0;
};

//==============================================================================
/** Stage 5b: tempo-synced ping-pong delay. Produces the wet signal only. */
class PingPongStage
{
public:
    void prepare (const juce::dsp::ProcessSpec&);
    void reset() noexcept;
    void process (const float* inLeft, const float* inRight,
                  float* wetLeft, float* wetRight, int numSamples,
                  float amount, double bpm, const VocalDspSettings& dsp) noexcept;

private:
    static constexpr double maxDelaySeconds = 2.0;

    double sampleRate = 44100.0;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> line;
    juce::dsp::FirstOrderTPTFilter<float> lowpass, highpass;
    juce::SmoothedValue<float> delaySamples;
    bool snapToTempo = true;
};

//==============================================================================
/** Turns the reverb and delay down while the voice is present and lets them swell
    in the gaps, which gives the "throw" heard on modern melodic rap. */
class ThrowDucker
{
public:
    void prepare (const juce::dsp::ProcessSpec&);
    void reset() noexcept;

    /** Writes the gain for the effects, based on the dry voice. */
    void process (const float* left, const float* right, float* gains, int numSamples, float amount) noexcept;

private:
    juce::dsp::BallisticsFilter<float> fastEnvelope, slowEnvelope;
};

//==============================================================================
/** Stereo-linked limiter with instant attack. Sample peaks never exceed the ceiling. */
class OutputLimiter
{
public:
    void prepare (double sampleRate) noexcept;
    void reset() noexcept { gain = 1.0f; }
    void process (float* left, float* right, int numSamples) noexcept;

    static constexpr float ceiling = 0.966f; // -0.3 dBFS

private:
    float gain = 1.0f, releaseCoefficient = 0.0f;
};

} // namespace axeia

//==============================================================================
class AxeiaVocalAudioProcessor final : public juce::AudioProcessor,
                                      private juce::AsyncUpdater
{
public:
    AxeiaVocalAudioProcessor();
    ~AxeiaVocalAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override           { return false; }
    bool producesMidi() const override          { return false; }
    bool isMidiEffect() const override          { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParameter; }

    // Artist presets are deliberately not host programs: some hosts select
    // program 0 after loading a session, which would overwrite saved settings.
    int getNumPrograms() override                             { return 1; }
    int getCurrentProgram() override                          { return 0; }
    void setCurrentProgram (int) override                     {}
    const juce::String getProgramName (int) override          { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==============================================================================
    /** Loads a preset from ArtistPresets.h: the five macro knobs plus the detailed
        DSP settings behind them. KEY, SCALE and BYPASS are left as they are.
        Out-of-range indexes are ignored.

        Safe to call from any thread. On the message thread it takes effect
        immediately; from other threads it is handed to the message thread.
        Avoid calling it from the audio callback, because posting a message can block. */
    void loadArtistPreset (int index);

    /** Index of the last preset loaded, or -1 if there is none. */
    int getCurrentArtistPreset() const noexcept { return currentPreset.load(); }

    static int getNumArtistPresets();
    static juce::String getArtistPresetName (int index);

    //==============================================================================
    /** Detailed DSP settings, by index into vocalDspFields. Safe to call from any thread. */
    float getDspValue (size_t fieldIndex) const noexcept { return dspTarget[fieldIndex].load (std::memory_order_relaxed); }
    void setDspValue (size_t fieldIndex, float newValue) noexcept;

    /** Tells the host that settings it has no parameter for have changed. */
    void markSessionAsEdited();

    /** False once any knob or detailed setting differs from the loaded preset. */
    bool matchesCurrentArtistPreset() const;

    /** A/B compare. Switching stores the current settings in the old slot and recalls
        the new one. Slot B starts as a copy of A. BYPASS is not part of a slot, and
        slots are not saved with the session. Message thread only. */
    void selectCompareSlot (int slot);
    int getCompareSlot() const noexcept { return compareSlot; }

    std::atomic<int> editorWidth { 860 }; // remembered window size

    //==============================================================================
    /** Meter values for the editor. Written by the audio thread, safe to read anywhere. */
    struct Meters
    {
        // Highest linear level (left, right) since the editor last reset it to 0
        std::array<std::atomic<float>, 2> inputPeaks {}, outputPeaks {};
        std::atomic<float> gainReductionDb { 0.0f }; // 0 or positive
        std::atomic<float> detectedNote { -1.0f };   // MIDI note, -1 when unvoiced
    };

    Meters meters;
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void handleAsyncUpdate() override;
    void applyArtistPreset (int index);
    void setPlainValue (const char* parameterID, float plainValue);
    void storeDspTarget (const VocalDspSettings&) noexcept;
    void updateDsp (int numSamples, bool snap) noexcept;
    void resetStages() noexcept;
    void processChunk (float* left, float* right, int numSamples, bool stereoOutput, double bpm) noexcept;

    //==============================================================================
    enum Macro { tuneMacro, clarityMacro, compressionMacro, reverbMacro, delayMacro, numMacros };

    std::array<std::atomic<float>*, numMacros> macroValues {};
    std::array<juce::SmoothedValue<float>, numMacros> macros;
    std::atomic<float>* keyValue = nullptr;
    std::atomic<float>* scaleValue = nullptr;
    std::atomic<float>* bypassValue = nullptr;
    juce::AudioProcessorParameter* bypassParameter = nullptr;

    juce::SmoothedValue<float> bypassMix; // 0 = processed, 1 = bypassed
    bool stagesAreClear = true;
    double lastBpm = 120.0;

    axeia::TuneStage tuneStage;
    axeia::CleanupStage cleanupStage;
    axeia::ToneStage toneStage;
    axeia::CompressorStage compressorStage;
    axeia::ReverbStage reverbStage;
    axeia::PingPongStage pingPongStage;
    axeia::ThrowDucker throwDucker;
    axeia::OutputLimiter limiter;

    // Detailed settings: written by any thread as atomics, then smoothed by the
    // audio thread into currentDsp.
    std::array<std::atomic<float>, vocalDspFields.size()> dspTarget;
    VocalDspSettings currentDsp;
    int dspRevision = 0;

    struct CompareState
    {
        std::array<float, 7> parameters {}; // in the order of compareParameters
        VocalDspSettings dsp;
        int preset = -1;
        bool isFilled = false;
    };

    std::array<CompareState, 2> compareStates;
    int compareSlot = 0;

    std::atomic<int> pendingPreset { -1 }, currentPreset { -1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AxeiaVocalAudioProcessor)
};
