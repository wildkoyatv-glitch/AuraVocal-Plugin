/*
  ==============================================================================
    Axeia Vocal - PluginEditor.h
  ==============================================================================
*/

#pragma once

#include "CustomLookAndFeel.h"
#include "PluginProcessor.h"

#include <functional>
#include <memory>
#include <vector>

namespace axeia
{

//==============================================================================
/** Finds presets by artist name, category, tag or description. */
namespace PresetSearch
{
    /** Preset indexes, best match first. Ignores case, accents and punctuation. */
    std::vector<int> find (const juce::String& query);

    /** True when the query is exactly this preset's name. */
    bool isExactName (const juce::String& query, int presetIndex);
}

//==============================================================================
/** Two-channel segmented level meter. */
class LevelMeter final : public juce::Component
{
public:
    explicit LevelMeter (const juce::String& labelText);

    /** Call at a steady rate with the highest level since the last call. */
    void update (float leftPeak, float rightPeak);
    void paint (juce::Graphics&) override;

private:
    static constexpr float minimumDb = -60.0f;

    juce::String label;
    std::array<float, 2> levelDb { minimumDb, minimumDb }, holdDb { minimumDb, minimumDb };
    std::array<int, 2> holdFrames {};
};

//==============================================================================
/** The OLED screen: preset information, search bar and level meters. */
class OledDisplay final : public juce::Component
{
public:
    struct Content
    {
        juce::String name, category, description, tags, chain, status;
        bool edited = false;

        bool operator== (const Content& other) const
        {
            return name == other.name && category == other.category && description == other.description
                && tags == other.tags && chain == other.chain && status == other.status && edited == other.edited;
        }
    };

    OledDisplay();

    void setContent (const Content&);
    void paint (juce::Graphics&) override;
    void resized() override;

    juce::TextEditor search;
    LevelMeter inputMeter { "IN" }, outputMeter { "OUT" };

private:
    Content content;
};

//==============================================================================
/** Dropdown list of search results. Never takes keyboard focus from the search bar. */
class SearchResults final : public juce::Component
{
public:
    SearchResults();

    void setResults (std::vector<int> newResults);
    void moveSelection (int delta);

    /** Highlighted preset index, or -1 when there are no results. */
    int getSelectedPreset() const;
    int getIdealHeight() const;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    std::function<void (int)> onChoose;

private:
    static constexpr int rowHeight = 27, maxVisibleRows = 8;

    int getRowAt (juce::Point<int>) const;
    void setFirstRow (int);

    std::vector<int> results;
    int selectedRow = 0, firstRow = 0;
    float wheelRemainder = 0.0f;
};

//==============================================================================
/** Button that looks like a combo box. Unlike a ComboBox, it lets the current
    preset be chosen again, which restores it after editing. */
class PresetMenuButton final : public juce::Button
{
public:
    PresetMenuButton() : juce::Button ("Artist preset") {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

//==============================================================================
/** Large rotary macro knob with its name and value. */
class MacroKnob final : public juce::Component
{
public:
    MacroKnob (juce::AudioProcessorValueTreeState&, const char* parameterID, const juce::String& name);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::String name;
    juce::Slider slider;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

//==============================================================================
/** Small fader for one detailed DSP setting. */
class FineControl final : public juce::Component
{
public:
    FineControl (AxeiaVocalAudioProcessor&, float VocalDspSettings::* member, const juce::String& name);

    /** Follows changes made elsewhere, such as loading a preset. */
    void refresh();

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    AxeiaVocalAudioProcessor& processor;
    float VocalDspSettings::* member;
    size_t fieldIndex = 0;
    juce::String name;
    juce::Slider slider;
};

//==============================================================================
/** Shows the fine-tune controls of one module at a time. */
class ModulePanel final : public juce::Component
{
public:
    static constexpr int numModules = 5;

    explicit ModulePanel (AxeiaVocalAudioProcessor&);

    static juce::String getModuleName (int module);
    void showModule (int module);
    void refresh();

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    std::array<std::vector<std::unique_ptr<FineControl>>, numModules> controls;
    int currentModule = 0;
};

} // namespace axeia

//==============================================================================
class AxeiaVocalAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                            private juce::Timer,
                                            private juce::KeyListener
{
public:
    explicit AxeiaVocalAudioProcessorEditor (AxeiaVocalAudioProcessor&);
    ~AxeiaVocalAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    static constexpr int baseWidth = 860, baseHeight = 500;

private:
    /** Everything is laid out at 860 x 500 in here, then scaled to the window. */
    struct Faceplate final : public juce::Component
    {
        void paint (juce::Graphics&) override;
    };

    void timerCallback() override;
    using juce::Component::keyPressed;
    bool keyPressed (const juce::KeyPress&, juce::Component*) override;

    void layoutFaceplate();
    void setOpenModule (int module);
    void showPresetMenu();
    void loadPreset (int index);
    void updateSearch();
    void closeSearch (bool clearText);
    void selectCompareSlot (int slot);
    axeia::OledDisplay::Content createDisplayContent() const;

    //==============================================================================
    AxeiaVocalAudioProcessor& audioProcessor;
    CustomLookAndFeel lookAndFeel; // must outlive every component below

    Faceplate faceplate;

    juce::ComboBox keyBox, scaleBox;
    axeia::PresetMenuButton presetButton;
    juce::TextButton compareA { "A" }, compareB { "B" };

    axeia::OledDisplay display;
    std::array<juce::TextButton, axeia::ModulePanel::numModules> modulePills;
    axeia::ModulePanel modulePanel;
    std::array<std::unique_ptr<axeia::MacroKnob>, 5> knobs;
    juce::ToggleButton bypassButton { "BYPASS" };
    axeia::SearchResults searchResults;

    juce::AudioProcessorValueTreeState::ComboBoxAttachment keyAttachment, scaleAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAttachment;

    int openModule = -1; // -1 when the fine-tune panel is closed

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AxeiaVocalAudioProcessorEditor)
};
