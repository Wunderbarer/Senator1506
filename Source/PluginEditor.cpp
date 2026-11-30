// Senator 1506 - CSSynth
// (c) by Christian Saak
#include "PluginEditor.h"

using namespace senator;

//==============================================================================
NeonKnob::NeonKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& name,
                    juce::Colour colour)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    slider.setColour (juce::Slider::rotarySliderFillColourId, colour);
    slider.setColour (juce::Slider::textBoxTextColourId, Neon::dimText);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    addAndMakeVisible (slider);

    label.setText (name.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    label.setColour (juce::Label::textColourId, Neon::text);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
}

void NeonKnob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

//==============================================================================
void SyllableStrip::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff05050c));
    g.fillRoundedRectangle (area, 6.0f);
    g.setColour (Neon::panelEdge);
    g.drawRoundedRectangle (area.reduced (0.5f), 6.0f, 1.0f);

    chips.clear();
    const RenderedSet* set = proc.getNewestSet();
    if (set == nullptr)
    {
        g.setColour (Neon::dimText);
        g.setFont (juce::Font (juce::FontOptions (14.0f)));
        g.drawText (proc.isRendering() ? "Rendere ..." : juce::String::fromUTF8 ("Noch kein Text gerendert – Text eingeben und RENDERN drücken"),
                    getLocalBounds(), juce::Justification::centred);
        return;
    }

    const int mode = (int) proc.apvts.getRawParameterValue ("mode")->load();
    const int cur = proc.getCursor();
    const int played = proc.getLastPlayed();

    struct Item { juce::String text; juce::String note; bool next; bool lastHit; bool wordStart; int index; };
    std::vector<Item> items;
    if (mode == 0)
    {
        for (int i = 0; i < (int) set->syllables.size(); ++i)
        {
            const auto ref = set->syllables[(size_t) i];
            const auto& seg = set->words[(size_t) ref.word].segments[(size_t) ref.seg];
            items.push_back ({ juce::String::fromUTF8 (seg.label.c_str()), {}, i == cur % juce::jmax (1, (int) set->syllables.size()),
                               i == played, ref.seg == 0, i });
        }
    }
    else if (mode == 1)
    {
        items.push_back ({ juce::String::fromUTF8 (set->text.c_str()), "jede Taste", false, played >= 0, true, 0 });
    }
    else
    {
        for (int i = 0; i < (int) set->wordLabels.size(); ++i)
            items.push_back ({ juce::String::fromUTF8 (set->wordLabels[(size_t) i].c_str()),
                               SenatorAudioProcessor::midiNoteName (48 + i), false, i == played, true, i });
    }

    juce::Font font (juce::FontOptions (15.0f, juce::Font::bold));
    juce::Font small (juce::FontOptions (10.0f));
    const float h = 26.0f;
    const float y = area.getCentreY() - h * 0.5f + (mode == 2 ? 6.0f : 0.0f);

    // Breiten berechnen und so verschieben, dass die aktuelle Silbe sichtbar ist
    std::vector<float> widths;
    float total = 0;
    for (auto& it : items)
    {
        const float w = juce::jmin (area.getWidth() - 20.0f,
                                    juce::GlyphArrangement::getStringWidth (font, it.text) + 18.0f);
        widths.push_back (w);
        total += w + (it.wordStart ? 10.0f : 3.0f);
    }
    float offset = 10.0f;
    int focus = -1;
    for (size_t i = 0; i < items.size(); ++i) if (items[i].next || items[i].lastHit) { focus = (int) i; if (items[i].next) break; }
    if (total > area.getWidth() - 20.0f && focus >= 0)
    {
        float before = 0;
        for (int i = 0; i < focus; ++i) before += widths[(size_t) i] + (items[(size_t) i].wordStart ? 10.0f : 3.0f);
        offset = juce::jlimit (area.getWidth() - 10.0f - total, 10.0f, area.getWidth() * 0.4f - before);
    }

    float x = offset;
    for (size_t i = 0; i < items.size(); ++i)
    {
        const auto& it = items[i];
        if (i > 0) x += it.wordStart ? 10.0f : 3.0f;
        juce::Rectangle<float> r (x, y, widths[i], h);
        x += widths[i];
        if (r.getRight() < 0 || r.getX() > area.getRight()) continue;

        juce::Colour c = it.next ? Neon::magenta : (it.lastHit ? Neon::cyan : Neon::violet.withMultipliedBrightness (0.55f));
        if (it.next || it.lastHit)
        {
            g.setColour (c.withAlpha (0.18f));
            g.fillRoundedRectangle (r.expanded (3.0f), 7.0f);
        }
        g.setColour (c.withAlpha (it.next || it.lastHit ? 0.38f : 0.16f));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (c);
        g.drawRoundedRectangle (r, 5.0f, it.next ? 1.8f : 1.0f);
        g.setColour (it.next || it.lastHit ? juce::Colours::white : Neon::text);
        g.setFont (font);
        g.drawFittedText (it.text, r.toNearestInt().reduced (4, 0), juce::Justification::centred, 1);
        if (it.note.isNotEmpty())
        {
            g.setFont (small);
            g.setColour (Neon::dimText);
            g.drawText (it.note, r.translated (0, -16.0f).withHeight (14.0f), juce::Justification::centred);
        }
        chips.push_back ({ r, it.index });
    }
}

