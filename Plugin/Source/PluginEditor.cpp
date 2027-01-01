/*
  ==============================================================================
    Axeia Vocal - PluginEditor.cpp
  ==============================================================================
*/

#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace axeia
{

namespace
{
    constexpr int refreshRateHz = 30;

    juce::String utf8 (const char* text) { return juce::String::fromUTF8 (text); }

    //==============================================================================
    /** Lower-case words without accents or punctuation: "K-Pop, R&B" -> "kpop", "rb". */
    juce::StringArray toWords (const juce::String& text)
    {
        static const auto accented = utf8 ("\xC3\xA1\xC3\xA0\xC3\xA2\xC3\xA4\xC3\xA3\xC3\xA9\xC3\xA8\xC3\xAA\xC3\xAB"
                                           "\xC3\xAD\xC3\xAC\xC3\xAE\xC3\xAF\xC3\xB3\xC3\xB2\xC3\xB4\xC3\xB6\xC3\xB5"
                                           "\xC3\xBA\xC3\xB9\xC3\xBB\xC3\xBC\xC3\xB1\xC3\xA7");
        static const juce::String plain ("aaaaaeeeeiiiiooooouuuunc");

        juce::StringArray words;
        words.addTokens (text.toLowerCase().replaceCharacters (accented, plain), " \t\r\n,", "");

        for (auto& word : words)
            word = word.retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789");

        words.removeEmptyStrings();
        return words;
    }

    bool anyStartsWith (const juce::StringArray& words, const juce::String& start)
    {
        return std::any_of (words.begin(), words.end(), [&] (const auto& word) { return word.startsWith (start); });
    }

    bool isFillerWord (const juce::String& word)
    {
        static const juce::StringArray filler { "a", "an", "and", "the", "i", "me", "my", "make", "want", "sound",
                                                "sounds", "like", "in", "of", "on", "for", "with", "to", "vocal",
                                                "vocals", "voice", "style", "preset", "please" };
        return filler.contains (word);
    }

    struct Score { int points = 0; bool matchesEveryWord = false; };

    Score scorePreset (const VocalPreset& preset, const juce::StringArray& queryWords)
    {
        const auto nameWords = toWords (utf8 (preset.name));
        const auto searchableCategory = juce::String (preset.category) == ArtistPresets::globalMix ? "" : preset.category;
        const auto categoryWords = toWords (utf8 (searchableCategory)); // the mixed category relies on genre tags
        const auto descriptionWords = toWords (utf8 (preset.description));

        const auto query = queryWords.joinIntoString ({});
        const auto name = nameWords.joinIntoString ({});
        const auto longEnough = query.length() >= 3; // avoids matching inside words too early

        Score score;

        // The whole query as one phrase.
        if (name == query)                                        score.points = 1000;
        else if (name.startsWith (query))                         score.points = 800;
        else if (longEnough && name.contains (query))             score.points = 600;

        juce::StringArray tagWords;

        for (const auto* tag : preset.tags)
        {
            const auto words = toWords (utf8 (tag));
            const auto joined = words.joinIntoString ({});
            tagWords.addArray (words);

            if (joined == query)                                  score.points = juce::jmax (score.points, 500);
            else if (longEnough && joined.startsWith (query))     score.points = juce::jmax (score.points, 400);
        }

        if (longEnough && categoryWords.joinIntoString ({}).contains (query))
            score.points = juce::jmax (score.points, 300);

        if (score.points > 0)
        {
            score.matchesEveryWord = true;
            return score;
        }

        // An artist's name inside a longer prompt: "make me sound like Travis Scott".
        if ((" " + queryWords.joinIntoString (" ") + " ").contains (" " + nameWords.joinIntoString (" ") + " "))
            score.points += 200;

        // Otherwise word by word: "dark autotune trap".
        auto numWords = 0, numMatched = 0;

        for (const auto& word : queryWords)
        {
            if (isFillerWord (word))
                continue;

            ++numWords;
            const auto points = nameWords.contains (word)             ? 60
                              : anyStartsWith (nameWords, word)       ? 40
                              : anyStartsWith (tagWords, word)        ? 30
                              : anyStartsWith (categoryWords, word)   ? 20
                              : anyStartsWith (descriptionWords, word) ? 10
                                                                      : 0;
            score.points += points;
            numMatched += points > 0 ? 1 : 0;
        }

        score.matchesEveryWord = numWords > 0 && numMatched == numWords;
        return score;
    }

    //==============================================================================
    bool isPercentage (float VocalDspSettings::* member)
    {
        using S = VocalDspSettings;
        return member == &S::doublerMix || member == &S::phoneMix || member == &S::delayFeedback || member == &S::throwAmount;
    }

    juce::String formatDspValue (float VocalDspSettings::* member, double value)
    {
        using S = VocalDspSettings;

        if (member == &S::delayBeats)
        {
            const auto sixteenths = juce::roundToInt (value * 4.0);

            switch (sixteenths)
            {
                case 1:  return "1/16";
                case 2:  return "1/8";
                case 3:  return "1/8 dot";
                case 4:  return "1/4";
                case 6:  return "1/4 dot";
                case 8:  return "1/2";
                default: return juce::String (sixteenths) + "/16";
            }
        }

        if (isPercentage (member))
            return juce::String (juce::roundToInt (value * 100.0)) + " %";

        if (member == &S::highpassHz || member == &S::reverbToneHz)
            return juce::String (juce::roundToInt (value)) + " Hz";

        if (member == &S::retuneMs || member == &S::attackMs || member == &S::releaseMs)
            return juce::String (value, value < 10.0 ? 1 : 0) + " ms";

        if (member == &S::formantShift)     return (value > 0.04 ? "+" : "") + juce::String (value, 1) + " st";
        if (member == &S::reverbSeconds)    return juce::String (value, 1) + " s";
        if (member == &S::ratio)            return juce::String (value, 1) + ":1";
        if (member == &S::saturationDrive)  return juce::String (value, 1);

        return juce::String (value, 1) + " dB";
    }

    juce::String getNoteName (float midiNote)
    {
        return midiNote >= 0.0f ? juce::MidiMessage::getMidiNoteName (juce::roundToInt (midiNote), true, true, 4)
                                : juce::String ("--");
    }
}

//==============================================================================
std::vector<int> PresetSearch::find (const juce::String& query)
{
    const auto queryWords = toWords (query);

    if (queryWords.isEmpty())
        return {};

    struct Match { int index; Score score; };
    std::vector<Match> matches;
    auto anyComplete = false;

    for (int i = 0; i < ArtistPresets::getCount(); ++i)
    {
        const auto score = scorePreset (ArtistPresets::get (i), queryWords);

        if (score.points > 0)
        {
            matches.push_back ({ i, score });
            anyComplete = anyComplete || score.matchesEveryWord;
        }
    }

    std::stable_sort (matches.begin(), matches.end(),
                      [] (const auto& a, const auto& b) { return a.score.points > b.score.points; });

    std::vector<int> indexes;

    // Partial matches only help when nothing matches the whole query.
    for (const auto& match : matches)
        if (match.score.matchesEveryWord || ! anyComplete)
            indexes.push_back (match.index);

    return indexes;
}

bool PresetSearch::isExactName (const juce::String& query, int presetIndex)
{
    return toWords (query).joinIntoString ({})
        == toWords (utf8 (ArtistPresets::get (presetIndex).name)).joinIntoString ({});
}

//==============================================================================
LevelMeter::LevelMeter (const juce::String& labelText) : label (labelText)
{
    setInterceptsMouseClicks (false, false);
}

void LevelMeter::update (float leftPeak, float rightPeak)
{
    constexpr auto fallPerFrame = 30.0f / refreshRateHz; // dB
    const std::array<float, 2> peaks { leftPeak, rightPeak };
    auto changed = false;

    for (size_t i = 0; i < 2; ++i)
    {
        const auto oldLevel = levelDb[i], oldHold = holdDb[i];
        const auto inputDb = juce::jlimit (minimumDb, 6.0f, juce::Decibels::gainToDecibels (peaks[i], minimumDb));

        levelDb[i] = juce::jmax (inputDb, levelDb[i] - fallPerFrame, minimumDb);

        if (levelDb[i] >= holdDb[i])
        {
            holdDb[i] = levelDb[i];
            holdFrames[i] = refreshRateHz;
        }
        else if (--holdFrames[i] < 0)
        {
            holdDb[i] = juce::jmax (levelDb[i], holdDb[i] - fallPerFrame);
        }

        changed = changed || ! juce::exactlyEqual (oldLevel, levelDb[i]) || ! juce::exactlyEqual (oldHold, holdDb[i]);
    }

    if (changed)
        repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    using namespace AxeiaColours;
    auto area = getLocalBounds().toFloat();

    g.setFont (CustomLookAndFeel::font (12.0f, true, 0.08f));
    g.setColour (gold);
    g.drawText (label, area.removeFromBottom (16.0f), juce::Justification::centred);

    static constexpr int numSegments = 24; // static, so that the lambda below can use it in MSVC
    const auto bars = area.withSizeKeepingCentre (30.0f, area.getHeight());
    const auto segmentHeight = bars.getHeight() / numSegments;

    for (size_t channel = 0; channel < 2; ++channel)
    {
        const auto x = bars.getX() + (float) channel * 16.0f;
        const auto toSegment = [] (float db) { return (db - minimumDb) / -minimumDb * (float) numSegments; };
        const auto litSegments = toSegment (levelDb[channel]);
        const auto holdSegment = juce::jmin (numSegments - 1, (int) std::ceil (toSegment (holdDb[channel])) - 1);

        for (int i = 0; i < numSegments; ++i)
        {
            const auto db = minimumDb - minimumDb * (float) (i + 1) / (float) numSegments;
            const auto colour = db > -2.6f ? warning : db > -12.1f ? gold : emerald;
            const auto lit = (float) i < litSegments || i == holdSegment;

            g.setColour (colour.withAlpha (lit ? 1.0f : 0.12f));
            g.fillRect (x, bars.getBottom() - (float) (i + 1) * segmentHeight, 14.0f, segmentHeight - 1.2f);
        }
    }
}

//==============================================================================
OledDisplay::OledDisplay()
{
    search.setComponentID ("search");
    search.setTitle ("Search presets");
    search.setFont (CustomLookAndFeel::font (15.0f));
    search.setTextToShowWhenEmpty ("Search artist, genre or style, e.g. Flow G, hugot, dark trap", AxeiaColours::textDim);
    search.setInputRestrictions (80);
    search.setIndents (14, 0);
    search.setJustification (juce::Justification::centredLeft);
    search.setSelectAllWhenFocused (true);

    addAndMakeVisible (search);
    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);
}

