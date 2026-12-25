#include "../Source/Processor.h"
#include <cstdio>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    int failures = 0;
    auto check = [&] (bool ok, const juce::String& what)
    {
        std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
        if (! ok) ++failures;
    };
    auto set = [] (Processor& p, const char* id, float v)
    {
        auto* q = p.apvts.getParameter (id);
        q->setValueNotifyingHost (q->convertTo0to1 (v));
    };

    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (int mode = 0; mode < 4; ++mode)
            for (float drive : { 0.0f, 100.0f })
            {
                Processor p;
                set (p, "mode", (float) mode);
                set (p, "drive", drive);
                p.prepareToPlay (sr, 256);
                juce::AudioBuffer<float> b (2, 700);   // bigger than the prepared block on purpose
                juce::MidiBuffer m;
                float peak = 0, last = 0;
                bool finite = true;
                int n = 0;
                for (int k = 0; k < 40; ++k)
                {
                    for (int i = 0; i < b.getNumSamples(); ++i, ++n)
                        for (int c = 0; c < 2; ++c)
                            b.setSample (c, i, 0.5f * (float) std::sin (2.0 * 3.141592653589793 * 220.0 * n / sr));
                    p.processBlock (b, m);
                    for (int i = 0; i < b.getNumSamples(); ++i)
                        finite = finite && std::isfinite (b.getSample (0, i));
                    if (k > 10) { last = b.getMagnitude (0, b.getNumSamples()); peak = juce::jmax (peak, last); }
                }
                check (finite && peak > 0.05f && peak < 1.5f,
                       "sr " + juce::String (sr) + " mode " + juce::String (mode) + " drive " + juce::String (drive)
                       + " peak " + juce::String (peak, 3));
            }

    auto sfxPeak = [&] (bool offline, bool enabled, bool openInsteadOfShot)
    {
        Processor p;
        set (p, "sfx", enabled ? 1.0f : 0.0f);
        p.setNonRealtime (offline);
        p.prepareToPlay (48000, 512);
        (openInsteadOfShot ? p.openRequest : p.shotRequest) = 1;
        juce::AudioBuffer<float> b (2, 512);
        juce::MidiBuffer m;
        float peak = 0;
        for (int k = 0; k < 100; ++k) { b.clear(); p.processBlock (b, m); peak = juce::jmax (peak, b.getMagnitude (0, 512)); }
        return peak;
    };
    check (sfxPeak (false, true, false) > 0.1f, "gunshot is audible");
    check (sfxPeak (false, true, true) > 0.1f, "opening sound is audible");
    check (sfxPeak (false, false, false) < 1.0e-4f, "Sound FX off is silent");
    check (sfxPeak (true, true, false) < 1.0e-4f, "offline render has no effects");

    if (argc > 1)   // UI snapshot from the real editor code
    {
        Processor p;
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        auto image = e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f);
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        out.deleteFile();
        juce::FileOutputStream stream (out);
        check (juce::PNGImageFormat().writeImageToStream (image, stream), "UI snapshot written");
    }
    std::printf ("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
