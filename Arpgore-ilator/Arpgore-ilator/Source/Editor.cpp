#include "Editor.h"
#include "BinaryData.h"

namespace col
{
    const juce::Colour night (0xff12051f), plum (0xff3b0f5c), pink (0xffff2e88),
                       gold (0xffffc93c), mint (0xff3dffa2), white (0xfffff4fb);
}

Look::Look()
{
    glitch = juce::Typeface::createSystemTypefaceFor (BinaryData::RubikGlitch_ttf, BinaryData::RubikGlitch_ttfSize);
    wide = juce::Typeface::createSystemTypefaceFor (BinaryData::Audiowide_ttf, BinaryData::Audiowide_ttfSize);
    setColour (juce::Slider::textBoxTextColourId, col::white);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                             float start, float end, juce::Slider&)
{
    auto box = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto c = box.getCentre();
    const float r = juce::jmin (box.getWidth(), box.getHeight()) * 0.5f - 7.0f;
    const float angle = start + pos * (end - start);
    const juce::PathStrokeType stroke (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r, r, 0, start, end, true);
    value.addCentredArc (c.x, c.y, r, r, 0, start, angle, true);
    g.setColour (col::white.withAlpha (0.12f));
    g.strokePath (track, stroke);
    g.setGradientFill ({ col::mint, c.x - r, c.y + r, col::pink, c.x + r, c.y - r, false });
    g.strokePath (value, stroke);

    const float in = r - 10.0f;
    g.setGradientFill ({ col::plum.brighter (0.3f), c.x, c.y - in, col::night, c.x, c.y + in, false });
    g.fillEllipse (c.x - in, c.y - in, in * 2, in * 2);
    g.setColour (col::gold);
    g.drawLine ({ c.getPointOnCircumference (in * 0.35f, angle), c.getPointOnCircumference (in * 0.9f, angle) }, 3.5f);
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (down ? 3.0f : 1.0f);
    const bool on = b.getToggleState();
    if (on) g.setGradientFill ({ col::pink, r.getX(), r.getY(), col::gold, r.getRight(), r.getBottom(), false });
    else    g.setColour (col::white.withAlpha (over ? 0.18f : 0.08f));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (on ? col::white : col::mint.withAlpha (over ? 1.0f : 0.5f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.3f);
}

void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (font (12.5f));
    g.setColour (b.getToggleState() ? col::night : col::white);
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
}

void Effects::burst (juce::Rectangle<float> box)
{
    auto& r = juce::Random::getSystemRandom();
    rings.push_back ({ box });
    for (int i = 0; i < 12; ++i)
        bills.push_back ({ box.getCentre(),
                           { r.nextFloat() * 10.0f - 5.0f, -2.0f - r.nextFloat() * 6.0f },
                           r.nextFloat() * 6.28f, r.nextFloat() * 0.4f - 0.2f });
}

void Effects::step()
{
    const bool busy = ! (shots.empty() && rings.empty() && bills.empty());
    for (auto& s : shots) s.age += 0.06f;
    for (auto& s : rings) s.age += 0.04f;
    for (auto& b : bills) { b.age += 0.022f; b.at += b.vel; b.vel.y += 0.3f; b.angle += b.spin; }
    auto dead = [] (const auto& x) { return x.age >= 1.0f; };
    shots.erase (std::remove_if (shots.begin(), shots.end(), dead), shots.end());
    rings.erase (std::remove_if (rings.begin(), rings.end(), dead), rings.end());
    bills.erase (std::remove_if (bills.begin(), bills.end(), dead), bills.end());
    if (busy) repaint();
}

