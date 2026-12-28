#include "PluginEditor.h"

namespace
{
class Vox73LookAndFeel : public juce::LookAndFeel_V4
{
public:
    Vox73LookAndFeel()
    {
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff14141c));
        setColour(juce::ComboBox::textColourId, juce::Colours::white);
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff7b2cbf));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff12121a));
        setColour(juce::PopupMenu::textColourId, juce::Colours::white);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff9d4edd).withAlpha(0.4f));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override
    {
        const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(6.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Marquitas alrededor
        const int numTicks = 15;
        const float tickOuter = radius;
        const float tickInner = radius - 4.0f;
        for (int i = 0; i < numTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const bool active = t <= sliderPosProportional;
            g.setColour(active ? juce::Colour(0xffc77dff) : juce::Colour(0xff3b3b4a));
            const float x1 = centre.x + std::sin(a) * tickInner;
            const float y1 = centre.y - std::cos(a) * tickInner;
            const float x2 = centre.x + std::sin(a) * tickOuter;
            const float y2 = centre.y - std::cos(a) * tickOuter;
            g.drawLine(x1, y1, x2, y2, 1.3f);
        }

        const float arcR = radius - 7.0f;

        // Pista de fondo del arco
        juce::Path track;
        track.addCentredArc(centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff23232e));
        g.strokePath(track, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Arco morado de valor
        if (sliderPosProportional > 0.001f)
        {
            juce::Path activeArc;
            activeArc.addCentredArc(centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(juce::Colour(0xff9d4edd).withAlpha(0.35f));
            g.strokePath(activeArc, juce::PathStrokeType(5.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xffc77dff));
            g.strokePath(activeArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Sombra de la perilla
        const float knobR = arcR - 5.0f;
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillEllipse(centre.x - knobR + 1.5f, centre.y - knobR + 3.0f, knobR * 2.0f, knobR * 2.0f);

        // Cuerpo metalico gris con relieve
        juce::ColourGradient knobGrad(juce::Colour(0xff525260), centre.x - knobR * 0.4f, centre.y - knobR * 0.7f,
                                      juce::Colour(0xff1b1b22), centre.x + knobR * 0.4f, centre.y + knobR * 0.8f, false);
        g.setGradientFill(knobGrad);
        g.fillEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

        // Bisel superior
        g.setColour(juce::Colour(0xff767687).withAlpha(0.6f));
        g.drawEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f, 1.2f);

        // Linea indicadora blanca
        juce::Path pointer;
        const float pLen = knobR * 0.78f;
        pointer.addRoundedRectangle(-1.3f, -pLen, 2.6f, pLen * 0.58f, 1.2f);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
        g.setColour(juce::Colours::white);
        g.fillPath(pointer);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour&, bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool toggled = button.getToggleState();

        auto base = toggled ? juce::Colour(0xff5a189a).withAlpha(0.65f) : juce::Colour(0xff181820);
        if (shouldDrawButtonAsDown)
            base = base.brighter(0.18f);
        else if (shouldDrawButtonAsHighlighted)
            base = base.brighter(0.10f);

        g.setColour(base);
        g.fillRoundedRectangle(bounds, 4.0f);

        g.setColour(toggled ? juce::Colour(0xffc77dff) : juce::Colour(0xff383848));
        g.drawRoundedRectangle(bounds, 4.0f, toggled ? 1.4f : 1.0f);
    }
};

Vox73LookAndFeel& getVox73LookAndFeel()
{
    static Vox73LookAndFeel instance;
    return instance;
}
} // namespace

HighflowVoxCaracterEditor::HighflowVoxCaracterEditor(HighflowVoxCaracterProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&getVox73LookAndFeel());

    auto& apvts = processor.getAPVTS();

    // Globales
    powerButton.setButtonText("BYPASS");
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

    // Seccion BRILLO EXCITER
    brilloOnButton.setButtonText("ON");
    brilloOnButton.setClickingTogglesState(true);
    addAndMakeVisible(brilloOnButton);
    brilloOnAtt = std::make_unique<ButtonAttachment>(apvts, "brillo_on", brilloOnButton);

    configureKnob(brilloCantidadSlider, brilloCantidadLabel, "DRIVE", " %");
    brilloCantidadAtt = std::make_unique<SliderAttachment>(apvts, "brillo_cantidad", brilloCantidadSlider);

    configureKnob(brilloFreqSlider, brilloFreqLabel, "FREC", " Hz");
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

    dinamicoButton.setButtonText("AIR / DIN");
    dinamicoButton.setClickingTogglesState(true);
    addAndMakeVisible(dinamicoButton);
    dinamicoAtt = std::make_unique<ButtonAttachment>(apvts, "brillo_dinamico", dinamicoButton);

    // Seccion DUBLER
    dobleOnButton.setButtonText("ON");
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
    setResizeLimits(840, 480, 1440, 880);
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
    slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffd8b4fe));
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colours::white);
    label.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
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

    // Fondo negro cepillado tipo metal
    juce::ColourGradient bgGrad(juce::Colour(0xff18181f), 0.0f, 0.0f,
                                juce::Colour(0xff0b0b0f), 0.0f, bounds.getHeight(), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // Lineas horizontales finas de metal cepillado
    for (int y = 0; y < getHeight(); y += 2)
    {
        const float alpha = (y % 4 == 0) ? 0.035f : 0.015f;
        g.setColour(juce::Colours::white.withAlpha(alpha));
        g.drawHorizontalLine(y, 0.0f, bounds.getWidth());
    }

    g.setColour(juce::Colour(0xff2c2c38));
    g.drawRect(bounds.reduced(1.0f), 1.5f);

    // Tornillos en las 4 esquinas
    highflow::ui::drawCornerScrew(g, 16.0f, 16.0f);
    highflow::ui::drawCornerScrew(g, bounds.getWidth() - 16.0f, 16.0f);
    highflow::ui::drawCornerScrew(g, 16.0f, bounds.getHeight() - 16.0f);
    highflow::ui::drawCornerScrew(g, bounds.getWidth() - 16.0f, bounds.getHeight() - 16.0f);

    // Marca HIGHFLOW25 arriba izquierda
    highflow::ui::drawHighflowBrand(g, { 34.0f, 12.0f, 190.0f, 28.0f });

    // Titulo grande VOX CARACTER estilo VOX-73
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(25.0f, juce::Font::bold)));
    g.drawText("VOX CARACTER", juce::Rectangle<float>(34.0f, 38.0f, 340.0f, 28.0f),
               juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xffc77dff));
    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.drawText("EXCITADOR DE ARMONICOS + DUBLER",
               juce::Rectangle<float>(34.0f, 65.0f, 340.0f, 15.0f),
               juce::Justification::centredLeft);

    const int margin = 22;
    const int topY = 98;
    const int bottomY = getHeight() - 36;
    const int sectionH = bottomY - topY;
    const int centerW = 148;
    const int sideW = (getWidth() - margin * 2 - centerW - 24) / 2;

    auto drawSectionBox = [&](juce::Rectangle<float> box, const juce::String& title)
    {
        g.setColour(juce::Colour(0xff121218).withAlpha(0.92f));
        g.fillRoundedRectangle(box, 8.0f);

        // Glow + borde morado neon brillante
        g.setColour(juce::Colour(0xff9d4edd).withAlpha(0.28f));
        g.drawRoundedRectangle(box.expanded(1.0f), 9.0f, 2.5f);
        g.setColour(juce::Colour(0xffb5179e).interpolatedWith(juce::Colour(0xff9d4edd), 0.65f));
        g.drawRoundedRectangle(box, 8.0f, 1.4f);

        // Titulo montado sobre el borde superior
        const float titleW = 176.0f;
        juce::Rectangle<float> titleRect(box.getCentreX() - titleW * 0.5f, box.getY() - 10.0f, titleW, 20.0f);
        g.setColour(juce::Colour(0xff131319));
        g.fillRoundedRectangle(titleRect, 4.0f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
        g.drawText(title, titleRect, juce::Justification::centred);
    };

    juce::Rectangle<float> brilloBox(static_cast<float>(margin), static_cast<float>(topY),
                                     static_cast<float>(sideW), static_cast<float>(sectionH));
    juce::Rectangle<float> dublerBox(static_cast<float>(margin + sideW + centerW + 24), static_cast<float>(topY),
                                     static_cast<float>(sideW), static_cast<float>(sectionH));

    drawSectionBox(brilloBox, juce::String::fromUTF8("\xe2\x80\xa2 BRILLO EXCITER \xe2\x80\xa2"));
    drawSectionBox(dublerBox, juce::String::fromUTF8("\xe2\x80\xa2 DUBLER \xe2\x80\xa2"));

    // Medidor de salida con segmentos verde, amarillo y rojo
    if (!meterBounds.isEmpty())
    {
        auto m = meterBounds.toFloat();
        g.setColour(juce::Colour(0xff0a0a0e));
        g.fillRoundedRectangle(m, 4.0f);
        g.setColour(juce::Colour(0xff2d2d3a));
        g.drawRoundedRectangle(m, 4.0f, 1.0f);

        auto clipRect = m.removeFromTop(14.0f).reduced(3.0f, 3.0f);
        g.setColour(clipLedOn ? juce::Colour(0xffff2e4c) : juce::Colour(0xff331419));
        g.fillRoundedRectangle(clipRect, 2.0f);

        const int numLeds = 18;
        const float norm = juce::jlimit(0.0f, 1.0f, (meterDb + 48.0f) / 48.0f);
        const int activeLeds = static_cast<int>(std::round(norm * numLeds));
        auto ledsArea = m.reduced(4.0f, 4.0f);
        const float ledH = (ledsArea.getHeight() - (numLeds - 1) * 2.0f) / numLeds;

        for (int i = 0; i < numLeds; ++i)
        {
            const float y = ledsArea.getBottom() - (i + 1) * ledH - i * 2.0f;
            juce::Rectangle<float> ledRect(ledsArea.getX(), y, ledsArea.getWidth(), ledH);
            const bool lit = i < activeLeds;

            juce::Colour segCol = juce::Colour(0xff2bd965); // Verde
            if (i >= 14)
                segCol = juce::Colour(0xffff3b4e);          // Rojo
            else if (i >= 10)
                segCol = juce::Colour(0xffffd166);          // Amarillo

            g.setColour(lit ? segCol : segCol.withAlpha(0.14f));
            g.fillRoundedRectangle(ledRect, 1.5f);
        }
    }

    // Pie de pagina
    g.setColour(juce::Colour(0xff9a9aad));
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText("Designed & Developed by HIGHFLOW25",
               juce::Rectangle<float>(32.0f, bounds.getHeight() - 26.0f, bounds.getWidth() - 120.0f, 18.0f),
               juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xffc77dff));
    g.drawText("v0.1.0",
               juce::Rectangle<float>(bounds.getWidth() - 96.0f, bounds.getHeight() - 26.0f, 64.0f, 18.0f),
               juce::Justification::centredRight);
}

