#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "DSP/ParallelMixer.h"
#include <atomic>
#include <array>

class HighflowVoxCaracterProcessor : public juce::AudioProcessor
{
public:
    HighflowVoxCaracterProcessor();
    ~HighflowVoxCaracterProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // A/B y Presets
    void toggleAB();
    bool isSlotBActive() const noexcept { return slotBActive; }
    void applyPreset(int index);
    juce::StringArray getPresetNames() const;

    // Medidor LED (-48 a 0 dB) + CLIP
    float getOutputLevelDb() const noexcept { return outputLevelDb.load(std::memory_order_relaxed); }
    bool getClipDetected() const noexcept { return clipDetected.load(std::memory_order_relaxed); }
    void clearClip() noexcept { clipDetected.store(false, std::memory_order_relaxed); }

    // Memoria de tamano de ventana
    void setSavedEditorSize(int w, int h) noexcept { editorWidth = w; editorHeight = h; }
    int getSavedEditorWidth() const noexcept { return editorWidth; }
    int getSavedEditorHeight() const noexcept { return editorHeight; }

private:
    juce::AudioProcessorValueTreeState apvts;
    highflow::dsp::ParallelMixer parallelMixer;

    juce::SmoothedValue<float> outputGainSmoothed;
    std::atomic<float> outputLevelDb { -48.0f };
    std::atomic<bool> clipDetected { false };

    // Estado A/B
    juce::ValueTree stateA;
    juce::ValueTree stateB;
    bool slotBActive { false };

    int currentProgramIndex { 0 };
    int editorWidth { 920 };
    int editorHeight { 540 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HighflowVoxCaracterProcessor)
};