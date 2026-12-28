#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <algorithm>

namespace highflow::dsp
{
class BrilloExciter
{
public:
    enum class CharacterMode
    {
        Calido = 0,     // Armonico par, redondo
        Brillante = 1,  // Aire arriba, armonico impar suave
        Consola = 2     // Mezcla analogica equilibrada
    };

    BrilloExciter() = default;

    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        numChannels = juce::jmin<size_t>(2, spec.numChannels);

        oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
            static_cast<int>(numChannels),
            2, // 4x oversampling
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
            true);

        oversampling->initProcessing(static_cast<size_t>(spec.maximumBlockSize));

        const double osSampleRate = sampleRate * static_cast<double>(oversampling->getOversamplingFactor());
        juce::dsp::ProcessSpec osSpec { osSampleRate, spec.maximumBlockSize * 4, static_cast<juce::uint32>(numChannels) };

        hpf.prepare(osSpec);
        hpf.setType(juce::dsp::StateVariableTPTFilterType::highpass);
        hpf.setCutoffFrequency(5500.0f);

        postAirShelf.prepare(osSpec);
        updateShelfFilter(osSampleRate, 10000.0f, 1.0f);

        envelope.assign(numChannels, 0.0f);
        attackCoeff = std::exp(-1.0f / (0.002f * static_cast<float>(osSampleRate)));
        releaseCoeff = std::exp(-1.0f / (0.065f * static_cast<float>(osSampleRate)));

        amountSmoothed.reset(sampleRate, 0.02);
        freqSmoothed.reset(sampleRate, 0.02);
        amountSmoothed.setCurrentAndTargetValue(0.35f);
        freqSmoothed.setCurrentAndTargetValue(5500.0f);
    }

    void reset()
    {
        if (oversampling != nullptr)
            oversampling->reset();
        hpf.reset();
        postAirShelf.reset();
        std::fill(envelope.begin(), envelope.end(), 0.0f);
    }

    int getLatencySamples() const noexcept
    {
        return oversampling != nullptr ? static_cast<int>(oversampling->getLatencyInSamples()) : 0;
    }

    void setParameters(float amount01, float freqHz, int characterIndex, bool dynamicEnabled)
    {
        amountSmoothed.setTargetValue(juce::jlimit(0.0f, 1.0f, amount01));
        freqSmoothed.setTargetValue(juce::jlimit(3000.0f, 10000.0f, freqHz));
        characterMode = static_cast<CharacterMode>(juce::jlimit(0, 2, characterIndex));
        isDynamic = dynamicEnabled;
    }

    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        if (oversampling == nullptr || buffer.getNumSamples() == 0)
            return;

        const float currentFreq = freqSmoothed.getNextValue();
        hpf.setCutoffFrequency(currentFreq);

        const float currentAmount = amountSmoothed.getNextValue();
        if (currentAmount <= 0.0001f)
        {
            buffer.clear();
            return;
        }

        const double osSampleRate = sampleRate * static_cast<double>(oversampling->getOversamplingFactor());
        if (characterMode == CharacterMode::Brillante)
            updateShelfFilter(osSampleRate, juce::jmax(currentFreq, 7500.0f), 1.35f);
        else if (characterMode == CharacterMode::Calido)
            updateShelfFilter(osSampleRate, juce::jmax(currentFreq, 6000.0f), 0.95f);
        else
            updateShelfFilter(osSampleRate, juce::jmax(currentFreq, 6800.0f), 1.12f);

        juce::dsp::AudioBlock<float> inputBlock(buffer);
        auto osBlock = oversampling->processSamplesUp(inputBlock);

        hpf.process(juce::dsp::ProcessContextReplacing<float>(osBlock));

        const size_t osNumChannels = osBlock.getNumChannels();
        const size_t osNumSamples = osBlock.getNumSamples();
        const float drive = 1.0f + currentAmount * 4.5f;

        for (size_t ch = 0; ch < osNumChannels; ++ch)
        {
            float* data = osBlock.getChannelPointer(ch);
            float env = envelope[ch];

            for (size_t i = 0; i < osNumSamples; ++i)
            {
                const float x = data[i];
                const float absX = std::abs(x);

                if (absX > env)
                    env = attackCoeff * env + (1.0f - attackCoeff) * absX;
                else
                    env = releaseCoeff * env + (1.0f - releaseCoeff) * absX;

                float dynScale = 1.0f;
                if (isDynamic)
                {
                    // Mas armonicos en pasajes suaves, se calma en picos/S fuertes
                    const float reduction = 1.0f / (1.0f + env * 6.5f);
                    dynScale = juce::jlimit(0.28f, 1.25f, 0.35f + 0.90f * reduction);
                }

                const float driven = x * drive * dynScale;
                float shaped = 0.0f;

                switch (characterMode)
                {
                    case CharacterMode::Calido:
                    {
                        // Armonico par (2do armonico) + saturacion blanda
                        const float even = 0.32f * (driven * driven) / (1.0f + std::abs(driven));
                        shaped = std::tanh(driven * 0.85f) + even * (x >= 0.0f ? 1.0f : -0.45f);
                        break;
                    }
                    case CharacterMode::Brillante:
                    {
                        // Aire arriba con armonicos impares limpios
                        shaped = std::atan(driven * 1.15f) * 0.85f;
                        break;
                    }
                    case CharacterMode::Consola:
                    {
                        // Mezcla equilibrada par + impar
                        const float soft = std::tanh(driven);
                        const float even = 0.16f * (driven * driven);
                        shaped = soft * 0.88f + even;
                        break;
                    }
                }

                // Solo conservamos la componente armonica generada + aire controlado
                data[i] = (shaped - x * 0.35f) * (0.45f + currentAmount * 0.45f);
            }

            envelope[ch] = env;
        }

        postAirShelf.process(juce::dsp::ProcessContextReplacing<float>(osBlock));
        oversampling->processSamplesDown(inputBlock);
    }

private:
    void updateShelfFilter(double osRate, float freq, float gainLinear)
    {
        *postAirShelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf(
            osRate, freq, 0.707f, gainLinear);
    }

    double sampleRate { 44100.0 };
    size_t numChannels { 2 };

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::dsp::StateVariableTPTFilter<float> hpf;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> postAirShelf;

    std::vector<float> envelope;
    float attackCoeff { 0.99f };
    float releaseCoeff { 0.999f };

    juce::SmoothedValue<float> amountSmoothed;
    juce::SmoothedValue<float> freqSmoothed;

    CharacterMode characterMode { CharacterMode::Calido };
    bool isDynamic { true };
};
} // namespace highflow::dsp