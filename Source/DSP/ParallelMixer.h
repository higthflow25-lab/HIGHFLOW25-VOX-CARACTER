#pragma once

#include <juce_dsp/juce_dsp.h>
#include "BrilloExciter.h"
#include "DublerEngine.h"

namespace highflow::dsp
{
class ParallelMixer
{
public:
    ParallelMixer() = default;

    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        maxBlockSize = static_cast<int>(spec.maximumBlockSize);
        numChannels = static_cast<int>(juce::jmin<size_t>(2, spec.numChannels));

        brillo.prepare(spec);
        dubler.prepare(spec);

        const int latency = brillo.getLatencySamples();

        dryDelayLine.prepare(spec);
        dryDelayLine.setMaximumDelayInSamples(juce::jmax(1, latency + 64));
        dryDelayLine.setDelay(static_cast<float>(latency));

        // Compensacion de latencia para DUBLER respecto a BRILLO
        dublerLatencyDelay.prepare(spec);
        dublerLatencyDelay.setMaximumDelayInSamples(juce::jmax(1, latency + 64));
        dublerLatencyDelay.setDelay(static_cast<float>(latency));

        brilloBuffer.setSize(numChannels, maxBlockSize, false, true, true);
        dobleBuffer.setSize(numChannels, maxBlockSize, false, true, true);

        brilloMixSmoothed.reset(sampleRate, 0.015);
        dobleMixSmoothed.reset(sampleRate, 0.015);
        brilloMixSmoothed.setCurrentAndTargetValue(0.0f);
        dobleMixSmoothed.setCurrentAndTargetValue(0.0f);
    }

    void reset()
    {
        brillo.reset();
        dubler.reset();
        dryDelayLine.reset();
        dublerLatencyDelay.reset();
        brilloBuffer.clear();
        dobleBuffer.clear();
    }

    int getLatencySamples() const noexcept
    {
        return brillo.getLatencySamples();
    }

    void setBrilloParameters(bool enabled, float amount01, float freqHz, int characterIdx, bool dynamicEnabled, float mix01)
    {
        brilloEnabled = enabled;
        brillo.setParameters(amount01, freqHz, characterIdx, dynamicEnabled);
        brilloMixSmoothed.setTargetValue(enabled ? juce::jlimit(0.0f, 1.0f, mix01) : 0.0f);
    }

    void setDobleParameters(bool enabled, float grosor01, float ancho01, float metal01, bool monoSafe, float mix01)
    {
        dobleEnabled = enabled;
        dubler.setParameters(grosor01, ancho01, metal01, monoSafe);
        dobleMixSmoothed.setTargetValue(enabled ? juce::jlimit(0.0f, 1.0f, mix01) : 0.0f);
    }

    void setGlobalModes(bool powerOn, bool soloEffectOn)
    {
        powerEnabled = powerOn;
        soloEffect = soloEffectOn;
    }

    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        const int nSamples = buffer.getNumSamples();
        const int nCh = juce::jmin(buffer.getNumChannels(), numChannels);
        if (nSamples == 0 || nCh == 0)
            return;

        if (!powerEnabled)
        {
            juce::dsp::AudioBlock<float> dryBlock(buffer);
            dryDelayLine.process(juce::dsp::ProcessContextReplacing<float>(dryBlock));
            return;
        }

        const bool brilloActive = brilloEnabled && (brilloMixSmoothed.getTargetValue() > 0.0f || brilloMixSmoothed.getCurrentValue() > 0.0f);
        const bool dobleActive = dobleEnabled && (dobleMixSmoothed.getTargetValue() > 0.0f || dobleMixSmoothed.getCurrentValue() > 0.0f);

        if (brilloActive)
        {
            for (int ch = 0; ch < nCh; ++ch)
                brilloBuffer.copyFrom(ch, 0, buffer, ch, 0, nSamples);

            juce::AudioBuffer<float> brilloSlice(brilloBuffer.getArrayOfWritePointers(), nCh, nSamples);
            brillo.processBlock(brilloSlice);
        }

        if (dobleActive)
        {
            for (int ch = 0; ch < nCh; ++ch)
                dobleBuffer.copyFrom(ch, 0, buffer, ch, 0, nSamples);

            juce::AudioBuffer<float> dobleSlice(dobleBuffer.getArrayOfWritePointers(), nCh, nSamples);
            dubler.processBlock(dobleSlice);

            juce::dsp::AudioBlock<float> dublerBlock(dobleSlice);
            dublerLatencyDelay.process(juce::dsp::ProcessContextReplacing<float>(dublerBlock));
        }

        // Canal seco INTACTO: solo compensacion de latencia exacta
        juce::dsp::AudioBlock<float> dryBlock(buffer);
        dryDelayLine.process(juce::dsp::ProcessContextReplacing<float>(dryBlock));

        // Regla de oro / Prueba nula: si ambos MIX estan en 0 y no hay SOLO, salida = seco intacto
        if (!soloEffect && !brilloActive && !dobleActive)
            return;

        if (soloEffect)
            buffer.clear();

        if (brilloActive)
        {
            for (int i = 0; i < nSamples; ++i)
            {
                const float mix = brilloMixSmoothed.getNextValue();
                for (int ch = 0; ch < nCh; ++ch)
                    buffer.addSample(ch, i, brilloBuffer.getSample(ch, i) * mix);
            }
        }
        else
        {
            brilloMixSmoothed.skip(nSamples);
        }

        if (dobleActive)
        {
            for (int i = 0; i < nSamples; ++i)
            {
                const float mix = dobleMixSmoothed.getNextValue();
                for (int ch = 0; ch < nCh; ++ch)
                    buffer.addSample(ch, i, dobleBuffer.getSample(ch, i) * mix);
            }
        }
        else
        {
            dobleMixSmoothed.skip(nSamples);
        }
    }

private:
    double sampleRate { 44100.0 };
    int maxBlockSize { 512 };
    int numChannels { 2 };

    BrilloExciter brillo;
    DublerEngine dubler;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelayLine { 4096 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dublerLatencyDelay { 4096 };

    juce::AudioBuffer<float> brilloBuffer;
    juce::AudioBuffer<float> dobleBuffer;

    juce::SmoothedValue<float> brilloMixSmoothed;
    juce::SmoothedValue<float> dobleMixSmoothed;

    bool powerEnabled { true };
    bool soloEffect { false };
    bool brilloEnabled { true };
    bool dobleEnabled { false };
};
} // namespace highflow::dsp