void HighflowVoxCaracterEditor::resized()
{
    processor.setSavedEditorSize(getWidth(), getHeight());

    // Barra superior derecha: Presets, GUARDAR, A/B, BYPASS
    const int topBarY = 16;
    powerButton.setBounds(getWidth() - 104, topBarY, 72, 26);
    abButton.setBounds(getWidth() - 166, topBarY, 54, 26);
    guardarPresetButton.setBounds(getWidth() - 246, topBarY, 72, 26);
    presetBox.setBounds(getWidth() - 404, topBarY, 150, 26);

    const int margin = 22;
    const int topY = 98;
    const int bottomY = getHeight() - 36;
    const int sectionH = bottomY - topY;
    const int centerW = 148;
    const int sideW = (getWidth() - margin * 2 - centerW - 24) / 2;

    // Izquierda: BRILLO EXCITER (botoncito ON en la esquina superior derecha de la caja)
    auto brilloArea = juce::Rectangle<int>(margin, topY, sideW, sectionH).reduced(14);
    brilloOnButton.setBounds(margin + sideW - 52, topY + 10, 40, 20);
    brilloArea.removeFromTop(22);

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

    brilloArea.removeFromTop(10);
    auto charRow = brilloArea.removeFromTop(26);
    const int cw = charRow.getWidth() / 3;
    calidoButton.setBounds(charRow.removeFromLeft(cw).reduced(2, 0));
    brillanteButton.setBounds(charRow.removeFromLeft(cw).reduced(2, 0));
    consolaButton.setBounds(charRow.reduced(2, 0));

    brilloArea.removeFromTop(10);
    dinamicoButton.setBounds(brilloArea.removeFromTop(24).reduced(36, 0));

    // Centro: SOLO EFECTO, perilla grande SALIDA y medidor
    auto centerArea = juce::Rectangle<int>(margin + sideW + 12, topY, centerW, sectionH).reduced(6);
    soloEfectoButton.setBounds(centerArea.removeFromTop(24));
    centerArea.removeFromTop(8);

    auto salidaArea = centerArea.removeFromBottom(128);
    salidaLabel.setBounds(salidaArea.removeFromTop(18));
    salidaSlider.setBounds(salidaArea);

    centerArea.removeFromBottom(8);
    meterBounds = centerArea.withSizeKeepingCentre(28, juce::jmax(90, centerArea.getHeight()));

    // Derecha: DUBLER (botoncito ON en la esquina superior derecha de la caja)
    auto dublerArea = juce::Rectangle<int>(margin + sideW + centerW + 24, topY, sideW, sectionH).reduced(14);
    dobleOnButton.setBounds(margin + sideW + centerW + 24 + sideW - 52, topY + 10, 40, 20);
    dublerArea.removeFromTop(22);

    auto dublerRow1 = dublerArea.removeFromTop(110);
    const int dKnobW = dublerRow1.getWidth() / 2;
    auto d1 = dublerRow1.removeFromLeft(dKnobW);
    dobleGrosorLabel.setBounds(d1.removeFromTop(18));
    dobleGrosorSlider.setBounds(d1);

    dobleAnchoLabel.setBounds(dublerRow1.removeFromTop(18));
    dobleAnchoSlider.setBounds(dublerRow1);

    dublerArea.removeFromTop(6);
    auto dublerRow2 = dublerArea.removeFromTop(110);
    auto d3 = dublerRow2.removeFromLeft(dKnobW);
    dobleMetalLabel.setBounds(d3.removeFromTop(18));
    dobleMetalSlider.setBounds(d3);

    dobleMixLabel.setBounds(dublerRow2.removeFromTop(18));
    dobleMixSlider.setBounds(dublerRow2);

    dublerArea.removeFromTop(6);
    monoSeguroButton.setBounds(dublerArea.removeFromTop(24).reduced(36, 0));
}