void Effects::paint (juce::Graphics& g)
{
    for (auto& s : shots)
    {
        const float a = 1.0f - s.age;
        juce::Path flash;
        flash.addStar (s.at, 11, 7.0f + 8.0f * s.age, 16.0f + 30.0f * s.age, s.at.x);
        g.setColour (col::gold.withAlpha (a));
        g.fillPath (flash);
        g.setColour (col::white.withAlpha (a));
        g.fillEllipse (juce::Rectangle<float> (14 * a, 14 * a).withCentre (s.at));
        const float ring = 20.0f + 120.0f * s.age;
        g.drawEllipse (juce::Rectangle<float> (ring, ring).withCentre (s.at), 3.0f * a);
    }
    for (auto& r : rings)
    {
        const auto box = r.box.expanded (28.0f * r.age);
        g.setColour (col::mint.withAlpha (1.0f - r.age));
        g.drawRoundedRectangle (box, box.getHeight() * 0.5f, 4.0f * (1.0f - r.age));
    }
    for (auto& b : bills)
    {
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::rotation (b.angle).translated (b.at.x, b.at.y));
        g.setColour (col::mint.withAlpha (1.0f - b.age));
        g.fillRect (-10.0f, -5.0f, 20.0f, 10.0f);
        g.setColour (col::night.withAlpha (1.0f - b.age));
        g.drawEllipse (-3.0f, -3.0f, 6.0f, 6.0f, 1.2f);
    }
}

void Editor::Clicks::mouseDown (const juce::MouseEvent& ev)
{
    const auto at = ev.getEventRelativeTo (&e).position;
    ++e.proc.shotRequest;
    e.effects.shots.push_back ({ at });
    e.kick = 1.0f;
    if (auto* button = dynamic_cast<juce::Button*> (ev.eventComponent))
        e.effects.burst (button->getBounds().toFloat());
}

Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    face = juce::ImageCache::getFromMemory (BinaryData::face_jpg, BinaryData::face_jpgSize);

    const char* ids[] = { "drive", "tone", "mix", "output" };
    const char* suffix[] = { " %", " %", " %", " dB" };
    for (int i = 0; i < 4; ++i)
    {
        auto& k = knobs[i];
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
        addAndMakeVisible (k);
        knobLinks[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, ids[i], k);
        k.textFromValueFunction = [s = juce::String (suffix[i])] (double v) { return juce::String (juce::roundToInt (v)) + s; };
        k.updateText();
    }

    const char* handles[] = { "ch2ce", "llosemynumber" };
    for (int i = 0; i < 2; ++i)
    {
        links[i].setButtonText (juce::String ("@") + handles[i]);
        links[i].onClick = [url = juce::String ("https://www.instagram.com/") + handles[i] + "/"]
                           { juce::URL (url).launchInDefaultBrowser(); };
        addAndMakeVisible (links[i]);
    }

    const char* names[] = { "Gore", "Tube", "Fold", "Crush" };
    auto* mode = p.apvts.getParameter ("mode");
    for (int i = 0; i < 4; ++i)
    {
        modes[i].setButtonText (names[i]);
        modes[i].onClick = [this, i] { modeLink->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (modes[i]);
    }
    modeLink = std::make_unique<juce::ParameterAttachment> (*mode, [this] (float v)
    {
        for (int i = 0; i < 4; ++i)
            modes[i].setToggleState (i == juce::roundToInt (v), juce::dontSendNotification);
    });
    modeLink->sendInitialUpdate();

    sfx.setButtonText ("Sound FX");
    sfx.setClickingTogglesState (true);
    addAndMakeVisible (sfx);
    sfxLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "sfx", sfx);

    sendLookAndFeelChange();   // restyle the knob value boxes
    addAndMakeVisible (effects);
    addMouseListener (&clicks, true);
    setSize (760, 500);
    ++proc.openRequest;
    lastTime = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (60);
}

Editor::~Editor()
{
    removeMouseListener (&clicks);
    setLookAndFeel (nullptr);
}

void Editor::resized()
{
    links[0].setBounds (16, 14, 100, 30);
    links[1].setBounds (124, 14, 150, 30);
    sfx.setBounds (640, 14, 104, 30);
    knobs[0].setBounds (30, 155, 160, 160);   // Drive
    knobs[1].setBounds (55, 340, 110, 112);   // Tone
    knobs[2].setBounds (595, 175, 110, 112);  // Mix
    knobs[3].setBounds (595, 340, 110, 112);  // Output
    for (int i = 0; i < 4; ++i)
        modes[i].setBounds (206 + i * 89, 444, 81, 32);
    effects.setBounds (getLocalBounds());
}

