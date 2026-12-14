#include "PluginEditor.h"
#include "SoftClipCurve.h"

namespace
{
const auto background = juce::Colour (0xff111114);
const auto panel = juce::Colour (0xff18181d);
const auto border = juce::Colour (0xff393940);
const auto grid = juce::Colour (0xff292930);
const auto primaryText = juce::Colour (0xfffaf4f0);
const auto mutedText = juce::Colour (0xffb9b1b5);
const auto accent = juce::Colour (0xffff5947);
const auto hotAccent = juce::Colour (0xffff8271);

juce::Font font (float height, int style = juce::Font::plain)
{
    return juce::Font (juce::FontOptions { height, style });
}

juce::String tickLabel (int db)
{
    return (db > 0 ? juce::String ("+") : juce::String()) + juce::String (db);
}
}

GangsClipperAudioProcessorEditor::ControlLookAndFeel::ControlLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, primaryText);
    setColour (juce::Slider::textBoxBackgroundColourId, background);
    setColour (juce::Slider::textBoxOutlineColourId, border);
    setColour (juce::Slider::textBoxHighlightColourId, accent.withAlpha (0.35f));
}

void GangsClipperAudioProcessorEditor::ControlLookAndFeel::drawRotarySlider (
    juce::Graphics& g, int x, int y, int width, int height, float position,
    float startAngle, float endAngle, juce::Slider& slider)
{
    const auto area = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                              static_cast<float> (width), static_cast<float> (height));
    const auto centre = area.getCentre();
    const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.42f;
    const auto angle = juce::jmap (position, startAngle, endAngle);
    const auto highlighted = slider.isMouseOverOrDragging() || slider.hasKeyboardFocus (true);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    const juce::PathStrokeType arcStroke (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (border);
    g.strokePath (track, arcStroke);

    if (position > 0.0f)
    {
        juce::Path activeTrack;
        activeTrack.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (highlighted ? hotAccent : accent);
        g.strokePath (activeTrack, arcStroke);
    }

    const auto capRadius = radius * 0.77f;
    const auto cap = juce::Rectangle<float> (capRadius * 2.0f, capRadius * 2.0f).withCentre (centre);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff43434a), cap.getTopLeft(),
                                             juce::Colour (0xff242429), cap.getBottomRight(), false));
    g.fillEllipse (cap);
    g.setColour (highlighted ? mutedText : border);
    g.drawEllipse (cap, 1.0f);

    const juce::Point<float> direction { std::sin (angle), -std::cos (angle) };
    g.setColour (primaryText);
    g.drawLine ({ centre + direction * (capRadius * 0.52f), centre + direction * (capRadius * 0.86f) }, 2.5f);
}

void GangsClipperAudioProcessorEditor::ControlLookAndFeel::drawToggleButton (
    juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool pressed)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    const auto on = button.getToggleState();
    const auto hasFocus = button.hasKeyboardFocus (true);
    g.setColour (on ? juce::Colour (0xff34201f) : (pressed ? border : panel));
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (on ? accent : ((highlighted || hasFocus) ? mutedText : border));
    g.drawRoundedRectangle (bounds, 6.0f, 1.0f);

    const auto indicator = juce::Rectangle<float> (10.0f, 10.0f)
        .withCentre ({ bounds.getX() + 17.0f, bounds.getCentreY() });
    g.setColour (on ? accent : mutedText);
    if (on)
        g.fillRoundedRectangle (indicator, 2.0f);
    else
        g.drawRoundedRectangle (indicator, 2.0f, 1.0f);

    g.setFont (font (14.0f, juce::Font::bold));
    g.setColour (primaryText);
    g.drawFittedText (button.getButtonText(), bounds.withTrimmedLeft (30.0f).withTrimmedRight (8.0f)
                                               .toNearestInt(), juce::Justification::centredLeft, 1);
}

GangsClipperAudioProcessorEditor::TransferDisplay::TransferDisplay (juce::AudioProcessorValueTreeState& state)
    : threshold (state.getRawParameterValue (GangsClipperAudioProcessor::thresholdId)),
      post (state.getRawParameterValue (GangsClipperAudioProcessor::postGainId)),
      mix (state.getRawParameterValue (GangsClipperAudioProcessor::mixId))
{
    setTitle ("Transfer curve, input and output in dBFS");
    timerCallback();
    startTimerHz (60);
}

