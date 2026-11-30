// Senator 1506 - CSSynth
// Findet den Piper-Hilfsprozess und die installierten Stimmen (.onnx + .onnx.json)
#pragma once
#include <juce_core/juce_core.h>
#include <vector>

namespace senator
{

struct VoiceInfo
{
    juce::String id;            // Dateiname ohne Endung, z. B. de_DE-thorsten-high
    juce::String displayName;   // "Deutsch - Thorsten (high)"
    juce::String languageCode;  // de_DE, en_US ...
    bool german = false;
    juce::File model, config;
    juce::StringArray speakers; // Sprecher/Emotionen bei Mehrsprecher-Stimmen
    int sampleRate = 22050;
};

class VoiceLibrary
{
public:
    // Ordner, in denen Daten gesucht werden (in dieser Reihenfolge)
    static juce::Array<juce::File> getDataDirectories();
    // Ordner fuer eigene Stimmen des Nutzers (wird bei Bedarf angelegt)
    static juce::File getUserVoiceDirectory();
    static juce::File findPiperExecutable();

    void scan();
    const std::vector<VoiceInfo>& getVoices() const { return voices; }
    const VoiceInfo* findById (const juce::String& id) const;
    int indexOf (const juce::String& id) const;

private:
    std::vector<VoiceInfo> voices;
};

} // namespace senator