void Editor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double dt = juce::jmin (0.1, (now - lastTime) * 0.001);
    lastTime = now;

    // Follow the song position while playing, otherwise free-run at the project tempo
    beat += dt * proc.bpm.load() / 60.0;
    if (proc.playing) beat = proc.ppq.load() + dt * proc.bpm.load() / 60.0;

    kick *= 0.85f;
    glow += 0.25f * (juce::jmin (1.0f, proc.level.load()) - glow);
    proc.level = proc.level.load() * 0.9f;
    effects.step();
    repaint (190, 70, 380, 365);
}

void Editor::paint (juce::Graphics& g)
{
    g.setGradientFill ({ col::plum, 0, 0, col::night, 760, 500, false });
    g.fillAll();

    const juce::Point<float> mid (380.0f, 278.0f);

    // Sunburst turning once every 16 beats
    g.setColour (col::pink.withAlpha (0.07f));
    for (int i = 0; i < 18; ++i)
    {
        const float a = (float) (i * juce::MathConstants<double>::twoPi / 18.0
                               + std::fmod (beat, 16.0) * juce::MathConstants<double>::twoPi / 16.0);
        juce::Path ray;
        ray.addPieSegment (juce::Rectangle<float> (370, 370).withCentre (mid), a, a + 0.16f, 0.0f);
        g.fillPath (ray);
    }
    const float halo = 310.0f + 60.0f * glow;
    g.setGradientFill ({ col::pink.withAlpha (0.35f + 0.4f * glow), mid.x, mid.y,
                         col::pink.withAlpha (0.0f), mid.x + halo * 0.5f, mid.y, true });
    g.fillEllipse (juce::Rectangle<float> (halo, halo).withCentre (mid));

    // Title
    g.setFont (juce::Font (juce::FontOptions (look.glitch).withHeight (50.0f)));
    g.setColour (col::mint.withAlpha (0.7f));
    g.drawText ("ARPGORE-ILATOR", 3, 55, 760, 56, juce::Justification::centred);
    juce::ColourGradient title (col::gold, 170, 0, col::gold, 590, 0, false);
    title.addColour (0.5, col::pink);
    g.setGradientFill (title);
    g.drawText ("ARPGORE-ILATOR", 0, 52, 760, 56, juce::Justification::centred);

    g.setFont (look.font (11.0f));
    g.setColour (col::mint);
    g.drawText ("TearedTech", 290, 20, 180, 18, juce::Justification::centred);

    // Face: one swing per beat, left then right
    const float swing = (float) std::sin (std::fmod (beat, 2.0) * juce::MathConstants<double>::pi);
    const auto size = 240.0f + 14.0f * kick;
    const auto box = juce::Rectangle<float> (size, size).withCentre ({ mid.x + swing * 34.0f, mid.y });
    {
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::rotation (swing * 0.12f, box.getCentreX(), box.getBottom()));
        {
            juce::Graphics::ScopedSaveState clip (g);
            juce::Path circle;
            circle.addEllipse (box);
            g.reduceClipRegion (circle);
            g.drawImage (face, box);
        }
        g.setGradientFill ({ col::mint, box.getX(), box.getY(), col::pink, box.getRight(), box.getBottom(), false });
        g.drawEllipse (box, 6.0f);
    }

    g.setFont (look.font (15.0f));
    g.setColour (col::white);
    const juce::Rectangle<int> labels[] = { { 30, 134, 160, 20 }, { 55, 320, 110, 20 },
                                            { 595, 155, 110, 20 }, { 595, 320, 110, 20 } };
    const char* text[] = { "Drive", "Tone", "Mix", "Output" };
    for (int i = 0; i < 4; ++i)
        g.drawText (text[i], labels[i], juce::Justification::centred);

    g.setFont (look.font (11.0f));
    g.setColour (col::mint);
    g.drawText (juce::String (juce::roundToInt (proc.bpm.load())) + " BPM", 640, 476, 104, 16,
                juce::Justification::centredRight);
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