void GangsClipperAudioProcessorEditor::TransferDisplay::timerCallback()
{
    const auto currentThreshold = threshold->load (std::memory_order_relaxed);
    const auto currentPost = post->load (std::memory_order_relaxed);
    const auto currentMix = mix->load (std::memory_order_relaxed);
    if (currentThreshold == shownThreshold && currentPost == shownPost && currentMix == shownMix)
        return;

    shownThreshold = currentThreshold;
    shownPost = currentPost;
    shownMix = currentMix;
    repaint();
}

void GangsClipperAudioProcessorEditor::TransferDisplay::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (panel);
    g.fillRoundedRectangle (area, 10.0f);
    g.setColour (border);
    g.drawRoundedRectangle (area, 10.0f, 1.0f);

    area.reduce (16.0f, 12.0f);
    auto heading = area.removeFromTop (28.0f);
    g.setFont (font (15.0f, juce::Font::bold));
    g.setColour (primaryText);
    g.drawText ("Transfer curve", heading.removeFromLeft (180.0f), juce::Justification::centredLeft);
    g.setFont (font (12.0f));
    g.setColour (mutedText);
    g.drawText ("Output (dBFS)", heading, juce::Justification::centredRight);

    auto horizontalLabel = area.removeFromBottom (16.0f);
    g.drawText ("Input (dBFS)", horizontalLabel, juce::Justification::centred);
    const auto plot = area.withTrimmedLeft (34.0f).withTrimmedRight (14.0f)
                          .withTrimmedTop (4.0f).withTrimmedBottom (20.0f);
    const auto xAt = [plot] (float db) { return juce::jmap (db, -30.0f, 12.0f, plot.getX(), plot.getRight()); };
    const auto yAt = [plot] (float db) { return juce::jmap (db, -30.0f, 12.0f, plot.getBottom(), plot.getY()); };

    g.setColour (background);
    g.fillRect (plot);
    for (const auto db : { -30, -20, -10, 0, 6, 12 })
    {
        const auto x = xAt (static_cast<float> (db));
        const auto y = yAt (static_cast<float> (db));
        g.setColour (db == 0 ? border : grid);
        g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
        g.drawHorizontalLine (juce::roundToInt (y), plot.getX(), plot.getRight());
        g.setColour (mutedText);
        g.drawText (tickLabel (db), juce::Rectangle<float> { x - 14.0f, plot.getBottom() + 3.0f, 28.0f, 14.0f },
                    juce::Justification::centred);
        g.drawText (tickLabel (db), juce::Rectangle<float> { plot.getX() - 35.0f, y - 7.0f, 28.0f, 14.0f },
                    juce::Justification::centredRight);
    }

    const auto knee = gangs::thresholdFromDb (shownThreshold);
    const auto gain = juce::Decibels::decibelsToGain (shownPost);
    const auto wet = shownMix * 0.01f;
    const auto outputAt = [knee, gain, wet] (float input)
    {
        return juce::Decibels::gainToDecibels (std::lerp (input, gangs::softClip (input, knee) * gain, wet));
    };

    constexpr auto points = 256;
    juce::Path curve;
    curve.startNewSubPath (xAt (-30.0f), yAt (outputAt (juce::Decibels::decibelsToGain (-30.0f))));
    for (int point = 1; point <= points; ++point)
    {
        const auto db = -30.0f + 42.0f * (static_cast<float> (point) / static_cast<float> (points));
        curve.lineTo (xAt (db), yAt (outputAt (juce::Decibels::decibelsToGain (db))));
    }

    const juce::Graphics::ScopedSaveState clipToPlot (g);
    g.reduceClipRegion (plot.toNearestInt().expanded (1));
    constexpr float dash[] { 5.0f, 5.0f };
    g.setColour (mutedText.withAlpha (0.42f));
    g.drawDashedLine ({ plot.getBottomLeft(), plot.getTopRight() }, dash, 2);
    const auto kneeX = xAt (juce::Decibels::gainToDecibels (knee));
    const auto kneeY = yAt (outputAt (knee));
    g.setColour (accent.withAlpha (0.48f));
    g.drawDashedLine ({ kneeX, plot.getY(), kneeX, plot.getBottom() }, dash, 2);
    g.setColour (accent.withAlpha (0.2f));
    g.strokePath (curve, juce::PathStrokeType (7.0f));
    g.setColour (hotAccent);
    g.strokePath (curve, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved));
    g.fillEllipse (kneeX - 3.5f, kneeY - 3.5f, 7.0f, 7.0f);
}

