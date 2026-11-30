// Senator 1506 - CSSynth
// (c) by Christian Saak
#pragma once
#include "PluginProcessor.h"
#include "NeonLookAndFeel.h"

// Drehregler mit Name und Wertanzeige
class NeonKnob : public juce::Component
{
public:
    NeonKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& name,
              juce::Colour colour);
    void resized() override;
    juce::Slider slider;

private:
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Silbenanzeige: zeigt die zerlegten Silben/Woerter, markiert die naechste
class SyllableStrip : public juce::Component
{
public:
    explicit SyllableStrip (SenatorAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    struct Chip { juce::Rectangle<float> r; int index; };
    std::vector<Chip> chips;
    SenatorAudioProcessor& proc;
};

class SenatorAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit SenatorAudioProcessorEditor (SenatorAudioProcessor&);
    ~SenatorAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshVoices();
    void refreshSpeakers();
    void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, juce::Colour c);

    SenatorAudioProcessor& proc;
    senator::NeonLookAndFeel lnf;

    juce::TextEditor textEditor;
    juce::ComboBox voiceBox, speakerBox;
    juce::TextButton renderButton { "RENDERN" }, rescanButton { "Stimmen neu laden" };
    juce::Label statusLabel, infoLabel, keyswitchLabel;

    juce::TextButton modeButtons[3] { juce::TextButton ("SILBE"), juce::TextButton ("PHRASE"), juce::TextButton ("WORT") };
    juce::TextButton engineButtons[2] { juce::TextButton ("NATUR"), juce::TextButton ("VINTAGE") };
    juce::Slider singSlider;
    juce::Label singLeft, singRight, singTitle;
    juce::ToggleButton legatoButton { "Legato" }, oneShotButton { "One-Shot" }, delaySyncButton { "Host" };
    juce::ComboBox delayDivBox;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> singAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> legatoAtt, oneShotAtt, syncAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> divAtt;

    std::vector<std::unique_ptr<NeonKnob>> ttsKnobs, voiceKnobs, exprKnobs, fxKnobs;

    SyllableStrip strip;
    juce::MidiKeyboardComponent keyboard;

    juce::Rectangle<int> textPanel, playPanel, voicePanel, exprPanel, fxPanel;
    int lastGeneration = -1, lastCursor = -2, lastPlayed = -2, lastMode = -1;
    bool blink = false;
    int blinkCounter = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SenatorAudioProcessorEditor)
};
