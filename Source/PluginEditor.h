#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "UI/HighflowLookAndFeel.h"

class HighflowVoxCaracterEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit HighflowVoxCaracterEditor(HighflowVoxCaracterProcessor& p);
    ~HighflowVoxCaracterEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void configureKnob(juce::Slider& slider, juce::Label& label, const juce::String& text, const juce::String& suffix);
    void updateCharacterButtons();

    HighflowVoxCaracterProcessor& processor;
    highflow::ui::HighflowLookAndFeel lookAndFeel;

    // Globales
    juce::TextButton powerButton { "POWER" };
    juce::TextButton soloEfectoButton { "SOLO EFECTO" };
    juce::TextButton abButton { "A / B" };
    juce::ComboBox presetBox;
    juce::TextButton guardarPresetButton { "GUARDAR" };

    juce::Slider salidaSlider;
    juce::Label salidaLabel;

    // Seccion BRILLO
    juce::TextButton brilloOnButton { "BRILLO ON" };
    juce::Slider brilloCantidadSlider, brilloFreqSlider, brilloMixSlider;
    juce::Label brilloCantidadLabel, brilloFreqLabel, brilloMixLabel;
    juce::TextButton calidoButton { "CALIDO" };
    juce::TextButton brillanteButton { "BRILLANTE" };
    juce::TextButton consolaButton { "CONSOLA" };
    juce::TextButton dinamicoButton { "DINAMICO" };

    // Seccion DOBLE
    juce::TextButton dobleOnButton { "DOBLE ON" };
    juce::Slider dobleGrosorSlider, dobleAnchoSlider, dobleMetalSlider, dobleMixSlider;
    juce::Label dobleGrosorLabel, dobleAnchoLabel, dobleMetalLabel, dobleMixLabel;
    juce::TextButton monoSeguroButton { "MONO SEGURO" };

    // Attachments APVTS
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    std::unique_ptr<ButtonAttachment> powerAtt, soloAtt, brilloOnAtt, dinamicoAtt, dobleOnAtt, monoSeguroAtt;
    std::unique_ptr<SliderAttachment> salidaAtt, brilloCantidadAtt, brilloFreqAtt, brilloMixAtt;
    std::unique_ptr<SliderAttachment> dobleGrosorAtt, dobleAnchoAtt, dobleMetalAtt, dobleMixAtt;

    float meterDb { -48.0f };
    bool clipLedOn { false };
    juce::Rectangle<int> meterBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HighflowVoxCaracterEditor)
};