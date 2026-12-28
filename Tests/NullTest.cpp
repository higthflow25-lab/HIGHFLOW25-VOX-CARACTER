#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "../Source/PluginProcessor.h"
#include <cmath>
#include <iostream>

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    HighflowVoxCaracterProcessor processor;
    const double sampleRate = 48000.0;
    const int blockSize = 512;
    const int totalSamples = 4096;

    processor.setPlayConfigDetails(2, 2, sampleRate, blockSize);
    processor.prepareToPlay(sampleRate, blockSize);

    auto& apvts = processor.getAPVTS();
    auto setParam = [&apvts](const char* id, float val)
    {
        if (auto* p = apvts.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(val));
    };

    // Regla de oro: con ambos MIX en 0, la salida debe ser identica muestra por muestra
    setParam("power", 1.0f);
    setParam("solo_efecto", 0.0f);
    setParam("salida_db", 0.0f);
    setParam("brillo_on", 1.0f);
    setParam("brillo_mix", 0.0f);
    setParam("doble_on", 1.0f);
    setParam("doble_mix", 0.0f);

    juce::AudioBuffer<float> input(2, totalSamples);
    juce::AudioBuffer<float> output(2, totalSamples);

    for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = 0; i < totalSamples; ++i)
        {
            const float phase = static_cast<float>(i) * 0.0314159265f * (ch == 0 ? 1.0f : 1.35f);
            input.setSample(ch, i, 0.5f * std::sin(phase));
        }
    }

    output.makeCopyOf(input);

    juce::MidiBuffer midi;
    for (int offset = 0; offset < totalSamples; offset += blockSize)
    {
        const int n = juce::jmin(blockSize, totalSamples - offset);
        juce::AudioBuffer<float> slice(output.getArrayOfWritePointers(), 2, offset, n);
        processor.processBlock(slice, midi);
    }

    const int latency = processor.getLatencySamples();
    float maxError = 0.0f;

    for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = latency; i < totalSamples; ++i)
        {
            const float expected = input.getSample(ch, i - latency);
            const float actual = output.getSample(ch, i);
            const float err = std::abs(actual - expected);
            if (err > maxError)
                maxError = err;
        }
    }

    std::cout << "NullTest latency=" << latency << " samples, maxError=" << maxError << std::endl;

    if (maxError > 1e-6f)
    {
        std::cerr << "FALLO PRUEBA NULA: la salida no es identica a la entrada." << std::endl;
        return 1;
    }

    std::cout << "PRUEBA NULA SUPERADA: identidad muestra por muestra verificada." << std::endl;
    return 0;
}