void SyllableStrip::mouseDown (const juce::MouseEvent& e)
{
    const int mode = (int) proc.apvts.getRawParameterValue ("mode")->load();
    if (mode != 0) return;
    for (auto& c : chips)
        if (c.r.contains (e.position)) { proc.setCursor (c.index); repaint(); return; }
}

//==============================================================================
SenatorAudioProcessorEditor::SenatorAudioProcessorEditor (SenatorAudioProcessor& p)
    : juce::AudioProcessorEditor (p), proc (p), strip (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    auto& st = proc.apvts;

    // Text
    textEditor.setMultiLine (true, true);
    textEditor.setReturnKeyStartsNewLine (false);
    textEditor.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 17.0f, juce::Font::plain)));
    textEditor.setText (proc.getText(), false);
    textEditor.setTextToShowWhenEmpty (juce::String::fromUTF8 ("Text eingeben (Deutsch oder Englisch) … '|' trennt Silben manuell, z. B. Se|na|tor"),
                                       Neon::dimText);
    textEditor.onTextChange = [this] { proc.setText (textEditor.getText()); };
    textEditor.onReturnKey = [this] { proc.startRender(); };
    addAndMakeVisible (textEditor);

    voiceBox.onChange = [this]
    {
        const int idx = voiceBox.getSelectedItemIndex();
        const auto& v = proc.voiceLibrary.getVoices();
        if (idx >= 0 && idx < (int) v.size()) proc.setVoiceId (v[(size_t) idx].id);
        refreshSpeakers();
    };
    addAndMakeVisible (voiceBox);
    speakerBox.onChange = [this] { proc.setSpeakerId (juce::jmax (0, speakerBox.getSelectedItemIndex())); };
    addAndMakeVisible (speakerBox);

    renderButton.setColour (juce::TextButton::buttonOnColourId, Neon::magenta);
    renderButton.setToggleState (true, juce::dontSendNotification);
    renderButton.setClickingTogglesState (false);
    renderButton.onClick = [this] { proc.setText (textEditor.getText()); proc.startRender(); };
    addAndMakeVisible (renderButton);

    rescanButton.setColour (juce::TextButton::buttonOnColourId, Neon::violet);
    rescanButton.onClick = [this] { proc.rescanVoices(); refreshVoices(); };
    addAndMakeVisible (rescanButton);

    statusLabel.setFont (juce::Font (juce::FontOptions (13.0f)));
    statusLabel.setMinimumHorizontalScale (0.7f);
    statusLabel.setColour (juce::Label::textColourId, Neon::dimText);
    addAndMakeVisible (statusLabel);

    ttsKnobs.push_back (std::make_unique<NeonKnob> (st, "ttsSpeed", "Sprechtempo", Neon::cyan));
    ttsKnobs.push_back (std::make_unique<NeonKnob> (st, "ttsExpr", "Ausdruck", Neon::cyan));
    for (auto& k : ttsKnobs) addAndMakeVisible (*k);

    // Spiel-Bereich
    for (int i = 0; i < 3; ++i)
    {
        modeButtons[i].setColour (juce::TextButton::buttonOnColourId, Neon::cyan);
        modeButtons[i].setClickingTogglesState (false);
        modeButtons[i].onClick = [this, i]
        {
            auto* prm = proc.apvts.getParameter ("mode");
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
            prm->endChangeGesture();
        };
        addAndMakeVisible (modeButtons[i]);
    }
    for (int i = 0; i < 2; ++i)
    {
        engineButtons[i].setColour (juce::TextButton::buttonOnColourId, i == 0 ? Neon::green : Neon::amber);
        engineButtons[i].setClickingTogglesState (false);
        engineButtons[i].onClick = [this, i]
        {
            auto* prm = proc.apvts.getParameter ("engine");
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
            prm->endChangeGesture();
        };
        addAndMakeVisible (engineButtons[i]);
    }

    singSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    singSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    singAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, "sing", singSlider);
    addAndMakeVisible (singSlider);
    singTitle.setText (juce::String::fromUTF8 ("SPRECHEN  ◄►  SINGEN"), juce::dontSendNotification);
    singTitle.setJustificationType (juce::Justification::centred);
    singTitle.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    addAndMakeVisible (singTitle);
    singLeft.setText (juce::String::fromUTF8 ("natürliche Melodie"), juce::dontSendNotification);
    singRight.setText ("exakt auf der Note", juce::dontSendNotification);
    singRight.setJustificationType (juce::Justification::centredRight);
    for (auto* l : { &singLeft, &singRight })
    {
        l->setFont (juce::Font (juce::FontOptions (11.0f)));
        l->setColour (juce::Label::textColourId, Neon::dimText);
        addAndMakeVisible (*l);
    }

    legatoButton.setColour (juce::ToggleButton::tickColourId, Neon::cyan);
    oneShotButton.setColour (juce::ToggleButton::tickColourId, Neon::cyan);
    legatoAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, "legato", legatoButton);
    oneShotAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, "oneShot", oneShotButton);
    addAndMakeVisible (legatoButton);
    addAndMakeVisible (oneShotButton);

    infoLabel.setFont (juce::Font (juce::FontOptions (12.0f)));
    infoLabel.setColour (juce::Label::textColourId, Neon::text);
    infoLabel.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (infoLabel);

    // Regler
    auto vk = [&] (const char* id, const char* name) { voiceKnobs.push_back (std::make_unique<NeonKnob> (st, id, juce::String::fromUTF8 (name), Neon::cyan)); };
    vk ("formant", "Formant"); vk ("transpose", "Transpose"); vk ("tempo", "Tempo"); vk ("glide", "Glide");
    vk ("attack", "Attack"); vk ("release", "Release"); vk ("velSens", "Velocity");
    auto ek = [&] (const char* id, const char* name) { exprKnobs.push_back (std::make_unique<NeonKnob> (st, id, juce::String::fromUTF8 (name), Neon::magenta)); };
    ek ("vibDepth", "Vibrato"); ek ("vibRate", "Vib Rate"); ek ("vibDelay", "Vib Delay"); ek ("drift", "Drift");
    ek ("scoop", "Ansatz"); ek ("breath", "Hauch"); ek ("choir", "Chor");
    auto fk = [&] (const char* id, const char* name) { fxKnobs.push_back (std::make_unique<NeonKnob> (st, id, juce::String::fromUTF8 (name), Neon::violet)); };
    fk ("glanz", "Glanz"); fk ("chorusMix", "Chorus"); fk ("chorusRate", "Ch Rate"); fk ("delayMix", "Delay");
    fk ("delayTime", "Zeit"); fk ("delayFb", "Feedback"); fk ("reverbMix", "Reverb"); fk ("reverbSize", "Raum");
    fk ("volume", "Volume");
    for (auto* group : { &voiceKnobs, &exprKnobs, &fxKnobs })
        for (auto& k : *group) addAndMakeVisible (*k);

    delaySyncButton.setColour (juce::ToggleButton::tickColourId, Neon::violet.brighter (0.4f));
    syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, "delaySync", delaySyncButton);
    addAndMakeVisible (delaySyncButton);
    delayDivBox.addItemList ({ "1/4", "1/8", "1/8.", "1/16", "1/4.", "1/8T", "1/2" }, 1);
    divAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, "delayDiv", delayDivBox);
    addAndMakeVisible (delayDivBox);

    addAndMakeVisible (strip);

    keyboard.setAvailableRange (24, 96);
    keyboard.setLowestVisibleKey (24);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xff1d1d2e));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff050508));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff0a0a12));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, Neon::magenta.withAlpha (0.7f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, Neon::cyan.withAlpha (0.25f));
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId, Neon::dimText);
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, Neon::panel);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, Neon::cyan);
    keyboard.setOctaveForMiddleC (3);
    addAndMakeVisible (keyboard);

    keyswitchLabel.setFont (juce::Font (juce::FontOptions (11.5f)));
    keyswitchLabel.setColour (juce::Label::textColourId, Neon::dimText);
    addAndMakeVisible (keyswitchLabel);

    refreshVoices();
    setSize (1200, 830);
    startTimerHz (30);
}

