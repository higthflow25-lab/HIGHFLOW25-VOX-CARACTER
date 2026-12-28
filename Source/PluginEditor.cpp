#include "PluginEditor.h"

HighflowVoxCaracterEditor::HighflowVoxCaracterEditor(HighflowVoxCaracterProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lookAndFeel);

    auto& apvts = processor.getAPVTS();

    // Globales
    powerButton.setClickingTogglesState(true);
    addAndMakeVisible(powerButton);
    powerAtt = std::make_unique<ButtonAttachment>(apvts, "power", powerButton);

    soloEfectoButton.setClickingTogglesState(true);
    addAndMakeVisible(soloEfectoButton);
    soloAtt = std::make_unique<ButtonAttachment>(apvts, "solo_efecto", soloEfectoButton);

    abButton.onClick = [this]
    {
        processor.toggleAB();
        abButton.setButtonText(processor.isSlotBActive() ? "B / A" : "A / B");
        updateCharacterButtons();
    };
    addAndMakeVisible(abButton);

    presetBox.addItemList(processor.getPresetNames(), 1);
    presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
        {
            processor.applyPreset(idx);
            updateCharacterButtons();
        }
    };
    addAndMakeVisible(presetBox);

    guardarPresetButton.onClick = [this]
    {
        auto chooser = std::make_shared<juce::FileChooser>("Guardar preset", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.xml");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                             [this, chooser](const juce::FileChooser& fc)
                             {
                                 auto file = fc.getResult();
                                 if (file != juce::File{})
                                 {
                                     auto state = processor.getAPVTS().copyState();
                                     if (auto xml = state.createXml())
                                         xml->writeTo(file.withFileExtension(".xml"));
                                 }
                             });
    };
    addAndMakeVisible(guardarPresetButton);

    configureKnob(salidaSlider, salidaLabel, "SALIDA", " dB");
    salidaAtt = std::make_unique<SliderAttachment>(apvts, "salida_db", salidaSlider);

    // Seccion BRILLO
    brilloOnButton.setClickingTogglesState(true);
    addAndMakeVisible(brilloOnButton);
    brilloOnAtt = std::make_unique<ButtonAttachment>(apvts, "brillo_on", brilloOnButton);

    configureKnob(brilloCantidadSlider, brilloCantidadLabel, "CANTIDAD", " %");
    brilloCantidadAtt = std::make_unique<SliderAttachment>(apvts, "brillo_cantidad", brilloCantidadSlider);

    configureKnob(brilloFreqSlider, brilloFreqLabel, "FRECUENCIA", " Hz");
    brilloFreqAtt = std::make_unique<SliderAttachment>(apvts, "brillo_freq", brilloFreqSlider);

    configureKnob(brilloMixSlider, brilloMixLabel, "MIX", " %");
    brilloMixAtt = std::make_unique<SliderAttachment>(apvts, "brillo_mix", brilloMixSlider);

    auto setCharMode = [this](int mode)
    {
        if (auto* param = processor.getAPVTS().getParameter("brillo_caracter"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(mode)));
        updateCharacterButtons();
    };

    calidoButton.setClickingTogglesState(true);
    brillanteButton.setClickingTogglesState(true);
    consolaButton.setClickingTogglesState(true);
    calidoButton.onClick = [setCharMode] { setCharMode(0); };
    brillanteButton.onClick = [setCharMode] { setCharMode(1); };
    consolaButton.onClick = [setCharMode] { setCharMode(2); };
    addAndMakeVisible(calidoButton);
    addAndMakeVisible(brillanteButton);
    addAndMakeVisible(consolaButton);

    dinamicoButton.setClickingTogglesState(true);
    addAndMakeVisible(dinamicoButton);
    dinamicoAtt = std::make_unique<ButtonAttachment>(apvts, "brillo_dinamico", dinamicoButton);

    // Seccion DUBLER (renombrado desde DOBLE)
    dobleOnButton.setButtonText("DUBLER ON");
    dobleOnButton.setClickingTogglesState(true);
    addAndMakeVisible(dobleOnButton);
    dobleOnAtt = std::make_unique<ButtonAttachment>(apvts, "doble_on", dobleOnButton);

    configureKnob(dobleGrosorSlider, dobleGrosorLabel, "GROSOR", " %");
    dobleGrosorAtt = std::make_unique<SliderAttachment>(apvts, "doble_grosor", dobleGrosorSlider);

    configureKnob(dobleAnchoSlider, dobleAnchoLabel, "ANCHO", " %");
    dobleAnchoAtt = std::make_unique<SliderAttachment>(apvts, "doble_ancho", dobleAnchoSlider);

    configureKnob(dobleMetalSlider, dobleMetalLabel, "METAL", " %");
    dobleMetalAtt = std::make_unique<SliderAttachment>(apvts, "doble_metal", dobleMetalSlider);

    configureKnob(dobleMixSlider, dobleMixLabel, "MIX", " %");
    dobleMixAtt = std::make_unique<SliderAttachment>(apvts, "doble_mix", dobleMixSlider);

    monoSeguroButton.setClickingTogglesState(true);
    addAndMakeVisible(monoSeguroButton);
    monoSeguroAtt = std::make_unique<ButtonAttachment>(apvts, "doble_mono_seguro", monoSeguroButton);

    updateCharacterButtons();

    setResizable(true, true);
    setResizeLimits(820, 480, 1440, 880);
    setSize(processor.getSavedEditorWidth(), processor.getSavedEditorHeight());

    startTimerHz(30);
}

