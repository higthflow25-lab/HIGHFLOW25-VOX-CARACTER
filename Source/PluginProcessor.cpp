#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
struct PresetData
{
    const char* name;
    bool brilloOn;
    float brilloAmount;
    float brilloFreq;
    int brilloChar;
    bool brilloDyn;
    float brilloMix;
    bool dobleOn;
    float dobleGrosor;
    float dobleAncho;
    float dobleMetal;
    bool dobleMono;
    float dobleMix;
    float salidaDb;
};

constexpr std::array<PresetData, 5> kFactoryPresets {{
    { "Voz Principal", true, 42.0f, 5500.0f, 0, true,  22.0f, true,  35.0f, 45.0f, 12.0f, true,  14.0f,  0.0f },
    { "Suave",         true, 26.0f, 6500.0f, 0, true,  16.0f, false, 20.0f, 30.0f,  5.0f, true,   0.0f,  0.0f },
    { "Coro Grande",   true, 55.0f, 4800.0f, 1, false, 28.0f, true,  65.0f, 82.0f, 24.0f, false, 28.0f, -0.5f },
    { "Perreo",        true, 62.0f, 4200.0f, 2, true,  30.0f, true,  50.0f, 60.0f, 32.0f, true,  20.0f, -0.5f },
    { "En Vivo",       true, 48.0f, 5800.0f, 2, true,  24.0f, true,  30.0f, 40.0f, 10.0f, true,  15.0f,  0.0f }
}};
} // namespace

HighflowVoxCaracterProcessor::HighflowVoxCaracterProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    stateA = apvts.copyState();
    stateB = apvts.copyState();
}