void OledDisplay::setContent (const Content& newContent)
{
    if (newContent == content)
        return;

    content = newContent;
    repaint();
}

void OledDisplay::resized()
{
    auto area = getLocalBounds().reduced (10, 8);
    inputMeter.setBounds (area.removeFromLeft (44));
    outputMeter.setBounds (area.removeFromRight (44));
    search.setBounds (area.reduced (14, 0).removeFromTop (28));
}

void OledDisplay::paint (juce::Graphics& g)
{
    using namespace AxeiaColours;
    const auto frame = getLocalBounds().toFloat();

    g.setGradientFill ({ gold, frame.getTopLeft(), goldDark, frame.getBottomRight(), false });
    g.fillRoundedRectangle (frame, 9.0f);
    g.setColour (oled);
    g.fillRoundedRectangle (frame.reduced (1.5f), 8.0f);

    // Faint glow behind the text
    g.setGradientFill ({ emerald.withAlpha (0.07f), frame.getCentre(),
                         juce::Colours::transparentBlack, frame.getCentre().translated (frame.getWidth() * 0.4f, 0.0f), true });
    g.fillRoundedRectangle (frame.reduced (1.5f), 8.0f);

    auto area = search.getBounds().toFloat().withTop ((float) search.getBottom() + 5.0f).withBottom (frame.getBottom() - 7.0f);

    // Name on the left, category on the right
    auto row = area.removeFromTop (30.0f);
    g.setFont (CustomLookAndFeel::font (13.0f, true, 0.03f));
    g.setColour (gold);
    g.drawText (content.category, row.removeFromRight (240.0f), juce::Justification::centredRight);

    const auto nameFont = CustomLookAndFeel::font (26.0f, true);
    g.setFont (nameFont);
    g.setColour (emerald);
    const auto nameWidth = juce::jmin (row.getWidth() - 70.0f, juce::GlyphArrangement::getStringWidth (nameFont, content.name) + 4.0f);
    g.drawText (content.name, row.removeFromLeft (nameWidth), juce::Justification::centredLeft);

    if (content.edited)
    {
        g.setFont (CustomLookAndFeel::font (13.0f));
        g.setColour (textDim);
        g.drawText ("edited", row.withTrimmedLeft (8.0f).withTrimmedTop (6.0f), juce::Justification::centredLeft);
    }

    g.setFont (CustomLookAndFeel::font (15.0f));
    g.setColour (text);
    g.drawText (content.description, area.removeFromTop (20.0f), juce::Justification::centredLeft);

    row = area.removeFromTop (18.0f);
    g.setFont (CustomLookAndFeel::font (13.0f));
    g.setColour (textDim);
    g.drawText (content.status, row.removeFromRight (190.0f), juce::Justification::centredRight);
    g.drawText (content.tags, row, juce::Justification::centredLeft);

    g.setColour (emerald.withAlpha (0.85f));
    g.drawText (content.chain, area.removeFromTop (18.0f), juce::Justification::centredLeft);
}

