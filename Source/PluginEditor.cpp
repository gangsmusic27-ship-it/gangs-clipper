#include "PluginEditor.h"
#include <GangsClipperArtwork.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace
{
constexpr int panelWidth = 1160;
constexpr int panelHeight = 484;
constexpr auto twoPi = juce::MathConstants<float>::twoPi;
constexpr auto pi = juce::MathConstants<float>::pi;
constexpr auto toRadians = [] (float angle) { return pi * angle / 180.0f; };
const juce::Rectangle<float> glass { 36.5f, 106.5f, 1087.0f, 295.0f };
const juce::Colour highlight { 0xfff4f4f4 };
const juce::Colour starlight { 0xffecf0f4 };

juce::Image artwork (const void* data, int size)
{
    return juce::ImageCache::getFromMemory (data, size);
}

void drawArtwork (juce::Graphics& g, const juce::Image& image, juce::Rectangle<float> area)
{
    juce::Graphics::ScopedSaveState state (g);
    g.setOpacity (1.0f);
    g.drawImage (image, area, juce::RectanglePlacement::centred);
}

void drawDisc (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour colour)
{
    g.setColour (colour);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
}

void drawArc (juce::Graphics& g, juce::Point<float> centre, float radius, float from, float to,
              float width, juce::Colour colour)
{
    juce::Path path;
    path.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, from, to, true);
    g.setColour (colour);
    g.strokePath (path, juce::PathStrokeType (width, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
}

float randomUnit (std::uint32_t seed) noexcept
{
    seed = (seed ^ (seed >> 16)) * 0x45d9f3bu;
    seed = (seed ^ (seed >> 16)) * 0x45d9f3bu;
    return static_cast<float> (seed ^ (seed >> 16)) * (1.0f / 4294967295.0f);
}

struct Particle
{
    float radius;
    float angle;
    float scatter;
    float size;
    float light;
    float phase;
    float flicker;
    int band;
    int arm;
};

template <size_t size>
std::array<Particle, size> makeParticles (std::uint32_t layer)
{
    std::array<Particle, size> result {};
    for (size_t i = 0; i < size; ++i)
    {
        const auto seed = 3709u + static_cast<std::uint32_t> (i) * 103021u + layer * 864067u;
        const auto random = [seed] (std::uint32_t slot) { return randomUnit (seed + slot * 637771u); };
        result[i] = { random (0), random (1), random (2), random (3), random (4),
                      random (5) * twoPi, random (6) * twoPi,
                      static_cast<int> (i % 3), static_cast<int> (i % 3) };
    }
    return result;
}

class Galaxy
{
public:
    explicit Galaxy (GangsClipperAudioProcessor& audioProcessor) : processor (audioProcessor)
    {
        for (size_t i = 0; i < window.size(); ++i)
            window[i] = 0.5f - 0.5f * std::cos (twoPi * static_cast<float> (i) / static_cast<float> (fftSize - 1));
    }

    bool advance (float seconds)
    {
        const auto sampleRate = processor.getVisualiserSampleRate();
        if (sampleRate != lastSampleRate)
        {
            lastSampleRate = sampleRate;
            writeIndex = 0;
            historyLeft.fill (0.0f);
            historyRight.fill (0.0f);
            target.fill (0.0f);
        }

        const auto count = processor.readVisualiserSamples (incomingLeft.data(), incomingRight.data(),
                                                           static_cast<int> (incomingLeft.size()));
        if (count > 0 && std::isfinite (sampleRate) && sampleRate > 0.0)
        {
            quietTime = 0.0f;
            for (int i = 0; i < count; ++i)
            {
                historyLeft[writeIndex] = incomingLeft[static_cast<size_t> (i)];
                historyRight[writeIndex] = incomingRight[static_cast<size_t> (i)];
                writeIndex = (writeIndex + 1) % fftSize;
            }
            measure (static_cast<float> (sampleRate));
        }
        else
        {
            quietTime += seconds;
            if (quietTime > 0.09f)
                target.fill (0.0f);
        }

        bool update = false;
        for (size_t i = 0; i < levels.size(); ++i)
        {
            const auto timeConstant = target[i] > levels[i] ? 0.058f : 0.215f;
            const auto next = levels[i] + (target[i] - levels[i]) * (1.0f - std::exp (-seconds / timeConstant));
            update |= std::abs (next - levels[i]) > 0.00015f;
            levels[i] = next < 0.0001f ? 0.0f : next;
        }

        if (levels[3] > 0.002f)
        {
            phase = std::fmod (phase + seconds * (0.8f + 1.15f * levels[3]), twoPi);
            update = true;
        }
        return update;
    }

    float getKnobLight (bool threshold) const
    {
        return threshold ? 0.29f + 0.60f * levels[0] : 0.24f + 0.39f * levels[1];
    }

    void paint (juce::Graphics& g) const
    {
        juce::Graphics::ScopedSaveState state (g);
        juce::Path clipping;
        clipping.addRoundedRectangle (glass, 48.5f);
        g.reduceClipRegion (clipping);

        {
            juce::Graphics::ScopedSaveState hazeState (g);
            const auto radius = 219.0f + 42.0f * levels[0];
            auto haze = juce::ColourGradient (starlight.withAlpha (0.044f + 0.063f * levels[3]),
                                              0.0f, 0.0f, starlight.withAlpha (0.0f), radius, 0.0f, true);
            haze.addColour (0.32, starlight.withAlpha (0.03f + 0.025f * levels[1]));
            haze.addColour (0.73, starlight.withAlpha (0.012f));
            g.addTransform (juce::AffineTransform::scale (1.0f, 0.34f)
                                              .rotated (toRadians (-12.0f)).translated (576.0f, 254.0f));
            g.setGradientFill (haze);
            g.fillEllipse (-radius, -radius, radius * 2.0f, radius * 2.0f);
        }

        for (const auto& star : farStars)
        {
            const juce::Point<float> point { 44.0f + star.radius * 1072.0f + 5.0f * std::sin (phase + star.phase),
                                            108.0f + star.angle * 292.0f + 3.5f * std::cos (phase + star.flicker) };
            const auto flash = 0.5f + 0.5f * std::cos (phase * 2.0f + star.flicker);
            const auto glint = star.light > 0.93f ? 0.12f + 0.20f * levels[2] * flash : 0.0f;
            drawStar (g, point, 0.31f + star.size * 0.79f,
                      0.052f + 0.22f * star.light + 0.16f * levels[2] * flash + glint, star.light > 0.91f);
        }

        for (const auto& star : spiral)
        {
            const auto sample = position (star);
            const auto flicker = 0.5f + 0.5f * std::sin (phase * 3.0f + star.flicker);
            const auto energy = levels[static_cast<size_t> (star.band)];
            const auto opacity = (0.13f + 0.46f * star.light + 0.29f * energy * flicker)
                               * (1.0f - 0.40f * sample.radius);
            const auto radius = 0.30f + 0.88f * star.size * star.size + 0.43f * energy * star.scatter;
            drawStar (g, sample.point, radius, opacity, star.light > 0.80f);
        }

        for (const auto& star : highlights)
        {
            const auto sample = position (star);
            const auto scintillation = 0.5f + 0.5f * std::cos (phase * 4.0f + star.flicker);
            const auto bright = scintillation * scintillation * scintillation * scintillation;
            const auto opacity = 0.24f + 0.08f * star.light + 0.56f * levels[2] * bright;
            drawStar (g, sample.point, 0.72f + 1.17f * star.size, opacity, true);

            if (bright > 0.43f && levels[2] > 0.25f)
            {
                const auto tail = 3.0f + 10.0f * levels[2] * bright;
                const auto end = sample.point - juce::Point<float> (std::cos (sample.angle) * tail,
                                                                  std::sin (sample.angle) * tail * 0.61f);
                g.setGradientFill (juce::ColourGradient (starlight.withAlpha (opacity * shade (sample.point)),
                                                         sample.point, starlight.withAlpha (0.0f), end, false));
                g.drawLine (juce::Line<float> (sample.point, end), 0.78f);
            }
        }
    }

private:
    static constexpr size_t fftSize = 4096;
    struct StarPosition { juce::Point<float> point; float radius; float angle; };

    static float shade (juce::Point<float> point)
    {
        const auto left = point.getDistanceFrom ({ 250.0f, 251.0f });
        const auto right = point.getDistanceFrom ({ 910.0f, 251.0f });
        return juce::jlimit (0.12f, 1.0f, (juce::jmin (left, right) - 65.0f) / 49.0f);
    }

    static void drawStar (juce::Graphics& g, juce::Point<float> point, float radius, float opacity, bool soft)
    {
        opacity = juce::jlimit (0.0f, 1.0f, opacity * shade (point));
        if (soft && opacity > 0.15f)
            drawDisc (g, point, radius * 2.8f, starlight.withAlpha (opacity * 0.105f));

        drawDisc (g, point, radius, starlight.withAlpha (opacity));
    }

    StarPosition position (const Particle& star) const
    {
        const auto radius = (0.044f + 0.97f * std::pow (star.radius, 1.57f)) * (0.95f + 0.15f * levels[0]);
        const auto thickness = (0.25f + 0.76f * radius) * (0.78f + levels[1] * 0.35f);
        const auto angle = radius * 5.1f + twoPi * static_cast<float> (star.arm) / 3.0f
                         + (star.angle - 0.5f) * thickness + 0.13f * std::sin (phase + star.phase)
                         + 0.11f * levels[static_cast<size_t> (star.band)] * std::sin (star.flicker + phase);
        const auto across = std::cos (angle) * radius * 512.0f;
        const auto up = std::sin (angle) * radius * 143.0f + (star.scatter - 0.5f) * (6.0f + radius * 41.0f);
        return { { 575.0f + across + 0.20f * up, 257.0f + up - across * 0.166f }, radius, angle };
    }

    void measure (float sampleRate)
    {
        float squaredLevel = 0.0f;
        std::fill (spectrumLeft.begin() + fftSize, spectrumLeft.end(), 0.0f);
        std::fill (spectrumRight.begin() + fftSize, spectrumRight.end(), 0.0f);
        for (size_t i = 0; i < fftSize; ++i)
        {
            const auto index = (writeIndex + i) % fftSize;
            const auto left = std::isfinite (historyLeft[index]) ? historyLeft[index] : 0.0f;
            const auto right = std::isfinite (historyRight[index]) ? historyRight[index] : 0.0f;
            const auto boundedLeft = juce::jlimit (-4.0f, 4.0f, left);
            const auto boundedRight = juce::jlimit (-4.0f, 4.0f, right);
            spectrumLeft[i] = boundedLeft * window[i];
            spectrumRight[i] = boundedRight * window[i];
            squaredLevel += (boundedLeft * boundedLeft + boundedRight * boundedRight) * 0.5f;
        }
        fft.performFrequencyOnlyForwardTransform (spectrumLeft.data(), true);
        fft.performFrequencyOnlyForwardTransform (spectrumRight.data(), true);

        const auto band = [this, sampleRate] (float low, float high, float floor, float ceiling)
        {
            const auto binsPerHz = static_cast<float> (fftSize) / sampleRate;
            const auto start = juce::jlimit (1, static_cast<int> (fftSize / 2), static_cast<int> (std::ceil (low * binsPerHz)));
            const auto end = juce::jlimit (0, static_cast<int> (fftSize / 2), static_cast<int> (std::floor (high * binsPerHz)));
            float power = 0.0f;
            for (int bin = start; bin <= end; ++bin)
            {
                const auto index = static_cast<size_t> (bin);
                const auto left = spectrumLeft[index];
                const auto right = spectrumRight[index];
                power += (left * left + right * right) * 0.5f;
            }

            constexpr auto normalisation = 16.0f / static_cast<float> (fftSize * fftSize);
            const auto db = 10.0f * std::log10 (juce::jmax (1.0e-12f, power * normalisation));
            return juce::jlimit (0.0f, 1.0f, (db - floor) / (ceiling - floor));
        };

        target[0] = band (32.0f, 170.0f, -64.0f, -12.0f);
        target[1] = band (170.0f, 2350.0f, -70.0f, -19.0f);
        target[2] = band (2350.0f, 16000.0f, -77.0f, -24.0f);
        const auto rms = std::sqrt (squaredLevel / static_cast<float> (fftSize));
        target[3] = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (rms) + 66.0f) / 57.0f);
    }

    GangsClipperAudioProcessor& processor;
    const std::array<Particle, 350> farStars = makeParticles<350> (0);
    const std::array<Particle, 560> spiral = makeParticles<560> (1);
    const std::array<Particle, 46> highlights = makeParticles<46> (2);
    juce::dsp::FFT fft { 12 };
    std::array<float, fftSize> window {}, historyLeft {}, historyRight {}, incomingLeft {}, incomingRight {};
    std::array<float, fftSize * 2> spectrumLeft {}, spectrumRight {};
    std::array<float, 4> target {}, levels {};
    double lastSampleRate = 0.0;
    size_t writeIndex = 0;
    float phase = 0.0f;
    float quietTime = 0.0f;
};

class PanelLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    explicit PanelLookAndFeel (const Galaxy& display)
        : galaxy (display),
          chrome (artwork (GangsClipperArtwork::ChromeKnob_png, GangsClipperArtwork::ChromeKnob_pngSize)),
          oversamplingLabel (artwork (GangsClipperArtwork::OversamplingLabel_png,
                                      GangsClipperArtwork::OversamplingLabel_pngSize))
    {
        setColour (juce::Slider::textBoxTextColourId, highlight);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, juce::Colour (0xff41474a));
    }

    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        auto* label = LookAndFeel_V4::createSliderTextBox (slider);
        auto font = juce::Font (juce::FontOptions { 17.0f, juce::Font::bold });
        label->setFont (font.withHorizontalScale (0.82f));
        label->setBorderSize (juce::BorderSize<int> (0));
        label->setJustificationType (juce::Justification::centredRight);
        return label;
    }

    juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override
    {
        return { { 0, 0, 188, 190 }, { 108, 281, 48, 24 } };
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float position, float start, float end, juce::Slider& slider) override
    {
        const auto cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
        const auto cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
        const juce::Point<float> centre { cx, cy };
        const auto angle = start + position * (end - start);
        const auto glow = galaxy.getKnobLight (slider.getName() == "Threshold");
        const auto hover = slider.isMouseOverOrDragging() || slider.hasKeyboardFocus (true);

        drawDisc (g, centre + juce::Point<float> { 0.0f, 5.0f }, 82.0f, juce::Colours::black.withAlpha (0.73f));
        const auto gradient = juce::ColourGradient (juce::Colour (0xff656768), cx - 84.0f, cy - 82.0f,
                                                     juce::Colour (0xff393e42), cx + 53.0f, cy + 79.0f, false);
        auto housing = gradient;
        housing.addColour (0.46, juce::Colour (0xff191919));
        housing.addColour (0.77, juce::Colour (0xff111213));
        g.setGradientFill (housing);
        g.fillEllipse (cx - 79.0f, cy - 79.0f, 158.0f, 158.0f);
        drawDisc (g, centre, 77.0f, juce::Colour (0xff101010));
        drawDisc (g, centre, 72.6f, juce::Colour (0xff070707));

        auto bevel = juce::ColourGradient (juce::Colour (0xfffdfdfd), cx - 62.0f, cy - 62.0f,
                                            juce::Colour (0xff656a70), cx + 64.0f, cy + 63.0f, false);
        bevel.addColour (0.20, juce::Colour (0xffd0d2d5));
        bevel.addColour (0.42, juce::Colour (0xff363b40));
        bevel.addColour (0.53, juce::Colour (0xff232629));
        bevel.addColour (0.66, juce::Colour (0xff6e757c));
        bevel.addColour (0.83, juce::Colour (0xffd9dbde));
        juce::Path polishedRim;
        polishedRim.addCentredArc (cx, cy, 67.8f, 67.8f, 0.0f, 0.0f, twoPi, true);
        g.setGradientFill (bevel);
        g.strokePath (polishedRim, juce::PathStrokeType (4.35f));
        drawArc (g, centre, 65.1f, 0.0f, twoPi, 0.95f, juce::Colour (0xff141517));
        drawArc (g, centre, 64.2f, 0.0f, twoPi, 0.85f, highlight.withAlpha (0.31f));
        drawArtwork (g, chrome, { cx - 63.4f, cy - 63.4f, 126.8f, 126.8f });
        drawArc (g, centre, 69.6f, toRadians (294.0f), toRadians (346.0f),
                 0.88f, highlight.withAlpha (0.54f + 0.32f * glow));
        drawArc (g, centre, 69.3f, toRadians (113.0f), toRadians (148.0f),
                 0.75f, highlight.withAlpha (0.28f + 0.25f * glow));

        drawArc (g, centre, 74.4f, start, end, 1.9f, juce::Colour (0xff28292b));
        if (position > 0.001f)
        {
            drawArc (g, centre, 74.4f, start, angle, 5.2f, highlight.withAlpha (0.062f + 0.12f * glow));
            drawArc (g, centre, 74.4f, start, angle, 1.78f,
                     highlight.withAlpha (juce::jmin (1.0f, 0.52f + 0.39f * glow + (hover ? 0.12f : 0.0f))));
        }

        for (int tick = 0; tick <= 16; ++tick)
        {
            const auto heading = start + (end - start) * static_cast<float> (tick) / 16.0f;
            const juce::Point<float> direction { std::sin (heading), -std::cos (heading) };
            const auto major = tick % 8 == 0;
            g.setColour (major ? juce::Colour (0xffa4a6a9) : juce::Colour (0xff62656a));
            g.drawLine ({ centre + direction * (major ? 86.7f : 89.8f), centre + direction * 93.0f },
                        major ? 1.2f : 0.75f);
        }

        const juce::Point<float> direction { std::sin (angle), -std::cos (angle) };
        g.setColour (juce::Colour (0xff131415));
        g.drawLine ({ centre + direction * 46.5f, centre + direction * 58.5f }, 4.4f);
        g.setColour (highlight);
        g.drawLine ({ centre + direction * 48.8f, centre + direction * 56.8f }, 1.65f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool highlighted, bool pressed) override
    {
        const auto area = button.getLocalBounds().toFloat().reduced (0.5f);
        const auto on = button.getToggleState();
        g.setColour (juce::Colour (pressed ? 0xff242424 : 0xff171717));
        g.fillRoundedRectangle (area, 6.0f);
        g.setColour (juce::Colour ((highlighted || button.hasKeyboardFocus (true)) ? 0xff73777b : 0xff424242));
        g.drawRoundedRectangle (area, 6.0f, 1.0f);

        drawArtwork (g, oversamplingLabel, { 14.0f, 10.0f, 17.25f, 11.5f });
        g.setColour (juce::Colour (0xff323232));
        g.drawVerticalLine (42, 8.0f, 23.0f);
        g.setColour (juce::Colour (0xff242424));
        g.fillRoundedRectangle (52.0f, 8.5f, 29.0f, 14.0f, 7.0f);
        g.setColour (juce::Colour (0xff515458));
        g.drawRoundedRectangle (52.0f, 8.5f, 29.0f, 14.0f, 7.0f, 1.0f);
        const juce::Point<float> lamp { on ? 73.0f : 60.0f, 15.5f };
        if (on)
            drawDisc (g, lamp, 5.0f, highlight.withAlpha (0.19f));
        drawDisc (g, lamp, 3.6f, on ? highlight : juce::Colour (0xff858585));
    }

private:
    const Galaxy& galaxy;
    const juce::Image chrome;
    const juce::Image oversamplingLabel;
};
} // namespace

