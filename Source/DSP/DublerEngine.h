#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>

namespace highflow::dsp
{
class DublerEngine
{
public:
    DublerEngine() = default;

    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        numChannels = static_cast<int>(juce::jmin<size_t>(2, spec.numChannels));

        const int maxDelaySamples = static_cast<int>(sampleRate * 0.08) + 128; // 80 ms margen
        delayLineL.prepare(spec);
        delayLineR.prepare(spec);
        delayLineL.setMaximumDelayInSamples(maxDelaySamples);
        delayLineR.setMaximumDelayInSamples(maxDelaySamples);

        // Filtro suave para que METAL nunca suene a lata ni robot
        juce::dsp::ProcessSpec monoSpec { sampleRate, spec.maximumBlockSize, 1 };
        metalToneFilterL.prepare(monoSpec);
        metalToneFilterR.prepare(monoSpec);
        metalToneFilterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        metalToneFilterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        metalToneFilterL.setCutoffFrequency(9500.0f);
        metalToneFilterR.setCutoffFrequency(9500.0f);

        grosorSmoothed.reset(sampleRate, 0.02);
        anchoSmoothed.reset(sampleRate, 0.02);
        metalSmoothed.reset(sampleRate, 0.02);

        grosorSmoothed.setCurrentAndTargetValue(0.35f);
        anchoSmoothed.setCurrentAndTargetValue(0.45f);
        metalSmoothed.setCurrentAndTargetValue(0.12f);

        lfoPhaseL = 0.0;
        lfoPhaseR = 0.37; // Desfase L/R para anchura natural
        feedbackL = 0.0f;
        feedbackR = 0.0f;
    }

    void reset()
    {
        delayLineL.reset();
        delayLineR.reset();
        metalToneFilterL.reset();
        metalToneFilterR.reset();
        feedbackL = 0.0f;
        feedbackR = 0.0f;
    }

    void setParameters(float grosor01, float ancho01, float metal01, bool monoSafe)
    {
        grosorSmoothed.setTargetValue(juce::jlimit(0.0f, 1.0f, grosor01));
        anchoSmoothed.setTargetValue(juce::jlimit(0.0f, 1.0f, ancho01));
        metalSmoothed.setTargetValue(juce::jlimit(0.0f, 1.0f, metal01));
        monoSafeEnabled = monoSafe;
    }

    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        const int nSamples = buffer.getNumSamples();
        const int nCh = buffer.getNumChannels();
        if (nSamples == 0 || nCh == 0)
            return;

        // Modulacion lenta tipo ADT (10 - 30 ms) + micro-desafinacion
        const double lfoIncL = (0.42 / sampleRate) * juce::MathConstants<double>::twoPi;
        const double lfoIncR = (0.51 / sampleRate) * juce::MathConstants<double>::twoPi;

        float* ch0 = buffer.getWritePointer(0);
        float* ch1 = nCh > 1 ? buffer.getWritePointer(1) : nullptr;

        for (int i = 0; i < nSamples; ++i)
        {
            const float grosor = grosorSmoothed.getNextValue();
            const float ancho = anchoSmoothed.getNextValue();
            const float metal = metalSmoothed.getNextValue();

            const float inL = ch0[i];
            const float inR = ch1 != nullptr ? ch1[i] : inL;

            // Retraso base ADT entre 10 ms y 28 ms segun GROSOR
            const float baseDelayMs = 10.0f + grosor * 18.0f;
            const float lfoL = static_cast<float>(std::sin(lfoPhaseL));
            const float lfoR = static_cast<float>(std::sin(lfoPhaseR));

            // Micro-desafinacion suave (max +/- 1.8 ms de barrido)
            const float modDepthMs = 0.35f + grosor * 1.45f;
            const float delayMsL = juce::jlimit(4.0f, 35.0f, baseDelayMs + lfoL * modDepthMs);
            const float delayMsR = juce::jlimit(4.0f, 35.0f, baseDelayMs + 2.5f + lfoR * modDepthMs);

            const float delaySamplesL = delayMsL * static_cast<float>(sampleRate) * 0.001f;
            const float delaySamplesR = delayMsR * static_cast<float>(sampleRate) * 0.001f;

            // Feedback flanger controlado (nunca pasa de 0.28 para evitar sonido a lata/robot)
            const float fbAmount = metal * 0.28f;

            delayLineL.pushSample(0, inL + feedbackL * fbAmount);
            delayLineR.pushSample(0, inR + feedbackR * fbAmount);

            float wetL = delayLineL.popSample(0, delaySamplesL);
            float wetR = delayLineR.popSample(0, delaySamplesR);

            // Filtro suave en el lazo de feedback
            feedbackL = metalToneFilterL.processSample(0, wetL);
            feedbackR = metalToneFilterR.processSample(0, wetR);

            // Control de anchura estereo (Mid/Side)
            const float mid = 0.5f * (wetL + wetR);
            const float side = 0.5f * (wetL - wetR) * (0.2f + ancho * 1.1f);

            float outL = mid + side;
            float outR = mid - side;

            if (monoSafeEnabled)
            {
                // Reduce ligeramente el Side extremo para compatibilidad mono en clubes/celulares
                const float safeMid = 0.5f * (outL + outR);
                const float safeSide = 0.5f * (outL - outR) * 0.72f;
                outL = safeMid + safeSide;
                outR = safeMid - safeSide;
            }

            ch0[i] = outL;
            if (ch1 != nullptr)
                ch1[i] = outR;

            lfoPhaseL += lfoIncL;
            lfoPhaseR += lfoIncR;
            if (lfoPhaseL >= juce::MathConstants<double>::twoPi) lfoPhaseL -= juce::MathConstants<double>::twoPi;
            if (lfoPhaseR >= juce::MathConstants<double>::twoPi) lfoPhaseR -= juce::MathConstants<double>::twoPi;
        }
    }

private:
    double sampleRate { 44100.0 };
    int numChannels { 2 };

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLineL { 8192 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLineR { 8192 };

    juce::dsp::StateVariableTPTFilter<float> metalToneFilterL;
    juce::dsp::StateVariableTPTFilter<float> metalToneFilterR;

    juce::SmoothedValue<float> grosorSmoothed;
    juce::SmoothedValue<float> anchoSmoothed;
    juce::SmoothedValue<float> metalSmoothed;

    double lfoPhaseL { 0.0 };
    double lfoPhaseR { 0.37 };
    float feedbackL { 0.0f };
    float feedbackR { 0.0f };
    bool monoSafeEnabled { true };
};
} // namespace highflow::dsp