//==============================================================================
SearchResults::SearchResults()
{
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

void SearchResults::setResults (std::vector<int> newResults)
{
    results = std::move (newResults);
    selectedRow = firstRow = 0;
    wheelRemainder = 0.0f;
    repaint();
}

int SearchResults::getSelectedPreset() const
{
    return juce::isPositiveAndBelow (selectedRow, (int) results.size()) ? results[(size_t) selectedRow] : -1;
}

int SearchResults::getIdealHeight() const
{
    return juce::jlimit (1, maxVisibleRows, (int) results.size()) * rowHeight + 4;
}

void SearchResults::setFirstRow (int row)
{
    firstRow = juce::jlimit (0, juce::jmax (0, (int) results.size() - maxVisibleRows), row);
    repaint();
}

void SearchResults::moveSelection (int delta)
{
    if (results.empty())
        return;

    selectedRow = juce::jlimit (0, (int) results.size() - 1, selectedRow + delta);
    setFirstRow (juce::jlimit (selectedRow - maxVisibleRows + 1, selectedRow, firstRow));
}

int SearchResults::getRowAt (juce::Point<int> position) const
{
    if (! getLocalBounds().reduced (2).contains (position))
        return -1;

    const auto row = firstRow + (position.y - 2) / rowHeight;
    return row < (int) results.size() ? row : -1;
}

void SearchResults::mouseMove (const juce::MouseEvent& event)
{
    const auto row = getRowAt (event.getPosition());

    if (row >= 0 && row != selectedRow)
    {
        selectedRow = row;
        repaint();
    }
}

void SearchResults::mouseUp (const juce::MouseEvent& event)
{
    const auto row = getRowAt (event.getPosition());

    if (row >= 0 && onChoose != nullptr)
        onChoose (results[(size_t) row]);
}

void SearchResults::mouseWheelMove (const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    wheelRemainder -= wheel.deltaY * 12.0f;
    const auto rows = (int) wheelRemainder;
    wheelRemainder -= (float) rows;

    if (rows != 0)
    {
        setFirstRow (firstRow + rows);
        mouseMove (event);
    }
}

void SearchResults::paint (juce::Graphics& g)
{
    using namespace AxeiaColours;
    g.setColour (panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
    g.setColour (goldDark);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 6.0f, 1.0f);

    auto area = getLocalBounds().reduced (2);

    if (results.empty())
    {
        g.setFont (CustomLookAndFeel::font (14.0f));
        g.setColour (textDim);
        g.drawText ("No matching presets", area.reduced (12, 0), juce::Justification::centredLeft);
        return;
    }

    const auto lastRow = juce::jmin ((int) results.size(), firstRow + maxVisibleRows);

    for (int i = firstRow; i < lastRow; ++i)
    {
        const auto& preset = ArtistPresets::get (results[(size_t) i]);
        auto row = area.removeFromTop (rowHeight);

        if (i == selectedRow)
        {
            g.setColour (emerald.withAlpha (0.15f));
            g.fillRoundedRectangle (row.toFloat().reduced (2.0f, 1.0f), 4.0f);
        }

        row.reduce (12, 0);
        g.setFont (CustomLookAndFeel::font (15.0f, true));
        g.setColour (i == selectedRow ? emerald : text);
        g.drawText (utf8 (preset.name), row.removeFromLeft (190), juce::Justification::centredLeft);

        g.setFont (CustomLookAndFeel::font (13.0f));
        g.setColour (gold);
        g.drawText (utf8 (preset.category), row.removeFromRight (210), juce::Justification::centredRight);

        juce::StringArray tags;

        for (const auto* tag : preset.tags)
            tags.add (utf8 (tag));

        g.setColour (textDim);
        g.drawText (tags.joinIntoString (", "), row, juce::Justification::centredLeft);
    }

    // Scroll position
    if ((int) results.size() > maxVisibleRows)
    {
        const auto track = getLocalBounds().reduced (2, 5).removeFromRight (4).toFloat();
        const auto total = (float) results.size();
        g.setColour (goldDark);
        g.fillRoundedRectangle (track.withY (track.getY() + track.getHeight() * (float) firstRow / total)
                                     .withHeight (track.getHeight() * (float) maxVisibleRows / total), 2.0f);
    }
}

//==============================================================================
void PresetMenuButton::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    CustomLookAndFeel::drawDropdown (g, getLocalBounds().toFloat(), highlighted);
    g.setFont (CustomLookAndFeel::font (15.0f, true));
    g.setColour (AxeiaColours::text);
    g.drawText (getButtonText(), getLocalBounds().withTrimmedLeft (10).withTrimmedRight (26), juce::Justification::centredLeft);
}