class GangsClipperAudioProcessorEditor::Panel final : public juce::Component, private juce::Timer
{
public:
    explicit Panel (GangsClipperAudioProcessor& processor)
        : owner (processor), galaxy (processor), style (galaxy)
    {
        setOpaque (true);
        setTitle ("GANGS CLIPPER");
        initialiseKnob (threshold, "Threshold");
        initialiseKnob (postGain, "Post Gain");
        oversampling.setLookAndFeel (&style);
        addAndMakeVisible (oversampling);

        thresholdAttachment = std::make_unique<SliderAttachment> (owner.parameters,
            GangsClipperAudioProcessor::thresholdId, threshold);
        postGainAttachment = std::make_unique<SliderAttachment> (owner.parameters,
            GangsClipperAudioProcessor::postGainId, postGain);
        oversamplingAttachment = std::make_unique<ButtonAttachment> (owner.parameters,
            GangsClipperAudioProcessor::oversamplingId, oversampling);
        startTimerHz (30);
    }

    ~Panel() override
    {
        stopTimer();
        owner.setVisualiserActive (false);
        threshold.setLookAndFeel (nullptr);
        postGain.setLookAndFeel (nullptr);
        oversampling.setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff1b1b1b));
        drawArtwork (g, shell, getLocalBounds().toFloat());
        drawArtwork (g, logo, { 30.0f, 15.5f, 47.0f, 47.0f });
        drawArtwork (g, title, { 403.0f, 24.0f, 354.0f, 28.5f });
        galaxy.paint (g);
        paintReadout (g, 250.0f, thresholdLabel, 67.25f);
        paintReadout (g, 910.0f, postGainLabel, 60.75f);
    }

    void resized() override
    {
        threshold.setBounds (156, 156, 188, 307);
        postGain.setBounds (816, 156, 188, 307);
        oversampling.setBounds (1032, 23, 96, 31);
    }

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void initialiseKnob (juce::Slider& knob, const juce::String& name)
    {
        knob.setLookAndFeel (&style);
        knob.setName (name);
        knob.setTitle (name);
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setRotaryParameters (toRadians (227.0f), toRadians (493.0f), true);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 48, 24);
        addAndMakeVisible (knob);
    }

    void paintReadout (juce::Graphics& g, float x, const juce::Image& label, float labelWidth) const
    {
        drawArtwork (g, label, { x - 49.0f - labelWidth * 0.5f, 443.75f, labelWidth, 9.75f });
        const juce::Rectangle<float> box { x + 7.0f, 437.0f, 87.0f, 24.0f };
        g.setColour (juce::Colour (0xff151515));
        g.fillRoundedRectangle (box, 5.0f);
        g.setColour (juce::Colour (0xff424242));
        g.drawRoundedRectangle (box, 5.0f, 1.0f);
        drawArtwork (g, unitsLabel, { x + 63.0f, 445.0f, 12.75f, 8.5f });
    }

    void timerCallback() override
    {
        const auto showing = isShowing();
        if (showing != collecting)
        {
            collecting = showing;
            owner.setVisualiserActive (collecting);
        }

        const auto now = juce::Time::getMillisecondCounterHiRes();
        const auto elapsed = juce::jlimit (0.001f, 0.10f, static_cast<float> ((now - previousTime) * 0.001));
        previousTime = now;

        if (showing && galaxy.advance (elapsed))
            repaint (30, 100, 1100, 308);
    }

    GangsClipperAudioProcessor& owner;
    Galaxy galaxy;
    PanelLookAndFeel style;
    const juce::Image shell = artwork (GangsClipperArtwork::PanelShell_png, GangsClipperArtwork::PanelShell_pngSize);
    const juce::Image logo = artwork (GangsClipperArtwork::BrandLogo_png, GangsClipperArtwork::BrandLogo_pngSize);
    const juce::Image title = artwork (GangsClipperArtwork::TitleModerniz_png, GangsClipperArtwork::TitleModerniz_pngSize);
    const juce::Image thresholdLabel = artwork (GangsClipperArtwork::ThresholdLabel_png, GangsClipperArtwork::ThresholdLabel_pngSize);
    const juce::Image postGainLabel = artwork (GangsClipperArtwork::PostGainLabel_png, GangsClipperArtwork::PostGainLabel_pngSize);
    const juce::Image unitsLabel = artwork (GangsClipperArtwork::UnitsLabel_png, GangsClipperArtwork::UnitsLabel_pngSize);
    juce::Slider threshold, postGain;
    juce::ToggleButton oversampling { "Oversampling 4x" };
    std::unique_ptr<SliderAttachment> thresholdAttachment, postGainAttachment;
    std::unique_ptr<ButtonAttachment> oversamplingAttachment;
    bool collecting = false;
    double previousTime = juce::Time::getMillisecondCounterHiRes();
};

GangsClipperAudioProcessorEditor::GangsClipperAudioProcessorEditor (GangsClipperAudioProcessor& processor)
    : AudioProcessorEditor (processor), panel (std::make_unique<Panel> (processor))
{
    setOpaque (true);
    setTitle ("GANGS CLIPPER");
    addAndMakeVisible (*panel);
    panel->setBounds (0, 0, panelWidth, panelHeight);
    setResizable (true, true);
    setResizeLimits (690, 288, 1500, 626);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio (static_cast<double> (panelWidth) / panelHeight);
    setSize (1044, 436);
}

GangsClipperAudioProcessorEditor::~GangsClipperAudioProcessorEditor() = default;

void GangsClipperAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff111111));
}

void GangsClipperAudioProcessorEditor::resized()
{
    const auto width = static_cast<float> (getWidth());
    const auto height = static_cast<float> (getHeight());
    const auto scale = juce::jmin (width / panelWidth, height / panelHeight);
    panel->setTransform (juce::AffineTransform::scale (scale).translated ((width - panelWidth * scale) * 0.5f,
                                                                         (height - panelHeight * scale) * 0.5f));
}