SenatorAudioProcessorEditor::~SenatorAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SenatorAudioProcessorEditor::refreshVoices()
{
    voiceBox.clear (juce::dontSendNotification);
    const auto& v = proc.voiceLibrary.getVoices();
    for (size_t i = 0; i < v.size(); ++i) voiceBox.addItem (v[i].displayName, (int) i + 1);
    if (v.empty())
    {
        voiceBox.setTextWhenNothingSelected ("Keine Stimmen installiert");
        voiceBox.setSelectedId (0, juce::dontSendNotification);
    }
    else
    {
        const int idx = juce::jmax (0, proc.voiceLibrary.indexOf (proc.getVoiceId()));
        voiceBox.setSelectedItemIndex (idx, juce::dontSendNotification);
        proc.setVoiceId (v[(size_t) idx].id);
    }
    refreshSpeakers();
}

void SenatorAudioProcessorEditor::refreshSpeakers()
{
    speakerBox.clear (juce::dontSendNotification);
    const auto* v = proc.voiceLibrary.findById (proc.getVoiceId());
    if (v != nullptr && v->speakers.size() > 1)
    {
        for (int i = 0; i < v->speakers.size(); ++i)
            speakerBox.addItem (v->speakers[i].substring (0, 1).toUpperCase() + v->speakers[i].substring (1), i + 1);
        speakerBox.setSelectedItemIndex (juce::jlimit (0, v->speakers.size() - 1, proc.getSpeakerId()), juce::dontSendNotification);
        speakerBox.setEnabled (true);
    }
    else
    {
        speakerBox.setTextWhenNothingSelected ("Standard");
        speakerBox.setEnabled (false);
    }
}