//==============================================================================
MacroKnob::MacroKnob (juce::AudioProcessorValueTreeState& state, const char* parameterID, const juce::String& knobName)
    : name (knobName),
      slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow),
      attachment (state, parameterID, slider)
{
    slider.setTitle (name);
    slider.setComponentID (parameterID);
    slider.textFromValueFunction = [] (double value) { return juce::String (juce::roundToInt (value)) + " %"; };
    slider.updateText();

    if (auto* parameter = state.getParameter (parameterID))
        slider.setDoubleClickReturnValue (true, parameter->convertFrom0to1 (parameter->getDefaultValue()));

    addAndMakeVisible (slider);
}

void MacroKnob::resized()
{
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 20);
    slider.setBounds (getLocalBounds().withTrimmedTop (20));
}

void MacroKnob::paint (juce::Graphics& g)
{
    g.setFont (CustomLookAndFeel::font (14.0f, true, 0.1f));
    g.setColour (AxeiaColours::text);
    g.drawText (name, getLocalBounds().removeFromTop (20), juce::Justification::centred);
}

//==============================================================================
FineControl::FineControl (AxeiaVocalAudioProcessor& p, float VocalDspSettings::* memberToControl, const juce::String& controlName)
    : processor (p), member (memberToControl), name (controlName),
      slider (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight)
{
    using S = VocalDspSettings;

    while (vocalDspFields[fieldIndex].member != member)
        ++fieldIndex;

    const auto& field = vocalDspFields[fieldIndex];
    const auto isNoteValue = member == &S::delayBeats;

    juce::NormalisableRange<double> range (field.minimum, field.maximum, isNoteValue ? 0.25 : 0.0);

    // Times and frequencies feel even when the middle is the geometric mean.
    if (field.minimum > 0.0f && ! isNoteValue)
        range.setSkewForCentre (std::sqrt ((double) field.minimum * field.maximum));

    slider.setNormalisableRange (range);
    slider.setTitle (name);
    slider.setComponentID (field.name);
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, isNoteValue, 66, 20);
    slider.textFromValueFunction = [m = member] (double value) { return formatDspValue (m, value); };

    if (isPercentage (member))
        slider.valueFromTextFunction = [] (const juce::String& text) { return text.getDoubleValue() * 0.01; };

    slider.onValueChange = [this]
    {
        processor.setDspValue (fieldIndex, (float) slider.getValue());

        if (! slider.isMouseButtonDown())
            processor.markSessionAsEdited();
    };

    slider.onDragEnd = [this] { processor.markSessionAsEdited(); };

    addAndMakeVisible (slider);
    refresh();
    slider.updateText();
}

