#include "Processor.h"
#include "BinaryData.h"

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    using F = juce::AudioParameterFloat;
    return {
        std::make_unique<F> (juce::ParameterID { "drive", 1 }, "Drive", juce::NormalisableRange<float> (0.0f, 100.0f), 40.0f),
        std::make_unique<F> (juce::ParameterID { "tone", 1 }, "Tone", juce::NormalisableRange<float> (0.0f, 100.0f), 75.0f),
        std::make_unique<F> (juce::ParameterID { "mix", 1 }, "Mix", juce::NormalisableRange<float> (0.0f, 100.0f), 100.0f),
        std::make_unique<F> (juce::ParameterID { "output", 1 }, "Output", juce::NormalisableRange<float> (-24.0f, 12.0f), 0.0f),
        std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, "Mode",
                                                      juce::StringArray { "Gore", "Tube", "Fold", "Crush" }, 0),
        std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "sfx", 1 }, "Sound FX", true)
    };
}

Processor::Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "state", layout())
{
}

bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void Processor::prepareToPlay (double sr, int block)
{
    rate = sr;
    maxBlock = juce::jmax (1, block);
    const auto ch = (juce::uint32) juce::jmax (1, getTotalNumOutputChannels());

    os.numChannels = 2;
    os.initProcessing ((size_t) maxBlock);
    os.reset();
    mixer.prepare ({ sr, (juce::uint32) maxBlock, ch });
    mixer.setWetLatency (os.getLatencyInSamples());
    setLatencySamples (juce::roundToInt (os.getLatencyInSamples()));
    drive.reset (sr, 0.03);
    outGain.reset (sr, 0.03);
    for (int c = 0; c < 2; ++c) lp[c] = dcX[c] = dcY[c] = 0.0f;

    // Synthesised gunshot: sharp crack + low boom + noisy tail
    shot.setSize (1, (int) (sr * 0.45));
    juce::Random r (1234);
    float smooth = 0.0f;
    double phase = 0.0;
    for (int i = 0; i < shot.getNumSamples(); ++i)
    {
        const double t = i / sr;
        const float n = r.nextFloat() * 2.0f - 1.0f;
        smooth += 0.18f * (n - smooth);
        phase += juce::MathConstants<double>::twoPi * (45.0 + 110.0 * std::exp (-t * 30.0)) / sr;
        const double v = n * std::exp (-t * 90.0) + 1.6 * smooth * std::exp (-t * 11.0)
                       + 0.8 * std::sin (phase) * std::exp (-t * 16.0);
        const double fade = juce::jmin (1.0, (shot.getNumSamples() - i) / (sr * 0.02));
        shot.setSample (0, i, (float) (0.45 * fade * std::tanh (1.8 * v)));
    }

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader (wav.createReaderFor (
        new juce::MemoryInputStream (BinaryData::open_wav, BinaryData::open_wavSize, false), true));
    if (reader != nullptr)
    {
        openSound.setSize (2, (int) reader->lengthInSamples);
        reader->read (&openSound, 0, openSound.getNumSamples(), 0, true, true);
        openStep = reader->sampleRate / sr;
    }
    openPos = -1.0;
    for (auto& p : shotPos) p = -1;
}

void Processor::distort (juce::dsp::AudioBlock<float> block)
{
    const float amount = apvts.getRawParameterValue ("drive")->load() / 100.0f;
    const float tone = apvts.getRawParameterValue ("tone")->load() / 100.0f;
    const int mode = (int) apvts.getRawParameterValue ("mode")->load();

    drive.setTargetValue (juce::Decibels::decibelsToGain (amount * 36.0f));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load() - amount * 9.0f));
    mixer.setWetMixProportion (apvts.getRawParameterValue ("mix")->load() / 100.0f);
    mixer.pushDrySamples (block);

    const int n = (int) block.getNumSamples(), channels = (int) block.getNumChannels();
    for (int i = 0; i < n; ++i)
    {
        const float g = drive.getNextValue();
        for (int c = 0; c < channels; ++c)
            block.getChannelPointer ((size_t) c)[i] *= g;
    }

    auto up = os.processSamplesUp (block);
    for (size_t c = 0; c < up.getNumChannels(); ++c)
    {
        auto* d = up.getChannelPointer (c);
        for (size_t i = 0; i < up.getNumSamples(); ++i)
        {
            const float x = d[i];
            switch (mode)
            {
                case 0:  d[i] = juce::jlimit (-1.0f, 1.0f, 1.4f * (std::tanh (x + 0.3f) - std::tanh (0.3f))); break;
                case 1:  d[i] = std::tanh (x); break;
                case 2:  d[i] = std::sin (x); break;
                default: d[i] = std::round (std::tanh (x) * 6.0f) / 6.0f; break;
            }
        }
    }
    os.processSamplesDown (block);

    const float cutoff = juce::jmin (800.0f * std::pow (25.0f, tone), (float) rate * 0.45f);
    const float a = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * cutoff / (float) rate);
    const float r = 1.0f - (float) (juce::MathConstants<double>::twoPi * 15.0 / rate);
    for (int i = 0; i < n; ++i)
    {
        const float g = outGain.getNextValue();
        for (int c = 0; c < channels; ++c)
        {
            auto& s = block.getChannelPointer ((size_t) c)[i];
            lp[c] += a * (s - lp[c]);
            dcY[c] = lp[c] - dcX[c] + r * dcY[c];   // removes DC from the asymmetric mode
            dcX[c] = lp[c];
            s = dcY[c] * g;
        }
    }
    mixer.mixWetSamples (block);
}

void Processor::addSfx (juce::AudioBuffer<float>& buffer)
{
    const bool fire = shotRequest.exchange (0) > 0;
    const bool opened = openRequest.exchange (0) > 0;

    // Never print the effects into an exported song
    if (isNonRealtime() || apvts.getRawParameterValue ("sfx")->load() < 0.5f)
    {
        openPos = -1.0;
        for (auto& p : shotPos) p = -1;
        return;
    }
    if (fire)   { shotPos[nextVoice] = 0; nextVoice = (nextVoice + 1) % 4; }
    if (opened) openPos = 0.0;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float gun = 0.0f;
        for (auto& p : shotPos)
            if (p >= 0)
            {
                gun += shot.getSample (0, p);
                if (++p >= shot.getNumSamples()) p = -1;
            }

        float voice[2] { 0.0f, 0.0f };
        if (openPos >= 0.0 && openPos < openSound.getNumSamples() - 1)
        {
            const int k = (int) openPos;
            const float f = (float) (openPos - k);
            for (int c = 0; c < 2; ++c)
                voice[c] = 0.7f * (openSound.getSample (c, k) * (1.0f - f) + openSound.getSample (c, k + 1) * f);
            openPos += openStep;
        }
        else openPos = -1.0;

        for (int c = 0; c < juce::jmin (2, buffer.getNumChannels()); ++c)
            buffer.addSample (c, i, gun + voice[c]);
    }
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            bpm = pos->getBpm().orFallback (120.0);
            ppq = pos->getPpqPosition().orFallback (0.0);
            playing = pos->getIsPlaying();
        }

    juce::dsp::AudioBlock<float> all (buffer);
    for (int start = 0; start < buffer.getNumSamples(); start += maxBlock)
        distort (all.getSubBlock ((size_t) start, (size_t) juce::jmin (maxBlock, buffer.getNumSamples() - start)));

    level = buffer.getMagnitude (0, buffer.getNumSamples());
    addSfx (buffer);
}

void Processor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