void SenatorAudioProcessorEditor::timerCallback()
{
    // Status
    juce::Colour led = Neon::green;
    juce::String status = proc.getRenderStatus();
    if (proc.isRendering()) { led = Neon::amber; }
    else if (proc.renderFailed()) { led = Neon::red; }
    if (proc.voiceLibrary.getVoices().empty())
    {
        status = juce::String::fromUTF8 ("Keine Stimmen/Piper gefunden – Installer ausführen und 'Stimmen neu laden' klicken");
        led = Neon::red;
    }
    if (statusLabel.getText() != status) statusLabel.setText (status, juce::dontSendNotification);
    statusLabel.setColour (juce::Label::textColourId, led);

    if (++blinkCounter >= 10) { blinkCounter = 0; blink = ! blink; repaint (getLocalBounds().removeFromTop (70)); }

    // Modus-/Engine-Tasten
    const int mode = (int) proc.apvts.getRawParameterValue ("mode")->load();
    const int engine = (int) proc.apvts.getRawParameterValue ("engine")->load();
    for (int i = 0; i < 3; ++i) modeButtons[i].setToggleState (i == mode, juce::dontSendNotification);
    for (int i = 0; i < 2; ++i) engineButtons[i].setToggleState (i == engine, juce::dontSendNotification);

    // Info
    const RenderedSet* set = proc.getNewestSet();
    juce::String info;
    if (set != nullptr)
    {
        const auto nat = SenatorAudioProcessor::midiNoteName (juce::roundToInt (set->naturalMidi));
        if (mode == 0)
            info << juce::String::fromUTF8 ("Natürliche Taste: ") << nat << juce::String::fromUTF8 ("  ·  jede Taste = nächste Silbe\n")
                 << juce::String::fromUTF8 ("Akkorde singen dieselbe Silbe  ·  Host-Play startet von vorn");
        else if (mode == 1)
            info << juce::String::fromUTF8 ("Natürliche Taste: ") << nat << juce::String::fromUTF8 ("  ·  jede Taste spricht den Text\n")
                 << juce::String::fromUTF8 ("Tonhöhe folgt der Taste  ·  One-Shot = bis zum Ende sprechen");
        else
            info << juce::String::fromUTF8 ("Wörter liegen auf C2 bis ")
                 << SenatorAudioProcessor::midiNoteName (48 + (int) set->wordLabels.size() - 1)
                 << " (" << (int) set->wordLabels.size() << juce::String::fromUTF8 (" Wörter)\n")
                 << juce::String::fromUTF8 ("jedes Wort klingt in seiner natürlichen Tonhöhe");
    }
    if (infoLabel.getText() != info) infoLabel.setText (info, juce::dontSendNotification);

    const juce::String ks = mode == 0
        ? juce::String::fromUTF8 ("Keyswitches: C0 = zum Anfang   D0 = Silbe zurück   E0 = Silbe vor   F0 = nächstes Wort   (C3 = MIDI 60)   |   Modwheel = Vibrato   Pitchbend = ±2 Halbtöne")
        : juce::String::fromUTF8 ("Modwheel = Vibrato   Pitchbend = ±2 Halbtöne   Sustain-Pedal wird unterstützt   (C3 = MIDI 60)");
    if (keyswitchLabel.getText() != ks) keyswitchLabel.setText (ks, juce::dontSendNotification);

    // Text nach Laden eines Projekts/Presets aktualisieren
    if (! textEditor.hasKeyboardFocus (true) && textEditor.getText() != proc.getText())
        textEditor.setText (proc.getText(), false);

    const int gen = proc.getSetGeneration();
    const int cur = proc.getCursor();
    const int pl = proc.getLastPlayed();
    if (gen != lastGeneration || cur != lastCursor || pl != lastPlayed || mode != lastMode)
    {
        lastGeneration = gen; lastCursor = cur; lastPlayed = pl; lastMode = mode;
        strip.repaint();
    }
}