void FineControl::refresh()
{
    const auto preset = processor.getCurrentArtistPreset();
    const auto& original = preset >= 0 ? ArtistPresets::get (preset).dsp : VocalDspSettings {};
    slider.setDoubleClickReturnValue (true, original.*member);

    if (! slider.isMouseButtonDown())
        slider.setValue (processor.getDspValue (fieldIndex), juce::dontSendNotification);
}

void FineControl::resized()
{
    slider.setBounds (getLocalBounds().withTrimmedTop (16));
}

void FineControl::paint (juce::Graphics& g)
{
    g.setFont (CustomLookAndFeel::font (13.0f));
    g.setColour (AxeiaColours::textDim);
    g.drawText (name, getLocalBounds().removeFromTop (16).withTrimmedLeft (6), juce::Justification::centredLeft);
}

//==============================================================================
ModulePanel::ModulePanel (AxeiaVocalAudioProcessor& processor)
{
    using S = VocalDspSettings;
    struct Item { int module; float S::* member; const char* name; };

    static constexpr std::array<Item, vocalDspFields.size()> items
    { {
        { 0, &S::retuneMs,        "Retune speed" },
        { 0, &S::formantShift,    "Formant shift" },
        { 0, &S::formantDb,       "Formant lift" },
        { 0, &S::doublerMix,      "Doubler" },
        { 1, &S::highpassHz,      "High-pass" },
        { 1, &S::deEssDb,         "De-esser" },
        { 2, &S::warmthDb,        "Warmth" },
        { 2, &S::phoneMix,        "Telephone" },
        { 2, &S::presenceDb,      "Presence" },
        { 2, &S::airDb,           "Air" },
        { 2, &S::saturationDrive, "Tape drive" },
        { 3, &S::thresholdDb,     "Threshold" },
        { 3, &S::ratio,           "Ratio" },
        { 3, &S::attackMs,        "Attack" },
        { 3, &S::releaseMs,       "Release" },
        { 4, &S::reverbSeconds,   "Reverb decay" },
        { 4, &S::reverbToneHz,    "Reverb tone" },
        { 4, &S::delayBeats,      "Delay time" },
        { 4, &S::delayFeedback,   "Delay feedback" },
        { 4, &S::throwAmount,     "Throw" }
    } };

    for (const auto& item : items)
    {
        auto control = std::make_unique<FineControl> (processor, item.member, item.name);
        addChildComponent (*control);
        controls[(size_t) item.module].push_back (std::move (control));
    }

    showModule (0);
}

juce::String ModulePanel::getModuleName (int module)
{
    static constexpr std::array<const char*, numModules> names { "TUNE", "CLEANUP", "TONE", "DYNAMICS", "SPACE FX" };
    return names[(size_t) module];
}

void ModulePanel::showModule (int module)
{
    currentModule = module;

    for (size_t i = 0; i < controls.size(); ++i)
        for (auto& control : controls[i])
            control->setVisible ((int) i == module);

    repaint();
}

void ModulePanel::refresh()
{
    for (auto& module : controls)
        for (auto& control : module)
            control->refresh();
}

void ModulePanel::resized()
{
    for (auto& module : controls)
    {
        auto area = getLocalBounds().reduced (10, 0).withTrimmedTop (21).withTrimmedBottom (6);
        const auto width = area.getWidth() / (int) module.size();

        for (auto& control : module)
            control->setBounds (area.removeFromLeft (width).reduced (6, 0));
    }
}

void ModulePanel::paint (juce::Graphics& g)
{
    using namespace AxeiaColours;
    const auto area = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (panel);
    g.fillRoundedRectangle (area, 7.0f);
    g.setColour (outline);
    g.drawRoundedRectangle (area, 7.0f, 1.0f);

    // Which knob scales these settings
    static constexpr std::array<const char*, numModules> hints
    {
        "Full strength at TUNE 100 %", "Full strength at CLARITY 100 %", "Full strength at CLARITY 100 %",
        "Full strength at COMPRESSION 100 %", "Full strength at REVERB and DELAY 100 %"
    };

    auto title = getLocalBounds().reduced (22, 0).withTrimmedTop (4).removeFromTop (16);
    g.setFont (CustomLookAndFeel::font (13.0f, true, 0.08f));
    g.setColour (emerald);
    g.drawText (getModuleName (currentModule), title, juce::Justification::centredLeft);
    g.setFont (CustomLookAndFeel::font (12.5f));
    g.setColour (textDim);
    g.drawText (hints[(size_t) currentModule], title, juce::Justification::centredRight);
}

} // namespace axeia

