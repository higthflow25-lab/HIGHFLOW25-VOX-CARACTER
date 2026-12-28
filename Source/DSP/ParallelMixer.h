#pragma once

#include <juce_dsp/juce_dsp.h>
#include "BrilloExciter.h"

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
        const int latency = brillo.getLatencySamples();

        dryDelayLine.prepare(spec);
        dryDelayLine.setMaximumDelayInSamples(juce::jmax(1, latency + 64));
        dryDelayLine.setDelay(static_cast<float>(latency));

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
        dryDelayLine.reset();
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

    void setDobleParameters(bool enabled, float mix01)
    {
        dobleEnabled = enabled;
        // Parte 2 conectara el DSP completo de DOBLE; en Parte 1 mantiene la estructura paralela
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
            // Bypass total: compensamos latencia para mantener fase y alineacion en el DAW
            juce::dsp::AudioBlock<float> dryBlock(buffer);
            dryDelayLine.process(juce::dsp::ProcessContextReplacing<float>(dryBlock));
            return;
        }

        const float targetBrilloMix = brilloMixSmoothed.getTargetValue();
        const float currentBrilloMix = brilloMixSmoothed.getCurrentValue();
        const bool brilloActive = brilloEnabled && (targetBrilloMix > 0.0f || currentBrilloMix > 0.0f);

        // Copiamos la entrada limpia al bus paralelo de BRILLO antes de retrasar el seco
        if (brilloActive)
        {
            for (int ch = 0; ch < nCh; ++ch)
                brilloBuffer.copyFrom(ch, 0, buffer, ch, 0, nSamples);

            juce::AudioBuffer<float> brilloSlice(brilloBuffer.getArrayOfWritePointers(), nCh, nSamples);
            brillo.processBlock(brilloSlice);
        }

        // Canal seco INTACTO: solo compensacion de latencia exacta
        juce::dsp::AudioBlock<float> dryBlock(buffer);
        dryDelayLine.process(juce::dsp::ProcessContextReplacing<float>(dryBlock));

        // Regla de oro / Prueba nula: si ambos MIX estan en 0 y no hay SOLO, salida = seco intacto
        if (!soloEffect && !brilloActive && dobleMixSmoothed.getTargetValue() <= 0.0f && dobleMixSmoothed.getCurrentValue() <= 0.0f)
        {
            return;
        }

        if (soloEffect)
            buffer.clear();

        if (brilloActive)
        {
            for (int i = 0; i < nSamples; ++i)
            {
                const float mix = brilloMixSmoothed.getNextValue();
                for (int ch = 0; ch < nCh; ++ch)
                {
                    const float wet = brilloBuffer.getSample(ch, i);
                    buffer.addSample(ch, i, wet * mix);
                }
            }
        }
        else
        {
            brilloMixSmoothed.skip(nSamples);
        }

        dobleMixSmoothed.skip(nSamples);
    }

private:
    double sampleRate { 44100.0 };
    int maxBlockSize { 512 };
    int numChannels { 2 };

    BrilloExciter brillo;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelayLine { 4096 };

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