void SenatorAudioProcessorEditor::drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, juce::Colour c)
{
    auto rf = r.toFloat();
    g.setColour (Neon::panel);
    g.fillRoundedRectangle (rf, 8.0f);
    g.setColour (Neon::panelEdge);
    g.drawRoundedRectangle (rf.reduced (0.5f), 8.0f, 1.0f);
    // Neon-Kante oben
    g.setColour (c.withAlpha (0.8f));
    g.fillRoundedRectangle (rf.withHeight (2.0f).reduced (14.0f, 0.0f), 1.0f);
    g.setColour (c);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText (title, r.reduced (12, 6).removeFromTop (14), juce::Justification::topLeft);
}

void SenatorAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Hintergrund mit leichtem Raster
    juce::ColourGradient bg (juce::Colour (0xff0d0b1c), 0, 0, juce::Colour (0xff06060c), 0, (float) getHeight(), false);
    g.setGradientFill (bg);
    g.fillAll();
    g.setColour (Neon::violet.withAlpha (0.05f));
    for (int x = 0; x < getWidth(); x += 24) g.drawVerticalLine (x, 70.0f, (float) getHeight());
    for (int y = 70; y < getHeight(); y += 24) g.drawHorizontalLine (y, 0.0f, (float) getWidth());

    // Kopfzeile
    auto head = getLocalBounds().removeFromTop (70);
    g.setColour (juce::Colour (0xff07070e));
    g.fillRect (head);
    juce::ColourGradient line (Neon::cyan, 0, 0, Neon::magenta, (float) getWidth(), 0, false);
    g.setGradientFill (line);
    g.fillRect (0, 68, getWidth(), 2);

    // Logo mit Glow
    const juce::String logo ("SENATOR");
    juce::Font logoFont (juce::FontOptions (44.0f, juce::Font::bold));
    logoFont.setExtraKerningFactor (0.18f);
    g.setFont (logoFont);
    auto logoArea = juce::Rectangle<int> (22, 2, 360, 48);
    for (int i = 4; i >= 1; --i)
    {
        g.setColour (Neon::magenta.withAlpha (0.07f));
        g.drawText (logo, logoArea.translated (0, i).expanded (i, 0), juce::Justification::centredLeft);
        g.drawText (logo, logoArea.translated (0, -i), juce::Justification::centredLeft);
    }
    juce::GlyphArrangement ga;
    ga.addLineOfText (logoFont, logo, 22.0f, 40.0f);
    juce::Path p;
    ga.createPath (p);
    juce::ColourGradient lg (Neon::magenta, 22, 0, Neon::cyan, 330, 0, false);
    g.setGradientFill (lg);
    g.fillPath (p);

    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.setColour (Neon::dimText);
    g.drawText (juce::CharPointer_UTF8 ("\xc2\xa9 by Christian Saak"), 24, 48, 300, 16, juce::Justification::centredLeft);

    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.setColour (Neon::text);
    g.drawText ("CSSynth", getWidth() - 330, 12, 300, 18, juce::Justification::centredRight);
    g.setColour (Neon::cyan);
    g.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    g.drawText ("MODELL 1506", getWidth() - 330, 30, 300, 26, juce::Justification::centredRight);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.setColour (Neon::dimText);
    g.drawText ("NEURAL VOICE SYNTHESIZER", getWidth() - 640, 30, 280, 26, juce::Justification::centredRight);

    // Status-LED
    const bool busy = proc.isRendering();
    juce::Colour led = busy ? (blink ? Neon::amber : Neon::amber.darker (0.8f))
                            : (proc.renderFailed() || proc.voiceLibrary.getVoices().empty() ? Neon::red : Neon::green);
    g.setColour (led.withAlpha (0.25f));
    g.fillEllipse ((float) getWidth() - 660.0f - 8.0f, 33.0f, 20.0f, 20.0f);
    g.setColour (led);
    g.fillEllipse ((float) getWidth() - 660.0f - 3.0f, 38.0f, 10.0f, 10.0f);

    drawPanel (g, textPanel, "TEXT & STIMME", Neon::cyan);
    drawPanel (g, playPanel, "SPIELWEISE", Neon::magenta);
    drawPanel (g, voicePanel, "STIMME", Neon::cyan);
    drawPanel (g, exprPanel, "AUSDRUCK - MENSCHLICHKEIT", Neon::magenta);
    drawPanel (g, fxPanel, "EFFEKTE", Neon::violet);
}

void SenatorAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (14, 0);
    area.removeFromTop (78);

    auto row1 = area.removeFromTop (232);
    textPanel = row1.removeFromLeft (690);
    row1.removeFromLeft (10);
    playPanel = row1;

    {
        auto r = textPanel.reduced (12, 10);
        r.removeFromTop (16);
        textEditor.setBounds (r.removeFromTop (76));
        r.removeFromTop (8);
        auto line = r.removeFromTop (28);
        voiceBox.setBounds (line.removeFromLeft (290));
        line.removeFromLeft (8);
        speakerBox.setBounds (line.removeFromLeft (140));
        line.removeFromLeft (8);
        rescanButton.setBounds (line.removeFromLeft (150));
        r.removeFromTop (6);
        auto bottom = r;
        auto knobs = bottom.removeFromRight (170);
        ttsKnobs[0]->setBounds (knobs.removeFromLeft (85));
        ttsKnobs[1]->setBounds (knobs);
        renderButton.setBounds (bottom.removeFromLeft (150).withSizeKeepingCentre (150, 40));
        bottom.removeFromLeft (10);
        statusLabel.setBounds (bottom);
    }
    {
        auto r = playPanel.reduced (12, 10);
        r.removeFromTop (18);
        auto modes = r.removeFromTop (30);
        const int bw = (modes.getWidth() - 16) / 3;
        for (int i = 0; i < 3; ++i) { modeButtons[i].setBounds (modes.removeFromLeft (bw)); modes.removeFromLeft (8); }
        r.removeFromTop (8);
        auto eng = r.removeFromTop (26);
        const int ew = (eng.getWidth() - 8) / 2;
        engineButtons[0].setBounds (eng.removeFromLeft (ew));
        eng.removeFromLeft (8);
        engineButtons[1].setBounds (eng);
        r.removeFromTop (6);
        singTitle.setBounds (r.removeFromTop (16));
        singSlider.setBounds (r.removeFromTop (28));
        auto lab = r.removeFromTop (14);
        singLeft.setBounds (lab.removeFromLeft (lab.getWidth() / 2));
        singRight.setBounds (lab);
        r.removeFromTop (6);
        auto t = r.removeFromTop (22);
        legatoButton.setBounds (t.removeFromLeft (110));
        oneShotButton.setBounds (t.removeFromLeft (120));
        infoLabel.setBounds (r);
    }

    area.removeFromTop (8);
    strip.setBounds (area.removeFromTop (58));
    area.removeFromTop (8);

    auto row3 = area.removeFromTop (128);
    voicePanel = row3.removeFromLeft (row3.getWidth() / 2 - 5);
    row3.removeFromLeft (10);
    exprPanel = row3;
    auto layoutKnobs = [] (juce::Rectangle<int> panel, std::vector<std::unique_ptr<NeonKnob>>& knobs)
    {
        auto r = panel.reduced (8, 8);
        r.removeFromTop (16);
        const int w = r.getWidth() / (int) knobs.size();
        for (auto& k : knobs) k->setBounds (r.removeFromLeft (w).reduced (2, 0));
    };
    layoutKnobs (voicePanel, voiceKnobs);
    layoutKnobs (exprPanel, exprKnobs);

    area.removeFromTop (8);
    fxPanel = area.removeFromTop (128);
    {
        auto r = fxPanel.reduced (8, 8);
        r.removeFromTop (16);
        auto syncArea = r.removeFromRight (110);
        const int w = r.getWidth() / (int) fxKnobs.size();
        for (auto& k : fxKnobs) k->setBounds (r.removeFromLeft (w).reduced (2, 0));
        syncArea.removeFromTop (22);
        delaySyncButton.setBounds (syncArea.removeFromTop (26));
        syncArea.removeFromTop (6);
        delayDivBox.setBounds (syncArea.removeFromTop (26).reduced (4, 0));
    }

    area.removeFromTop (6);
    keyswitchLabel.setBounds (area.removeFromTop (18));
    keyboard.setBounds (area.removeFromTop (juce::jmax (60, area.getHeight() - 8)));
    keyboard.setKeyWidth ((float) keyboard.getWidth() / 43.0f);
}