GangsClipperAudioProcessorEditor::GangsClipperAudioProcessorEditor (GangsClipperAudioProcessor& processor)
    : AudioProcessorEditor (processor), transferDisplay (processor.parameters)
{
    setOpaque (true);
    setTitle ("GANGS CLIPPER");
    addAndMakeVisible (transferDisplay);

    const auto setupKnob = [this] (juce::Slider& knob, juce::Label& label, const juce::String& name,
                                   const juce::String& caption)
    {
        knob.setLookAndFeel (&controlStyle);
        knob.setName (name);
        knob.setTitle (name);
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f,
                                  juce::MathConstants<float>::pi * 2.78f, true);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 82, 24);
        addAndMakeVisible (knob);

        label.setText (caption, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, primaryText);
        label.setFont (font (14.0f, juce::Font::bold));
        label.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (label);
    };

    setupKnob (thresholdKnob, thresholdLabel, "Threshold", "Threshold (dB)");
    setupKnob (postKnob, postLabel, "Post Gain", "Post Gain (dB)");
    setupKnob (mixKnob, mixLabel, "Mix", "Mix (%)");
    oversamplingButton.setLookAndFeel (&controlStyle);
    addAndMakeVisible (oversamplingButton);

    auto& state = processor.parameters;
    thresholdAttachment = std::make_unique<SliderAttachment> (state, GangsClipperAudioProcessor::thresholdId, thresholdKnob);
    postAttachment = std::make_unique<SliderAttachment> (state, GangsClipperAudioProcessor::postGainId, postKnob);
    mixAttachment = std::make_unique<SliderAttachment> (state, GangsClipperAudioProcessor::mixId, mixKnob);
    oversamplingAttachment = std::make_unique<ButtonAttachment> (state, GangsClipperAudioProcessor::oversamplingId,
                                                                 oversamplingButton);

    setResizable (true, true);
    setResizeLimits (640, 430, 1120, 720);
    setSize (790, 490);
}

GangsClipperAudioProcessorEditor::~GangsClipperAudioProcessorEditor()
{
    for (auto* slider : { &thresholdKnob, &postKnob, &mixKnob })
        slider->setLookAndFeel (nullptr);
    oversamplingButton.setLookAndFeel (nullptr);
}

void GangsClipperAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setColour (accent);
    g.fillRect (20, 0, 54, 3);
    g.setColour (primaryText);
    g.setFont (font (40.0f, juce::Font::bold | juce::Font::italic));
    g.drawFittedText ("GANGS CLIPPER", { 20, 9, getWidth() - 220, 49 }, juce::Justification::centredLeft, 1);
    g.setColour (mutedText);
    g.setFont (font (12.0f, juce::Font::bold));
    g.drawText ("GANGS AUDIO", 23, 55, 160, 17, juce::Justification::centredLeft);

    const auto controls = juce::Rectangle<float> (20.0f, static_cast<float> (getHeight() - 155),
                                                  static_cast<float> (getWidth() - 40), 135.0f);
    g.setColour (panel);
    g.fillRoundedRectangle (controls, 10.0f);
    g.setColour (border);
    g.drawRoundedRectangle (controls.reduced (0.5f), 10.0f, 1.0f);
    for (const auto division : { 1.0f, 2.0f })
    {
        const auto x = controls.getX() + controls.getWidth() * (division / 3.0f);
        g.drawVerticalLine (juce::roundToInt (x), controls.getY() + 16.0f, controls.getBottom() - 16.0f);
    }
}

void GangsClipperAudioProcessorEditor::resized()
{
    oversamplingButton.setBounds (getWidth() - 186, 24, 166, 34);
    transferDisplay.setBounds (20, 82, getWidth() - 40, getHeight() - 249);

    auto controls = juce::Rectangle<int> (20, getHeight() - 155, getWidth() - 40, 135).reduced (0, 8);
    const auto width = controls.getWidth() / 3;
    const auto placeKnob = [width] (juce::Slider& knob, juce::Label& label, juce::Rectangle<int> lane)
    {
        label.setBounds (lane.removeFromTop (22));
        knob.setBounds (lane.withSizeKeepingCentre (juce::jmin (width, 140), lane.getHeight()));
    };
    placeKnob (thresholdKnob, thresholdLabel, controls.removeFromLeft (width));
    placeKnob (postKnob, postLabel, controls.removeFromLeft (width));
    placeKnob (mixKnob, mixLabel, controls);
}
