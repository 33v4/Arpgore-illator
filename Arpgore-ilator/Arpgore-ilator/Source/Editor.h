#pragma once
#include "Processor.h"

struct Look : juce::LookAndFeel_V4
{
    Look();
    juce::Typeface::Ptr glitch, wide;
    juce::Font font (float h) const { return juce::Font (juce::FontOptions (wide).withHeight (h)); }
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override { return wide; }
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

// Click-through layer for muzzle flashes, ripples and flying cash
struct Effects : juce::Component
{
    struct Shot { juce::Point<float> at; float age = 0; };
    struct Ring { juce::Rectangle<float> box; float age = 0; };
    struct Bill { juce::Point<float> at, vel; float angle, spin, age = 0; };
    std::vector<Shot> shots;
    std::vector<Ring> rings;
    std::vector<Bill> bills;
    Effects() { setInterceptsMouseClicks (false, false); }
    void burst (juce::Rectangle<float>);
    void step();
    void paint (juce::Graphics&) override;
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Clicks : juce::MouseListener
    {
        Editor& e;
        explicit Clicks (Editor& ed) : e (ed) {}
        void mouseDown (const juce::MouseEvent&) override;
    } clicks { *this };

    Processor& proc;
    Look look;
    juce::Image face;
    juce::Slider knobs[4];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knobLinks[4];
    juce::TextButton links[2], modes[4], sfx;
    std::unique_ptr<juce::ParameterAttachment> modeLink;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sfxLink;
    Effects effects;
    double beat = 0.0, lastTime = 0.0;
    float kick = 0.0f, glow = 0.0f;
};
