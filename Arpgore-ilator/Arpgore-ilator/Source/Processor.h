#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

class Processor : public juce::AudioProcessor
{
public:
    Processor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Arpgore-ilator"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // UI -> audio
    std::atomic<int> shotRequest { 0 }, openRequest { 0 };
    // audio -> UI
    std::atomic<double> bpm { 120.0 }, ppq { 0.0 };
    std::atomic<bool> playing { false };
    std::atomic<float> level { 0.0f };

private:
    void distort (juce::dsp::AudioBlock<float>);
    void addSfx (juce::AudioBuffer<float>&);

    juce::dsp::Oversampling<float> os { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::dsp::DryWetMixer<float> mixer { 512 };
    juce::SmoothedValue<float> drive, outGain;
    float lp[2] {}, dcX[2] {}, dcY[2] {};
    double rate = 44100.0;
    int maxBlock = 512;

    juce::AudioBuffer<float> shot, openSound;
    double openStep = 1.0, openPos = -1.0;
    int shotPos[4] { -1, -1, -1, -1 };
    int nextVoice = 0;
};
