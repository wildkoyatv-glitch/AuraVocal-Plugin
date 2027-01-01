/*
  ==============================================================================
    Axeia Vocal - CustomLookAndFeel.h

    Matte obsidian studio hardware theme. Everything is drawn as vectors, so it
    stays sharp at any window size. Needs JUCE 8 or later.
  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <cmath>

//==============================================================================
namespace AxeiaColours
{
    inline const juce::Colour charcoal    { 0xff141619 };
    inline const juce::Colour panel       { 0xff1b1e22 };
    inline const juce::Colour panelLight  { 0xff262a30 };
    inline const juce::Colour outline     { 0xff33383f };
    inline const juce::Colour oled        { 0xff060809 };
    inline const juce::Colour gold        { 0xffe2b878 };
    inline const juce::Colour goldDark    { 0xff7d6138 };
    inline const juce::Colour emerald     { 0xff2ceaa3 };
    inline const juce::Colour warning     { 0xffff5f56 };
    inline const juce::Colour text        { 0xffeceef0 };
    inline const juce::Colour textDim     { 0xff9aa1aa };
}

//==============================================================================
class CustomLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    CustomLookAndFeel()
    {
        using namespace AxeiaColours;
        const auto clear = juce::Colours::transparentBlack;

        setColour (juce::ResizableWindow::backgroundColourId, charcoal);

        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::arrowColourId, gold);

        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::headerTextColourId, gold);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, emerald.withAlpha (0.18f));
        setColour (juce::PopupMenu::highlightedTextColourId, emerald);

        setColour (juce::TextEditor::textColourId, text);
        setColour (juce::TextEditor::highlightColourId, emerald.withAlpha (0.3f));
        setColour (juce::TextEditor::highlightedTextColourId, text);
        setColour (juce::CaretComponent::caretColourId, emerald);

        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxBackgroundColourId, clear);
        setColour (juce::Slider::textBoxOutlineColourId, clear);
        setColour (juce::Slider::textBoxHighlightColourId, emerald.withAlpha (0.3f));
        setColour (juce::Label::textColourId, text);
        setColour (juce::Label::textWhenEditingColourId, text);
        setColour (juce::Label::backgroundWhenEditingColourId, oled);
        setColour (juce::Label::outlineWhenEditingColourId, emerald);

        setColour (juce::TextButton::textColourOffId, textDim);
        setColour (juce::TextButton::textColourOnId, emerald);
    }

    //==============================================================================
    static juce::Font font (float height, bool bold = false, float letterSpacing = 0.0f)
    {
        return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain))
                   .withExtraKerningFactor (letterSpacing);
    }

    /** Strokes a path with a soft halo around it. */
    static void strokeGlowing (juce::Graphics& g, const juce::Path& path, juce::Colour colour, float thickness)
    {
        const auto stroke = [&] (float width, float alpha)
        {
            g.setColour (colour.withMultipliedAlpha (alpha));
            g.strokePath (path, { width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
        };

        stroke (thickness * 4.0f, 0.07f);
        stroke (thickness * 2.6f, 0.12f);
        stroke (thickness * 1.6f, 0.25f);
        stroke (thickness, 1.0f);
    }

    /** A small indicator light. */
    static void drawLed (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour colour, bool on)
    {
        const auto circle = [&] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre); };

        if (on)
        {
            g.setColour (colour.withAlpha (0.12f));
            g.fillEllipse (circle (radius * 2.6f));
            g.setColour (colour.withAlpha (0.25f));
            g.fillEllipse (circle (radius * 1.7f));
        }

        g.setColour (on ? colour : AxeiaColours::outline);
        g.fillEllipse (circle (radius));
    }

    /** Dropdown style shared by the combo boxes and the preset menu button. */
    static void drawDropdown (juce::Graphics& g, juce::Rectangle<float> area, bool highlighted)
    {
        using namespace AxeiaColours;
        area = area.reduced (0.5f);

        g.setGradientFill (juce::ColourGradient::vertical (panelLight, area.getY(), panel, area.getBottom()));
        g.fillRoundedRectangle (area, 5.0f);
        g.setColour (highlighted ? gold : outline);
        g.drawRoundedRectangle (area, 5.0f, 1.0f);

        const auto centre = juce::Point<float> (area.getRight() - 13.0f, area.getCentreY());
        juce::Path arrow;
        arrow.startNewSubPath (centre.translated (-4.0f, -2.0f));
        arrow.lineTo (centre.translated (0.0f, 2.5f));
        arrow.lineTo (centre.translated (4.0f, -2.0f));
        g.setColour (gold);
        g.strokePath (arrow, { 1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
    }

    //==============================================================================
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float position,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        using namespace AxeiaColours;
        const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
        const auto centre = area.getCentre();
        const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 6.0f;

        if (radius < 8.0f)
            return;

        const auto angle = startAngle + position * (endAngle - startAngle);
        const auto circle = [&] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre); };

        // Scale marks
        for (int i = 0; i <= 10; ++i)
        {
            const auto tick = startAngle + (float) i * 0.1f * (endAngle - startAngle);
            g.setColour (i % 5 == 0 ? gold.withAlpha (0.8f) : textDim.withAlpha (0.45f));
            g.drawLine ({ centre.getPointOnCircumference (radius + 1.0f, tick),
                          centre.getPointOnCircumference (radius + (i % 5 == 0 ? 5.0f : 4.0f), tick) }, 1.2f);
        }

        // Progress arc
        const auto arcRadius = radius * 0.92f;
        const auto arcWidth = juce::jmax (2.5f, radius * 0.06f);

        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
        g.setColour (oled);
        g.strokePath (track, { arcWidth + 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });

        if (position > 0.001f)
        {
            juce::Path progress;
            progress.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
            strokeGlowing (g, progress, emerald, arcWidth);
        }

        // Drop shadow
        const auto bodyRadius = radius * 0.76f;
        const auto shadowCentre = centre.translated (0.0f, radius * 0.08f);
        juce::ColourGradient shadow (juce::Colours::black.withAlpha (0.65f), shadowCentre,
                                     juce::Colours::transparentBlack, shadowCentre.translated (bodyRadius * 1.15f, 0.0f), true);
        shadow.addColour (0.8, juce::Colours::black.withAlpha (0.5f));
        g.setGradientFill (shadow);
        g.fillEllipse (circle (bodyRadius * 1.15f).translated (0.0f, radius * 0.08f));

        // Brushed gold bezel: thin wedges imitate light on turned metal.
        constexpr int numWedges = 90;

        for (int i = 0; i < numWedges; ++i)
        {
            const auto from = juce::MathConstants<float>::twoPi * (float) i / numWedges;
            const auto shine = 0.5f + 0.5f * std::cos (2.0f * from - 1.2f);
            const auto grain = (float) ((i * 37) % 11) / 11.0f * 0.12f;

            juce::Path wedge;
            wedge.addPieSegment (circle (bodyRadius), from, from + juce::MathConstants<float>::twoPi / numWedges + 0.012f, 0.84f);
            g.setColour (goldDark.interpolatedWith (gold.brighter (0.25f), juce::jlimit (0.0f, 1.0f, shine * 0.9f + grain)));
            g.fillPath (wedge);
        }

        // Matte cap
        const auto capRadius = bodyRadius * 0.87f;
        g.setGradientFill ({ juce::Colour (0xff33383f), centre.translated (-capRadius * 0.5f, -capRadius * 0.8f),
                             juce::Colour (0xff15171a), centre.translated (capRadius * 0.5f, capRadius * 0.9f), false });
        g.fillEllipse (circle (capRadius));

        g.setColour (juce::Colours::white.withAlpha (0.025f));

        for (int i = 1; i < 6; ++i)
            g.drawEllipse (circle (capRadius * (0.15f * (float) i + 0.08f)), 0.7f);

        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (circle (capRadius), 1.0f);

        // Pointer
        juce::Path pointer;
        pointer.startNewSubPath (centre.getPointOnCircumference (capRadius * 0.52f, angle));
        pointer.lineTo (centre.getPointOnCircumference (capRadius * 0.86f, angle));

        if (slider.isMouseOverOrDragging())
            strokeGlowing (g, pointer, emerald, juce::jmax (2.0f, radius * 0.045f));
        else
        {
            g.setColour (gold);
            g.strokePath (pointer, { juce::jmax (2.0f, radius * 0.045f),
                                     juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
        }
    }

    //==============================================================================
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float position,
                           float minPosition, float maxPosition, juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        using namespace AxeiaColours;

        if (style != juce::Slider::LinearHorizontal)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, position, minPosition, maxPosition, style, slider);
            return;
        }

        const auto centreY = (float) y + (float) height * 0.5f;
        g.setColour (oled);
        g.fillRoundedRectangle ((float) x - 2.0f, centreY - 3.0f, (float) width + 4.0f, 6.0f, 3.0f);

        if (position > (float) x + 1.0f)
        {
            juce::Path line;
            line.startNewSubPath ((float) x, centreY);
            line.lineTo (position, centreY);
            strokeGlowing (g, line, emerald, 2.2f);
        }

        // Fader cap
        const auto cap = juce::Rectangle<float> (10.0f, 17.0f).withCentre ({ position, centreY });
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (cap.translated (0.0f, 1.5f), 2.5f);
        g.setGradientFill (juce::ColourGradient::vertical (gold.brighter (0.2f), cap.getY(), goldDark, cap.getBottom()));
        g.fillRoundedRectangle (cap, 2.5f);
        g.setColour (charcoal);
        g.fillRect (cap.withSizeKeepingCentre (1.5f, 11.0f));
    }

    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        auto* label = LookAndFeel_V4::createSliderTextBox (slider);
        label->setFont (font (slider.isRotary() ? 15.0f : 13.0f));
        label->setJustificationType (slider.isRotary() ? juce::Justification::centred : juce::Justification::centredRight);
        return label;
    }

    //==============================================================================
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                               bool highlighted, bool down) override
    {
        using namespace AxeiaColours;
        const auto area = button.getLocalBounds().toFloat().reduced (1.0f);
        const auto corner = juce::jmin (area.getHeight() * 0.5f, 14.0f);
        const auto on = button.getToggleState();

        g.setGradientFill (juce::ColourGradient::vertical (on || down ? oled : panelLight, area.getY(),
                                                           panel, area.getBottom()));
        g.fillRoundedRectangle (area, corner);

        if (on)
        {
            g.setColour (emerald.withAlpha (0.08f));
            g.fillRoundedRectangle (area, corner);
        }

        g.setColour (on ? emerald : highlighted ? gold : outline);
        g.drawRoundedRectangle (area, corner, on ? 1.4f : 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return font (13.0f, true, 0.08f); }

    /** The only ToggleButton in the plugin is BYPASS, drawn as a rocker switch. */
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool down) override
    {
        using namespace AxeiaColours;
        auto area = button.getLocalBounds().toFloat();
        const auto bypassed = button.getToggleState();
        const auto colour = bypassed ? warning : emerald;

        g.setFont (font (14.0f, true, 0.1f));
        g.setColour (text);
        g.drawText (button.getButtonText(), area.removeFromTop (20.0f), juce::Justification::centred);

        g.setFont (font (13.0f));
        g.setColour (colour);
        g.drawText (bypassed ? "Bypassed" : "Active", area.removeFromBottom (20.0f), juce::Justification::centred);

        drawLed (g, area.removeFromTop (20.0f).getCentre(), 4.0f, colour, true);

        // Gold frame
        const auto frame = area.withSizeKeepingCentre (52.0f, juce::jmin (area.getHeight() - 6.0f, 92.0f));
        g.setGradientFill ({ gold.brighter (0.2f), frame.getTopLeft(), goldDark, frame.getBottomRight(), false });
        g.fillRoundedRectangle (frame, 7.0f);
        g.setColour (oled);
        g.fillRoundedRectangle (frame.reduced (2.5f), 5.0f);

        // Rocker: the pressed half is dark, the raised half catches the light.
        const auto rocker = frame.reduced (5.0f);
        const auto lit  = juce::Colour (0xff474d56).brighter (highlighted ? 0.12f : 0.0f);
        const auto dark = juce::Colour (0xff1a1c20).darker (down ? 0.3f : 0.0f);
        juce::ColourGradient slope = juce::ColourGradient::vertical (bypassed ? lit : dark, rocker.getY(),
                                                                     bypassed ? dark : lit, rocker.getBottom());
        slope.addColour (0.49, bypassed ? lit.darker (0.25f) : dark.brighter (0.08f));
        slope.addColour (0.51, bypassed ? dark.brighter (0.08f) : lit.darker (0.25f));
        g.setGradientFill (slope);
        g.fillRoundedRectangle (rocker, 3.5f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRect (rocker.withSizeKeepingCentre (rocker.getWidth(), 1.0f));

        // I / O marks
        const auto top = rocker.getCentre().translated (0.0f, -rocker.getHeight() * 0.25f);
        const auto bottom = rocker.getCentre().translated (0.0f, rocker.getHeight() * 0.25f);
        g.setColour (bypassed ? textDim : emerald);
        g.fillRect (juce::Rectangle<float> (2.0f, 11.0f).withCentre (top));
        g.setColour (bypassed ? warning : textDim);
        g.drawEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (bottom), 1.8f);
    }

    //==============================================================================
    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        drawDropdown (g, juce::Rectangle<int> (width, height).toFloat(), box.isMouseOver (true) || box.isPopupActive());
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (14.0f); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (4, 1, box.getWidth() - 26, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    juce::Font getPopupMenuFont() override { return font (15.0f); }

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        g.fillAll (AxeiaColours::panel);
        g.setColour (AxeiaColours::goldDark);
        g.drawRect (0, 0, width, height);
    }

    //==============================================================================
    void fillTextEditorBackground (juce::Graphics& g, int width, int height, juce::TextEditor& editor) override
    {
        // Editors inside sliders are plain; the search bar is rounded.
        g.setColour (juce::Colour (0xff101417));

        if (dynamic_cast<juce::Label*> (editor.getParentComponent()) != nullptr)
            g.fillRect (0, 0, width, height);
        else
            g.fillRoundedRectangle (juce::Rectangle<int> (width, height).toFloat(), (float) height * 0.5f);
    }

    void drawTextEditorOutline (juce::Graphics& g, int width, int height, juce::TextEditor& editor) override
    {
        if (dynamic_cast<juce::Label*> (editor.getParentComponent()) != nullptr)
            return;

        g.setColour (editor.hasKeyboardFocus (true) ? AxeiaColours::emerald : AxeiaColours::outline);
        g.drawRoundedRectangle (juce::Rectangle<int> (width, height).toFloat().reduced (0.5f), (float) height * 0.5f, 1.0f);
    }

    void drawCornerResizer (juce::Graphics& g, int width, int height, bool over, bool dragging) override
    {
        g.setColour (AxeiaColours::gold.withAlpha (over || dragging ? 0.9f : 0.4f));

        for (const auto offset : { 0.35f, 0.6f })
            g.drawLine ((float) width * offset, (float) height - 2.0f, (float) width - 2.0f, (float) height * offset, 1.2f);
    }
};