//==============================================================================
AxeiaVocalAudioProcessorEditor::AxeiaVocalAudioProcessorEditor (AxeiaVocalAudioProcessor& p)
    : AudioProcessorEditor (p),
      audioProcessor (p),
      modulePanel (p),
      keyAttachment ([&] () -> juce::AudioProcessorValueTreeState&
                     {
                         // Items must exist before the attachments select one.
                         keyBox.addItemList (axeia::getKeyNames(), 1);
                         scaleBox.addItemList (axeia::getScaleNames(), 1);
                         return p.apvts;
                     }(), axeia::ParamID::key, keyBox),
      scaleAttachment (p.apvts, axeia::ParamID::scale, scaleBox),
      bypassAttachment (p.apvts, axeia::ParamID::bypass, bypassButton)
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);
    addAndMakeVisible (faceplate);

    // Top bar
    keyBox.setTitle ("Key");
    scaleBox.setTitle ("Scale");
    faceplate.addAndMakeVisible (keyBox);
    faceplate.addAndMakeVisible (scaleBox);

    presetButton.setComponentID ("presetMenu");
    presetButton.onClick = [this] { showPresetMenu(); };
    faceplate.addAndMakeVisible (presetButton);

    for (auto* button : { &compareA, &compareB })
    {
        button->setComponentID (button == &compareA ? "compareA" : "compareB");
        button->setTitle (button == &compareA ? "Compare A" : "Compare B");
        button->onClick = [this, slot = button == &compareA ? 0 : 1] { selectCompareSlot (slot); };
        faceplate.addAndMakeVisible (button);
    }

    // OLED screen
    faceplate.addAndMakeVisible (display);
    display.search.onTextChange = [this] { updateSearch(); };
    display.search.onReturnKey = [this] { loadPreset (searchResults.getSelectedPreset()); };
    display.search.onEscapeKey = [this] { closeSearch (true); };
    display.search.addKeyListener (this);

    // Modules
    for (int i = 0; i < axeia::ModulePanel::numModules; ++i)
    {
        auto& pill = modulePills[(size_t) i];
        pill.setButtonText (axeia::ModulePanel::getModuleName (i));
        pill.setComponentID ("module" + juce::String (i));
        pill.onClick = [this, i] { setOpenModule (openModule == i ? -1 : i); };
        faceplate.addAndMakeVisible (pill);
    }

    faceplate.addChildComponent (modulePanel);

    // Knobs and bypass
    namespace ID = axeia::ParamID;
    knobs[0] = std::make_unique<axeia::MacroKnob> (p.apvts, ID::tune,        "TUNE");
    knobs[1] = std::make_unique<axeia::MacroKnob> (p.apvts, ID::clarity,     "CLARITY");
    knobs[2] = std::make_unique<axeia::MacroKnob> (p.apvts, ID::compression, "COMPRESSION");
    knobs[3] = std::make_unique<axeia::MacroKnob> (p.apvts, ID::reverb,      "REVERB");
    knobs[4] = std::make_unique<axeia::MacroKnob> (p.apvts, ID::delay,       "DELAY");

    for (auto& knob : knobs)
        faceplate.addAndMakeVisible (*knob);

    bypassButton.setComponentID ("bypass");
    faceplate.addAndMakeVisible (bypassButton);

    // Last, so that it covers everything else
    searchResults.setComponentID ("searchResults");
    searchResults.onChoose = [this] (int index) { loadPreset (index); };
    faceplate.addChildComponent (searchResults);
    faceplate.addMouseListener (this, true);

    layoutFaceplate();
    sendLookAndFeelChange(); // the sliders created their text boxes before the theme was set

    // Discards peaks collected while the window was closed.
    for (auto& peak : audioProcessor.meters.inputPeaks)   peak.store (0.0f);
    for (auto& peak : audioProcessor.meters.outputPeaks)  peak.store (0.0f);

    timerCallback();
    startTimerHz (axeia::refreshRateHz);

    // Read first: the calls below resize the window, which overwrites the saved width.
    const auto savedWidth = audioProcessor.editorWidth.load();

    setResizable (true, true);
    setResizeLimits (baseWidth * 3 / 4, baseHeight * 3 / 4, baseWidth * 5 / 2, baseHeight * 5 / 2);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / baseHeight);

    const auto width = juce::jlimit (baseWidth * 3 / 4, baseWidth * 5 / 2, savedWidth);
    setSize (width, juce::roundToInt (width * (double) baseHeight / baseWidth));
}

AxeiaVocalAudioProcessorEditor::~AxeiaVocalAudioProcessorEditor()
{
    stopTimer();
    juce::PopupMenu::dismissAllActiveMenus();
    faceplate.removeMouseListener (this);
    display.search.removeKeyListener (this);
    setLookAndFeel (nullptr);
}

//==============================================================================
void AxeiaVocalAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (AxeiaColours::charcoal);
}

void AxeiaVocalAudioProcessorEditor::resized()
{
    faceplate.setTransform (juce::AffineTransform::scale ((float) getWidth() / baseWidth, (float) getHeight() / baseHeight));
    audioProcessor.editorWidth.store (getWidth());
}

void AxeiaVocalAudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
{
    using namespace AxeiaColours;
    const auto width = (float) getWidth(), height = (float) getHeight();

    g.fillAll (charcoal);

    // Fine horizontal grain
    juce::Random random (7);

    for (float y = 0.0f; y < height; y += 2.0f)
    {
        g.setColour (juce::Colours::white.withAlpha (random.nextFloat() * 0.014f));
        g.fillRect (0.0f, y, width, 1.0f);
    }

    // Top bar
    g.setGradientFill (juce::ColourGradient::vertical (panelLight, 0.0f, panel, 48.0f));
    g.fillRect (0.0f, 0.0f, width, 48.0f);
    juce::ColourGradient goldLine (goldDark, 0.0f, 0.0f, goldDark, width, 0.0f, false);
    goldLine.addColour (0.3, gold);
    goldLine.addColour (0.5, goldDark);
    goldLine.addColour (0.75, gold);
    g.setGradientFill (goldLine);
    g.fillRect (0.0f, 47.0f, width, 1.5f);

    const auto logoFont = CustomLookAndFeel::font (19.0f, true, 0.06f);
    g.setFont (logoFont);
    g.setColour (gold);
    g.drawText ("AXEIA", 16, 5, 80, 22, juce::Justification::centredLeft);
    g.setColour (text);
    g.drawText ("VOCAL", 22 + juce::roundToInt (juce::GlyphArrangement::getStringWidth (logoFont, "AXEIA")), 5, 90, 22,
                juce::Justification::centredLeft);

    g.setFont (CustomLookAndFeel::font (12.0f));
    g.setColour (textDim);
    g.drawText ("by " JucePlugin_Manufacturer, 16, 26, 150, 16, juce::Justification::centredLeft);

    // Footer
    g.drawText (JucePlugin_Name " " JucePlugin_VersionString, 16, 483, 200, 14, juce::Justification::centredLeft);
    g.drawText (JucePlugin_Manufacturer, 620, 483, 206, 14, juce::Justification::centredRight);

    g.setFont (CustomLookAndFeel::font (12.0f, true, 0.06f));
    g.setColour (textDim);
    g.drawText ("KEY",   174, 0, 30, 47, juce::Justification::centredLeft);
    g.drawText ("SCALE", 276, 0, 46, 47, juce::Justification::centredLeft);
    g.drawText ("A/B",   742, 0, 28, 47, juce::Justification::centredLeft);
}

void AxeiaVocalAudioProcessorEditor::layoutFaceplate()
{
    faceplate.setBounds (0, 0, baseWidth, baseHeight);

    keyBox.setBounds (204, 10, 60, 28);
    scaleBox.setBounds (322, 10, 142, 28);
    presetButton.setBounds (478, 10, 250, 28);
    compareA.setBounds (772, 10, 36, 28);
    compareB.setBounds (808, 10, 36, 28);

    auto area = juce::Rectangle<int> (baseWidth, baseHeight).reduced (16, 0).withTrimmedTop (57).withTrimmedBottom (18); // footer
    display.setBounds (area.removeFromTop (138));
    searchResults.setBounds (display.getBounds().reduced (68, 0).withY (display.getY() + 39)
                                 .withHeight (searchResults.getIdealHeight()));
    area.removeFromTop (9);

    auto pillRow = area.removeFromTop (30);
    const auto pillWidth = (pillRow.getWidth() - 4 * 8) / axeia::ModulePanel::numModules;

    for (auto& pill : modulePills)
    {
        pill.setBounds (pillRow.removeFromLeft (pillWidth));
        pillRow.removeFromLeft (8);
    }

    area.removeFromTop (8);

    // The knobs use the full height until a module is opened.
    if (openModule >= 0)
    {
        modulePanel.setBounds (area.removeFromTop (68));
        area.removeFromTop (6);
    }

    // Keeps names and values close to the dials when there is height to spare.
    area = area.withSizeKeepingCentre (area.getWidth(), juce::jmin (area.getHeight(), 192));

    bypassButton.setBounds (area.removeFromRight (104));
    const auto knobWidth = area.getWidth() / (int) knobs.size();

    for (auto& knob : knobs)
        knob->setBounds (area.removeFromLeft (knobWidth));
}

//==============================================================================
void AxeiaVocalAudioProcessorEditor::setOpenModule (int module)
{
    openModule = module;

    for (size_t i = 0; i < modulePills.size(); ++i)
        modulePills[i].setToggleState ((int) i == module, juce::dontSendNotification);

    if (module >= 0)
        modulePanel.showModule (module);

    modulePanel.setVisible (module >= 0);
    layoutFaceplate();
}

void AxeiaVocalAudioProcessorEditor::selectCompareSlot (int slot)
{
    audioProcessor.selectCompareSlot (slot);
    timerCallback();
}

void AxeiaVocalAudioProcessorEditor::showPresetMenu()
{
    closeSearch (true);

    juce::PopupMenu menu;
    menu.setLookAndFeel (&lookAndFeel);

    const auto current = audioProcessor.getCurrentArtistPreset();
    juce::String category;
    juce::PopupMenu categoryMenu;
    auto containsCurrent = false;
    auto index = 0;

    const auto addCategory = [&]
    {
        if (category.isNotEmpty())
            menu.addSubMenu (category, categoryMenu, true, nullptr, containsCurrent);

        categoryMenu.clear();
        containsCurrent = false;
    };

    // Presets of one category are always next to each other in the list.
    for (const auto& preset : ArtistPresets::getAllPresets())
    {
        const auto presetCategory = juce::String::fromUTF8 (preset.category);

        if (presetCategory != category)
        {
            addCategory();
            category = presetCategory;
        }

        categoryMenu.addItem (index + 1, juce::String::fromUTF8 (preset.name), true, index == current);
        containsCurrent = containsCurrent || index == current;
        ++index;
    }

    addCategory();

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton).withDeletionCheck (*this),
                        [safeThis = juce::Component::SafePointer<AxeiaVocalAudioProcessorEditor> (this)] (int result)
                        {
                            if (safeThis != nullptr && result > 0)
                                safeThis->loadPreset (result - 1);
                        });
}