juce::AudioProcessorValueTreeState::ParameterLayout HighflowVoxCaracterProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterBool>("power", "POWER", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>("solo_efecto", "SOLO EFECTO", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "salida_db", "SALIDA", juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    // Seccion BRILLO
    params.push_back(std::make_unique<juce::AudioParameterBool>("brillo_on", "BRILLO ON", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "brillo_cantidad", "CANTIDAD", juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 42.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "brillo_freq", "FRECUENCIA", juce::NormalisableRange<float>(3000.0f, 10000.0f, 10.0f, 0.65f), 5500.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "brillo_caracter", "CARACTER", juce::StringArray { "CALIDO", "BRILLANTE", "CONSOLA" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>("brillo_dinamico", "DINAMICO", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "brillo_mix", "BRILLO MIX", juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 22.0f));

    // Seccion DUBLER
    params.push_back(std::make_unique<juce::AudioParameterBool>("doble_on", "DUBLER ON", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "doble_grosor", "GROSOR", juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 35.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "doble_ancho", "ANCHO", juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 45.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "doble_metal", "METAL", juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 12.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("doble_mono_seguro", "MONO SEGURO", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "doble_mix", "DUBLER MIX", juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 0.0f));

    return { params.begin(), params.end() };
}

void HighflowVoxCaracterProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec {
        sampleRate,
        static_cast<juce::uint32>(juce::jmax(1, samplesPerBlock)),
        static_cast<juce::uint32>(juce::jmin(2, getTotalNumOutputChannels()))
    };

    parallelMixer.prepare(spec);
    setLatencySamples(parallelMixer.getLatencySamples());

    outputGainSmoothed.reset(sampleRate, 0.015);
    outputGainSmoothed.setCurrentAndTargetValue(1.0f);
    outputLevelDb.store(-48.0f, std::memory_order_relaxed);
    clipDetected.store(false, std::memory_order_relaxed);
}

void HighflowVoxCaracterProcessor::releaseResources()
{
    parallelMixer.reset();
}

bool HighflowVoxCaracterProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

void HighflowVoxCaracterProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numInputChannels = getTotalNumInputChannels();
    const int numOutputChannels = getTotalNumOutputChannels();
    for (int ch = numInputChannels; ch < numOutputChannels; ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    const bool powerOn = apvts.getRawParameterValue("power")->load() > 0.5f;
    const bool soloOn = apvts.getRawParameterValue("solo_efecto")->load() > 0.5f;
    const float salidaDb = apvts.getRawParameterValue("salida_db")->load();

    const bool brilloOn = apvts.getRawParameterValue("brillo_on")->load() > 0.5f;
    const float brilloAmount = apvts.getRawParameterValue("brillo_cantidad")->load() * 0.01f;
    const float brilloFreq = apvts.getRawParameterValue("brillo_freq")->load();
    const int brilloChar = static_cast<int>(apvts.getRawParameterValue("brillo_caracter")->load());
    const bool brilloDyn = apvts.getRawParameterValue("brillo_dinamico")->load() > 0.5f;
    const float brilloMix = apvts.getRawParameterValue("brillo_mix")->load() * 0.01f;

    const bool dobleOn = apvts.getRawParameterValue("doble_on")->load() > 0.5f;
    const float dobleGrosor = apvts.getRawParameterValue("doble_grosor")->load() * 0.01f;
    const float dobleAncho = apvts.getRawParameterValue("doble_ancho")->load() * 0.01f;
    const float dobleMetal = apvts.getRawParameterValue("doble_metal")->load() * 0.01f;
    const bool dobleMono = apvts.getRawParameterValue("doble_mono_seguro")->load() > 0.5f;
    const float dobleMix = apvts.getRawParameterValue("doble_mix")->load() * 0.01f;

    parallelMixer.setGlobalModes(powerOn, soloOn);
    parallelMixer.setBrilloParameters(brilloOn, brilloAmount, brilloFreq, brilloChar, brilloDyn, brilloMix);
    parallelMixer.setDobleParameters(dobleOn, dobleGrosor, dobleAncho, dobleMetal, dobleMono, dobleMix);

    parallelMixer.processBlock(buffer);

    const float targetGain = powerOn ? juce::Decibels::decibelsToGain(salidaDb) : 1.0f;
    outputGainSmoothed.setTargetValue(targetGain);

    float peak = 0.0f;
    const int nSamples = buffer.getNumSamples();
    const int nCh = buffer.getNumChannels();

    for (int i = 0; i < nSamples; ++i)
    {
        const float g = outputGainSmoothed.getNextValue();
        for (int ch = 0; ch < nCh; ++ch)
        {
            float s = buffer.getSample(ch, i) * g;
            buffer.setSample(ch, i, s);
            peak = juce::jmax(peak, std::abs(s));
        }
    }

    const float db = peak > 0.00001f ? juce::Decibels::gainToDecibels(peak, -48.0f) : -48.0f;
    outputLevelDb.store(juce::jlimit(-48.0f, 6.0f, db), std::memory_order_relaxed);
    if (peak >= 1.0f)
        clipDetected.store(true, std::memory_order_relaxed);
}

int HighflowVoxCaracterProcessor::getNumPrograms()
{
    return static_cast<int>(kFactoryPresets.size());
}

int HighflowVoxCaracterProcessor::getCurrentProgram()
{
    return currentProgramIndex;
}

void HighflowVoxCaracterProcessor::setCurrentProgram(int index)
{
    applyPreset(index);
}

const juce::String HighflowVoxCaracterProcessor::getProgramName(int index)
{
    if (index >= 0 && index < static_cast<int>(kFactoryPresets.size()))
        return kFactoryPresets[static_cast<size_t>(index)].name;
    return {};
}

juce::StringArray HighflowVoxCaracterProcessor::getPresetNames() const
{
    juce::StringArray names;
    for (const auto& p : kFactoryPresets)
        names.add(p.name);
    return names;
}

void HighflowVoxCaracterProcessor::applyPreset(int index)
{
    if (index < 0 || index >= static_cast<int>(kFactoryPresets.size()))
        return;

    currentProgramIndex = index;
    const auto& p = kFactoryPresets[static_cast<size_t>(index)];

    auto setParam = [this](const char* id, float val)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(val));
    };

    setParam("brillo_on", p.brilloOn ? 1.0f : 0.0f);
    setParam("brillo_cantidad", p.brilloAmount);
    setParam("brillo_freq", p.brilloFreq);
    setParam("brillo_caracter", static_cast<float>(p.brilloChar));
    setParam("brillo_dinamico", p.brilloDyn ? 1.0f : 0.0f);
    setParam("brillo_mix", p.brilloMix);
    setParam("doble_on", p.dobleOn ? 1.0f : 0.0f);
    setParam("doble_grosor", p.dobleGrosor);
    setParam("doble_ancho", p.dobleAncho);
    setParam("doble_metal", p.dobleMetal);
    setParam("doble_mono_seguro", p.dobleMono ? 1.0f : 0.0f);
    setParam("doble_mix", p.dobleMix);
    setParam("salida_db", p.salidaDb);
}

void HighflowVoxCaracterProcessor::toggleAB()
{
    if (slotBActive)
    {
        stateB = apvts.copyState();
        apvts.replaceState(stateA);
        slotBActive = false;
    }
    else
    {
        stateA = apvts.copyState();
        apvts.replaceState(stateB);
        slotBActive = true;
    }
}

void HighflowVoxCaracterProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("editorWidth", editorWidth, nullptr);
    state.setProperty("editorHeight", editorHeight, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void HighflowVoxCaracterProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        editorWidth = static_cast<int>(tree.getProperty("editorWidth", 920));
        editorHeight = static_cast<int>(tree.getProperty("editorHeight", 540));
        apvts.replaceState(tree);
    }
}

juce::AudioProcessorEditor* HighflowVoxCaracterProcessor::createEditor()
{
    return new HighflowVoxCaracterEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HighflowVoxCaracterProcessor();
}