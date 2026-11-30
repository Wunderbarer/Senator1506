// Senator 1506 - CSSynth
#include "VoiceLibrary.h"
#include <algorithm>

namespace senator
{

namespace
{
    juce::File appSupportBase (juce::File::SpecialLocationType type)
    {
        auto base = juce::File::getSpecialLocation (type);
       #if JUCE_MAC
        base = base.getChildFile ("Application Support");
       #endif
        return base.getChildFile ("CSSynth").getChildFile ("Senator1506");
    }

    juce::String prettyLanguage (const juce::String& code)
    {
        if (code.startsWithIgnoreCase ("de")) return "Deutsch";
        if (code.startsWithIgnoreCase ("en_GB")) return "English (UK)";
        if (code.startsWithIgnoreCase ("en")) return "English (US)";
        return code;
    }
}

juce::Array<juce::File> VoiceLibrary::getDataDirectories()
{
    juce::Array<juce::File> dirs;
    dirs.add (appSupportBase (juce::File::userApplicationDataDirectory));
    dirs.add (appSupportBase (juce::File::commonApplicationDataDirectory));

    // portable Variante: Datenordner neben dem Plugin bzw. der Standalone-App
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    dirs.add (exe.getParentDirectory().getChildFile ("Senator1506-Data"));
    dirs.add (exe.getParentDirectory().getParentDirectory().getChildFile ("Resources").getChildFile ("Senator1506-Data"));
    return dirs;
}

juce::File VoiceLibrary::getUserVoiceDirectory()
{
    auto dir = appSupportBase (juce::File::userApplicationDataDirectory).getChildFile ("voices");
    dir.createDirectory();
    return dir;
}

juce::File VoiceLibrary::findPiperExecutable()
{
   #if JUCE_WINDOWS
    const juce::String exeName ("piper.exe");
   #else
    const juce::String exeName ("piper");
   #endif
    for (auto& d : getDataDirectories())
    {
        auto f = d.getChildFile ("piper").getChildFile (exeName);
        if (f.existsAsFile()) return f;
    }
    return {};
}

void VoiceLibrary::scan()
{
    voices.clear();
    juce::Array<juce::File> dirs;
    for (auto& d : getDataDirectories()) dirs.add (d.getChildFile ("voices"));
    dirs.addIfNotAlreadyThere (getUserVoiceDirectory());

    juce::StringArray seen;
    for (auto& dir : dirs)
    {
        if (! dir.isDirectory()) continue;
        for (const auto& entry : juce::RangedDirectoryIterator (dir, true, "*.onnx", juce::File::findFiles))
        {
            const auto model = entry.getFile();
            const auto config = model.getSiblingFile (model.getFileName() + ".json");
            if (! config.existsAsFile()) continue;

            VoiceInfo v;
            v.id = model.getFileNameWithoutExtension();
            if (seen.contains (v.id)) continue;
            v.model = model;
            v.config = config;

            const auto json = juce::JSON::parse (config);
            if (auto* audio = json.getProperty ("audio", {}).getDynamicObject())
                v.sampleRate = (int) audio->getProperty ("sample_rate");
            if (v.sampleRate <= 0) v.sampleRate = 22050;

            v.languageCode = json.getProperty ("language", {}).getProperty ("code", {}).toString();
            if (v.languageCode.isEmpty())
                v.languageCode = v.id.upToFirstOccurrenceOf ("-", false, false);
            const auto espeakVoice = json.getProperty ("espeak", {}).getProperty ("voice", {}).toString();
            v.german = v.languageCode.startsWithIgnoreCase ("de") || espeakVoice.startsWithIgnoreCase ("de");

            if (auto* map = json.getProperty ("speaker_id_map", {}).getDynamicObject())
            {
                // nach ID sortieren
                std::vector<std::pair<int, juce::String>> sp;
                for (auto& p : map->getProperties()) sp.push_back ({ (int) p.value, p.name.toString() });
                std::sort (sp.begin(), sp.end());
                for (auto& p : sp) v.speakers.add (p.second);
            }

            // "de_DE-thorsten_emotional-medium" -> "Deutsch - Thorsten Emotional (medium)"
            juce::StringArray parts;
            parts.addTokens (v.id, "-", "");
            juce::String name = parts.size() > 1 ? parts[1] : v.id;
            name = name.replaceCharacter ('_', ' ');
            juce::String pretty;
            for (auto& w : juce::StringArray::fromTokens (name, " ", ""))
                pretty << w.substring (0, 1).toUpperCase() << w.substring (1) << " ";
            v.displayName = prettyLanguage (v.languageCode) + " - " + pretty.trim();
            if (parts.size() > 2) v.displayName << " (" << parts[2] << ")";

            seen.add (v.id);
            voices.push_back (v);
        }
    }

    std::sort (voices.begin(), voices.end(), [] (const VoiceInfo& a, const VoiceInfo& b)
    {
        if (a.german != b.german) return a.german; // Deutsch zuerst
        return a.displayName < b.displayName;
    });
}

const VoiceInfo* VoiceLibrary::findById (const juce::String& id) const
{
    for (auto& v : voices) if (v.id == id) return &v;
    return nullptr;
}

int VoiceLibrary::indexOf (const juce::String& id) const
{
    for (size_t i = 0; i < voices.size(); ++i) if (voices[i].id == id) return (int) i;
    return -1;
}

} // namespace senator