void AxeiaVocalAudioProcessorEditor::loadPreset (int index)
{
    if (index < 0)
        return;

    audioProcessor.loadArtistPreset (index);
    closeSearch (true);
    timerCallback();
}

//==============================================================================
void AxeiaVocalAudioProcessorEditor::updateSearch()
{
    const auto query = display.search.getText();

    if (query.trim().isEmpty())
    {
        searchResults.setVisible (false);
        return;
    }

    auto results = axeia::PresetSearch::find (query);

    // Typing an artist's full name loads the preset straight away.
    if (! results.empty() && axeia::PresetSearch::isExactName (query, results.front())
        && results.front() != audioProcessor.getCurrentArtistPreset())
    {
        audioProcessor.loadArtistPreset (results.front());
        timerCallback();
    }

    searchResults.setResults (std::move (results));
    searchResults.setSize (searchResults.getWidth(), searchResults.getIdealHeight());
    searchResults.setVisible (true);
}

void AxeiaVocalAudioProcessorEditor::closeSearch (bool clearText)
{
    searchResults.setVisible (false);

    if (clearText)
        display.search.setText ({}, false);

    if (display.search.hasKeyboardFocus (true))
        display.search.giveAwayKeyboardFocus();
}

bool AxeiaVocalAudioProcessorEditor::keyPressed (const juce::KeyPress& key, juce::Component*)
{
    if (! searchResults.isVisible())
        return false;

    if (key == juce::KeyPress::downKey)  { searchResults.moveSelection (1);  return true; }
    if (key == juce::KeyPress::upKey)    { searchResults.moveSelection (-1); return true; }

    return false;
}

void AxeiaVocalAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    const auto* clicked = event.originalComponent;
    const auto isInside = [clicked] (const juce::Component& component)
    {
        return clicked == &component || component.isParentOf (clicked);
    };

    if (isInside (display.search))
    {
        if (display.search.getText().trim().isNotEmpty())
            searchResults.setVisible (true);
    }
    else if (! isInside (searchResults))
    {
        closeSearch (false);
    }
}

//==============================================================================
axeia::OledDisplay::Content AxeiaVocalAudioProcessorEditor::createDisplayContent() const
{
    using S = VocalDspSettings;
    const auto separator = juce::String::fromUTF8 ("  \xC2\xB7  ");
    const auto index = audioProcessor.getCurrentArtistPreset();

    axeia::OledDisplay::Content content;
    content.edited = ! audioProcessor.matchesCurrentArtistPreset();

    if (index >= 0)
    {
        const auto& preset = ArtistPresets::get (index);
        content.name = juce::String::fromUTF8 (preset.name);
        content.category = juce::String::fromUTF8 (preset.category);
        content.description = juce::String::fromUTF8 (preset.description);

        juce::StringArray tags;

        for (const auto* tag : preset.tags)
            tags.add (juce::String::fromUTF8 (tag));

        content.tags = tags.joinIntoString (", ");
    }
    else
    {
        content.name = "Default";
        content.description = "Balanced vocal chain. Choose an artist preset or search above.";
        content.edited = false;
    }

    const auto value = [this] (float S::* member)
    {
        size_t i = 0;

        while (vocalDspFields[i].member != member)
            ++i;

        return axeia::formatDspValue (member, audioProcessor.getDspValue (i));
    };

    // The retune time depends on the TUNE knob, so show the one in use.
    VocalDspSettings tuneDsp;
    tuneDsp.retuneMs = audioProcessor.getDspValue (0);
    static_assert (vocalDspFields[0].member == &S::retuneMs);
    const auto tune = audioProcessor.apvts.getRawParameterValue (axeia::ParamID::tune)->load() * 0.01f;

    content.chain = juce::StringArray { tune > 0.0f ? "Retune " + axeia::formatDspValue (&S::retuneMs, axeia::getRetuneMs (tune, tuneDsp))
                                                    : juce::String ("Tune off"),
                                        "HPF " + value (&S::highpassHz),
                                        "Air " + value (&S::airDb),
                                        "Comp " + value (&S::ratio),
                                        "Reverb " + value (&S::reverbSeconds),
                                        "Delay " + value (&S::delayBeats) }.joinIntoString (separator);

    const auto& meters = audioProcessor.meters;
    content.status = "Note " + axeia::getNoteName (meters.detectedNote.load())
                   + separator + "GR " + juce::String (std::abs (meters.gainReductionDb.load()), 1) + " dB";
    return content;
}

void AxeiaVocalAudioProcessorEditor::timerCallback()
{
    auto& meters = audioProcessor.meters;
    display.inputMeter.update (meters.inputPeaks[0].exchange (0.0f), meters.inputPeaks[1].exchange (0.0f));
    display.outputMeter.update (meters.outputPeaks[0].exchange (0.0f), meters.outputPeaks[1].exchange (0.0f));

    const auto content = createDisplayContent();
    display.setContent (content);
    presetButton.setButtonText (audioProcessor.getCurrentArtistPreset() >= 0 ? content.name : juce::String ("Choose artist preset"));

    const auto slot = audioProcessor.getCompareSlot();
    compareA.setToggleState (slot == 0, juce::dontSendNotification);
    compareB.setToggleState (slot == 1, juce::dontSendNotification);

    modulePanel.refresh();
}