HighflowVoxCaracterEditor::~HighflowVoxCaracterEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void HighflowVoxCaracterEditor::configureKnob(juce::Slider& slider, juce::Label& label,
                                              const juce::String& text, const juce::String& suffix)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
    slider.setTextValueSuffix(suffix);
    slider.setColour(juce::Slider::textBoxTextColourId, highflow::ui::kTextPrimary);
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, highflow::ui::kTextMuted);
    label.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    addAndMakeVisible(label);
}

void HighflowVoxCaracterEditor::updateCharacterButtons()
{
    const int mode = static_cast<int>(processor.getAPVTS().getRawParameterValue("brillo_caracter")->load());
    calidoButton.setToggleState(mode == 0, juce::dontSendNotification);
    brillanteButton.setToggleState(mode == 1, juce::dontSendNotification);
    consolaButton.setToggleState(mode == 2, juce::dontSendNotification);
}

void HighflowVoxCaracterEditor::timerCallback()
{
    meterDb = processor.getOutputLevelDb();
    clipLedOn = processor.getClipDetected();
    if (!meterBounds.isEmpty())
        repaint(meterBounds);
}

void HighflowVoxCaracterEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Panel negro cepillado estilo VOX-73
    juce::ColourGradient bgGrad(juce::Colour(0xff14141a), 0.0f, 0.0f,
                                juce::Colour(0xff0b0b0f), 0.0f, bounds.getHeight(), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    g.setColour(highflow::ui::kBorderSubtle);
    g.drawRect(bounds.reduced(1.0f), 1.5f);

    // Tornillos en las 4 esquinas
    highflow::ui::drawCornerScrew(g, 16.0f, 16.0f);
    highflow::ui::drawCornerScrew(g, bounds.getWidth() - 16.0f, 16.0f);
    highflow::ui::drawCornerScrew(g, 16.0f, bounds.getHeight() - 16.0f);
    highflow::ui::drawCornerScrew(g, bounds.getWidth() - 16.0f, bounds.getHeight() - 16.0f);

    // Firma HIGHFLOW25 arriba izquierda
    highflow::ui::drawHighflowBrand(g, { 34.0f, 12.0f, 190.0f, 30.0f });

    // Titulo grande debajo del logo (sin solaparse con presets a la derecha)
    g.setColour(highflow::ui::kTextPrimary);
    g.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    g.drawText("VOX CARACTER", juce::Rectangle<float>(34.0f, 40.0f, 340.0f, 28.0f),
               juce::Justification::centredLeft);

    g.setColour(highflow::ui::kNeonPurpleGlow);
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText("EXCITADOR DE ARMONICOS + DUBLER",
               juce::Rectangle<float>(34.0f, 66.0f, 340.0f, 16.0f),
               juce::Justification::centredLeft);

    // Linea divisoria sutil bajo la cabecera
    g.setColour(highflow::ui::kBorderSubtle);
    g.drawLine(22.0f, 88.0f, bounds.getWidth() - 22.0f, 88.0f, 1.0f);

    // Cajas de secciones
    const int margin = 22;
    const int topY = 98;
    const int bottomY = getHeight() - 36;
    const int sectionH = bottomY - topY;
    const int centerW = 120;
    const int sideW = (getWidth() - margin * 2 - centerW - 24) / 2;

    juce::Rectangle<float> brilloBox(static_cast<float>(margin), static_cast<float>(topY),
                                     static_cast<float>(sideW), static_cast<float>(sectionH));
    juce::Rectangle<float> dublerBox(static_cast<float>(margin + sideW + centerW + 24), static_cast<float>(topY),
                                     static_cast<float>(sideW), static_cast<float>(sectionH));

    g.setColour(highflow::ui::kBgSection);
    g.fillRoundedRectangle(brilloBox, 8.0f);
    g.fillRoundedRectangle(dublerBox, 8.0f);

    g.setColour(highflow::ui::kBorderSubtle);
    g.drawRoundedRectangle(brilloBox, 8.0f, 1.2f);
    g.drawRoundedRectangle(dublerBox, 8.0f, 1.2f);

    // Medidor LED vertical morado al centro (-48 a 0 dB) + CLIP rojo
    if (!meterBounds.isEmpty())
    {
        auto m = meterBounds.toFloat();
        g.setColour(juce::Colour(0xff0b0b10));
        g.fillRoundedRectangle(m, 4.0f);
        g.setColour(highflow::ui::kBorderSubtle);
        g.drawRoundedRectangle(m, 4.0f, 1.0f);

        auto clipRect = m.removeFromTop(14.0f).reduced(3.0f, 3.0f);
        g.setColour(clipLedOn ? highflow::ui::kLedClipRed : juce::Colour(0xff331419));
        g.fillRoundedRectangle(clipRect, 2.0f);

        const int numLeds = 16;
        const float norm = juce::jlimit(0.0f, 1.0f, (meterDb + 48.0f) / 48.0f);
        const int activeLeds = static_cast<int>(std::round(norm * numLeds));
        auto ledsArea = m.reduced(4.0f, 4.0f);
        const float ledH = (ledsArea.getHeight() - (numLeds - 1) * 2.0f) / numLeds;

        for (int i = 0; i < numLeds; ++i)
        {
            const float y = ledsArea.getBottom() - (i + 1) * ledH - i * 2.0f;
            juce::Rectangle<float> ledRect(ledsArea.getX(), y, ledsArea.getWidth(), ledH);
            const bool lit = i < activeLeds;
            g.setColour(lit ? highflow::ui::kNeonPurpleGlow : juce::Colour(0xff201a29));
            g.fillRoundedRectangle(ledRect, 1.5f);
        }
    }

    // Pie de pagina
    g.setColour(highflow::ui::kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText("Designed & Developed by HIGHFLOW25",
               juce::Rectangle<float>(32.0f, bounds.getHeight() - 26.0f, bounds.getWidth() - 120.0f, 18.0f),
               juce::Justification::centredLeft);

    g.setColour(highflow::ui::kNeonPurpleGlow);
    g.drawText("v0.1.0",
               juce::Rectangle<float>(bounds.getWidth() - 96.0f, bounds.getHeight() - 26.0f, 64.0f, 18.0f),
               juce::Justification::centredRight);
}

void HighflowVoxCaracterEditor::resized()
{
    processor.setSavedEditorSize(getWidth(), getHeight());

    // Barra superior derecha: Presets, GUARDAR, A/B, POWER (sin solapar el titulo)
    const int topBarY = 16;
    powerButton.setBounds(getWidth() - 104, topBarY, 72, 28);
    abButton.setBounds(getWidth() - 166, topBarY, 54, 28);
    guardarPresetButton.setBounds(getWidth() - 246, topBarY, 72, 28);
    presetBox.setBounds(getWidth() - 404, topBarY, 150, 28);

    const int margin = 22;
    const int topY = 98;
    const int bottomY = getHeight() - 36;
    const int sectionH = bottomY - topY;
    const int centerW = 120;
    const int sideW = (getWidth() - margin * 2 - centerW - 24) / 2;

    // Seccion BRILLO (izquierda)
    auto brilloArea = juce::Rectangle<int>(margin, topY, sideW, sectionH).reduced(14);
    brilloOnButton.setBounds(brilloArea.removeFromTop(28).removeFromLeft(110));
    brilloArea.removeFromTop(10);

    auto brilloKnobs = brilloArea.removeFromTop(125);
    const int bKnobW = brilloKnobs.getWidth() / 3;
    auto b1 = brilloKnobs.removeFromLeft(bKnobW);
    brilloCantidadLabel.setBounds(b1.removeFromTop(18));
    brilloCantidadSlider.setBounds(b1);

    auto b2 = brilloKnobs.removeFromLeft(bKnobW);
    brilloFreqLabel.setBounds(b2.removeFromTop(18));
    brilloFreqSlider.setBounds(b2);

    brilloMixLabel.setBounds(brilloKnobs.removeFromTop(18));
    brilloMixSlider.setBounds(brilloKnobs);

    brilloArea.removeFromTop(12);
    auto charRow = brilloArea.removeFromTop(30);
    const int cw = charRow.getWidth() / 3;
    calidoButton.setBounds(charRow.removeFromLeft(cw).reduced(2, 0));
    brillanteButton.setBounds(charRow.removeFromLeft(cw).reduced(2, 0));
    consolaButton.setBounds(charRow.reduced(2, 0));

    brilloArea.removeFromTop(12);
    dinamicoButton.setBounds(brilloArea.removeFromTop(30).reduced(20, 0));

    // Columna central: SOLO EFECTO, Medidor LED, SALIDA
    auto centerArea = juce::Rectangle<int>(margin + sideW + 12, topY, centerW, sectionH).reduced(6);
    soloEfectoButton.setBounds(centerArea.removeFromTop(28));
    centerArea.removeFromTop(10);

    auto salidaArea = centerArea.removeFromBottom(110);
    salidaLabel.setBounds(salidaArea.removeFromTop(18));
    salidaSlider.setBounds(salidaArea);

    centerArea.removeFromBottom(10);
    meterBounds = centerArea.withSizeKeepingCentre(28, juce::jmax(90, centerArea.getHeight()));

    // Seccion DUBLER (derecha)
    auto dublerArea = juce::Rectangle<int>(margin + sideW + centerW + 24, topY, sideW, sectionH).reduced(14);
    dobleOnButton.setBounds(dublerArea.removeFromTop(28).removeFromLeft(110));
    dublerArea.removeFromTop(10);

    auto dublerRow1 = dublerArea.removeFromTop(115);
    const int dKnobW = dublerRow1.getWidth() / 2;
    auto d1 = dublerRow1.removeFromLeft(dKnobW);
    dobleGrosorLabel.setBounds(d1.removeFromTop(18));
    dobleGrosorSlider.setBounds(d1);

    dobleAnchoLabel.setBounds(dublerRow1.removeFromTop(18));
    dobleAnchoSlider.setBounds(dublerRow1);

    dublerArea.removeFromTop(8);
    auto dublerRow2 = dublerArea.removeFromTop(115);
    auto d3 = dublerRow2.removeFromLeft(dKnobW);
    dobleMetalLabel.setBounds(d3.removeFromTop(18));
    dobleMetalSlider.setBounds(d3);

    dobleMixLabel.setBounds(dublerRow2.removeFromTop(18));
    dobleMixSlider.setBounds(dublerRow2);

    dublerArea.removeFromTop(10);
    monoSeguroButton.setBounds(dublerArea.removeFromTop(30).reduced(20, 0));
}