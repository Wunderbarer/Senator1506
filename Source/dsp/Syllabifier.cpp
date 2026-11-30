// Senator 1506 - CSSynth
#include "Syllabifier.h"
#include <algorithm>

namespace senator
{

std::u32string utf8ToU32 (const std::string& s)
{
    std::u32string out;
    out.reserve (s.size());
    size_t i = 0;
    while (i < s.size())
    {
        const unsigned char c = (unsigned char) s[i];
        char32_t cp = 0;
        int extra = 0;
        if (c < 0x80)              { cp = c; extra = 0; }
        else if ((c >> 5) == 0x6)  { cp = c & 0x1F; extra = 1; }
        else if ((c >> 4) == 0xE)  { cp = c & 0x0F; extra = 2; }
        else if ((c >> 3) == 0x1E) { cp = c & 0x07; extra = 3; }
        else { ++i; continue; } // ungueltiges Byte ueberspringen

        bool ok = true;
        for (int k = 1; k <= extra; ++k)
        {
            if (i + (size_t) k >= s.size()) { ok = false; break; }
            const unsigned char cc = (unsigned char) s[i + (size_t) k];
            if ((cc >> 6) != 0x2) { ok = false; break; }
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (! ok) { ++i; continue; }
        out.push_back (cp);
        i += (size_t) extra + 1;
    }
    return out;
}

std::string u32ToUtf8 (const std::u32string& s)
{
    std::string out;
    for (char32_t cp : s)
    {
        if (cp < 0x80) out.push_back ((char) cp);
        else if (cp < 0x800)
        {
            out.push_back ((char) (0xC0 | (cp >> 6)));
            out.push_back ((char) (0x80 | (cp & 0x3F)));
        }
        else if (cp < 0x10000)
        {
            out.push_back ((char) (0xE0 | (cp >> 12)));
            out.push_back ((char) (0x80 | ((cp >> 6) & 0x3F)));
            out.push_back ((char) (0x80 | (cp & 0x3F)));
        }
        else
        {
            out.push_back ((char) (0xF0 | (cp >> 18)));
            out.push_back ((char) (0x80 | ((cp >> 12) & 0x3F)));
            out.push_back ((char) (0x80 | ((cp >> 6) & 0x3F)));
            out.push_back ((char) (0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

namespace
{
    char32_t lower (char32_t c)
    {
        if (c >= U'A' && c <= U'Z') return c + 32;
        switch (c)
        {
            case U'Ä': return U'ä';
            case U'Ö': return U'ö';
            case U'Ü': return U'ü';
            case U'É': return U'é';
            case U'È': return U'è';
            default: return c;
        }
    }

    bool isLetter (char32_t c)
    {
        c = lower (c);
        return (c >= U'a' && c <= U'z') || c == U'ä' || c == U'ö' || c == U'ü' || c == U'ß'
            || c == U'é' || c == U'è' || c == U'ê' || c == U'à' || c == U'ç';
    }

    bool isDigit (char32_t c) { return c >= U'0' && c <= U'9'; }

    bool isVowelChar (char32_t c)
    {
        c = lower (c);
        return c == U'a' || c == U'e' || c == U'i' || c == U'o' || c == U'u' || c == U'y'
            || c == U'ä' || c == U'ö' || c == U'ü' || c == U'é' || c == U'è' || c == U'ê' || c == U'à';
    }

    bool isDigraph (char32_t a, char32_t b, bool german)
    {
        a = lower (a); b = lower (b);
        if (german)
        {
            static const char32_t* list[] = { U"ai", U"ei", U"au", U"eu", U"äu", U"ie", U"aa", U"ee", U"oo", U"ey", U"ay" };
            for (auto* d : list) if (d[0] == a && d[1] == b) return true;
            return false;
        }
        static const char32_t* list[] = { U"ai", U"ay", U"ea", U"ee", U"ei", U"ey", U"ie", U"oa", U"oe", U"oi", U"oo",
                                          U"ou", U"ow", U"oy", U"ue", U"ui", U"au", U"aw", U"ew", U"eu" };
        for (auto* d : list) if (d[0] == a && d[1] == b) return true;
        return false;
    }

    bool isPunct (char32_t c)
    {
        return ! (isLetter (c) || isDigit (c) || c == U'|' || c == U'\'' || c == U'-' || c == U'’');
    }

    struct Nucleus { int start, len; };

    bool isOnset (const std::u32string& o, bool german)
    {
        static const char32_t* de[] = { U"schr", U"schl", U"schm", U"schn", U"schw", U"spr", U"str", U"pfl", U"pfr",
                                        U"sch", U"pf", U"kl", U"kr", U"gl", U"gr", U"bl", U"br", U"pl", U"pr", U"fl",
                                        U"fr", U"dr", U"tr", U"zw", U"kn", U"gn", U"qu", U"ch", U"ph", U"th", U"st", U"sp" };
        static const char32_t* en[] = { U"str", U"spr", U"spl", U"scr", U"thr", U"shr", U"sk", U"sl", U"sm", U"sn", U"sp",
                                        U"st", U"sw", U"bl", U"br", U"cl", U"cr", U"dr", U"fl", U"fr", U"gl", U"gr", U"pl",
                                        U"pr", U"tr", U"tw", U"wr", U"sh", U"th", U"ch", U"ph", U"wh", U"qu" };
        if (german) { for (auto* x : de) if (o == x) return true; }
        else        { for (auto* x : en) if (o == x) return true; }
        return false;
    }
}

std::vector<std::string> syllabifyWord (const std::string& utf8Word, bool german, bool& autoCount)
{
    autoCount = false;
    std::u32string w = utf8ToU32 (utf8Word);
    std::vector<std::string> result;

    if (w.empty()) return result;

    // Manuelle Trennung mit '|'
    if (w.find (U'|') != std::u32string::npos)
    {
        std::u32string cur;
        for (char32_t c : w)
        {
            if (c == U'|') { if (! cur.empty()) result.push_back (u32ToUtf8 (cur)); cur.clear(); }
            else cur.push_back (c);
        }
        if (! cur.empty()) result.push_back (u32ToUtf8 (cur));
        return result;
    }

    const int n = (int) w.size();
    bool hasDigit = false;
    for (char32_t c : w) if (isDigit (c)) hasDigit = true;

    // Vokalkerne suchen
    std::vector<bool> vowel ((size_t) n, false);
    for (int i = 0; i < n; ++i)
    {
        bool v = isVowelChar (w[(size_t) i]);
        // 'u' nach 'q' ist kein Kern (Qual, queen)
        if (v && lower (w[(size_t) i]) == U'u' && i > 0 && lower (w[(size_t) i - 1]) == U'q') v = false;
        // englisch: 'y' am Wortanfang vor Vokal ist Konsonant (yes, you)
        if (v && ! german && lower (w[(size_t) i]) == U'y' && i == 0 && n > 1 && isVowelChar (w[1])) v = false;
        vowel[(size_t) i] = v;
    }

    std::vector<Nucleus> nuclei;
    for (int i = 0; i < n;)
    {
        if (! vowel[(size_t) i]) { ++i; continue; }
        int j = i;
        while (j < n && vowel[(size_t) j]) ++j;
        int k = i;
        while (k < j)
        {
            if (k + 1 < j && isDigraph (w[(size_t) k], w[(size_t) k + 1], german)) { nuclei.push_back ({ k, 2 }); k += 2; }
            else { nuclei.push_back ({ k, 1 }); k += 1; }
        }
        i = j;
    }

    if (! german && nuclei.size() > 1)
    {
        auto lc = [&] (int idx) { return idx >= 0 && idx < n ? lower (w[(size_t) idx]) : U'\0'; };
        const Nucleus last = nuclei.back();
        // stummes End-e (make, time), aber nicht "-le" nach Konsonant (table)
        if (last.len == 1 && last.start == n - 1 && lc (n - 1) == U'e')
        {
            const bool consonantLe = lc (n - 2) == U'l' && n >= 3 && ! isVowelChar (w[(size_t) n - 3]);
            if (! consonantLe) nuclei.pop_back();
        }
        // -ed nach nicht t/d (jumped), -es nach nicht Zischlaut (makes)
        else if (last.len == 1 && last.start == n - 2 && lc (n - 2) == U'e')
        {
            const char32_t end = lc (n - 1);
            const char32_t before = lc (n - 3);
            if (end == U'd' && before != U't' && before != U'd') nuclei.pop_back();
            else if (end == U's' && before != U's' && before != U'x' && before != U'z' && before != U'c' && before != U'g' && before != U'h')
                nuclei.pop_back();
        }
    }

    if (nuclei.empty() || hasDigit)
    {
        autoCount = true;
        result.push_back (utf8Word);
        return result;
    }

    if (nuclei.size() == 1)
    {
        result.push_back (utf8Word);
        return result;
    }

    // Konsonanteneinheiten zwischen zwei Kernen (sch, ch, ck, ph, th, sh, qu zaehlen als eine)
    auto unitLenAt = [&] (int idx, int limit) -> int
    {
        auto lc = [&] (int i2) { return i2 < limit ? lower (w[(size_t) i2]) : U'\0'; };
        if (lc (idx) == U's' && lc (idx + 1) == U'c' && lc (idx + 2) == U'h') return 3;
        const char32_t a = lc (idx), b = lc (idx + 1);
        if ((a == U'c' && (b == U'h' || b == U'k')) || (a == U'p' && b == U'h') || (a == U't' && b == U'h')
            || (a == U's' && b == U'h') || (a == U'q' && b == U'u'))
            return 2;
        return 1;
    };

    std::vector<int> cuts;
    for (size_t k = 0; k + 1 < nuclei.size(); ++k)
    {
        const int a = nuclei[k].start + nuclei[k].len;
        const int b = nuclei[k + 1].start;
        if (b <= a) { cuts.push_back (b); continue; }
        std::vector<int> unitStarts;
        for (int p = a; p < b;)
        {
            unitStarts.push_back (p);
            p += std::max (1, unitLenAt (p, b));
        }
        if (unitStarts.size() <= 1) cuts.push_back (a);
        else
        {
            // groesster erlaubter Silbenanlaut geht in die naechste Silbe (Kuehl-schrank, Spra-che)
            int cut = unitStarts.back();
            for (size_t u = 0; u + 1 < unitStarts.size(); ++u)
            {
                std::u32string onset;
                for (int q = unitStarts[u]; q < b; ++q) onset.push_back (lower (w[(size_t) q]));
                if (isOnset (onset, german)) { cut = unitStarts[u]; break; }
            }
            cuts.push_back (cut);
        }
    }

    int prev = 0;
    for (int c : cuts)
    {
        result.push_back (u32ToUtf8 (w.substr ((size_t) prev, (size_t) (c - prev))));
        prev = c;
    }
    result.push_back (u32ToUtf8 (w.substr ((size_t) prev)));

    // Leere Teile entfernen (sollte nicht vorkommen)
    result.erase (std::remove_if (result.begin(), result.end(), [] (const std::string& s) { return s.empty(); }), result.end());
    return result;
}

ParsedText parseText (const std::string& utf8Text, bool german)
{
    ParsedText pt;
    std::u32string t = utf8ToU32 (utf8Text);

    // Phrase-Text: '|' entfernen, Zeilenumbrueche zu Leerzeichen
    std::u32string phrase;
    for (char32_t c : t)
    {
        if (c == U'|') continue;
        if (c == U'\n' || c == U'\r' || c == U'\t') { phrase.push_back (U' '); continue; }
        phrase.push_back (c);
    }
    pt.phraseText = u32ToUtf8 (phrase);

    // Woerter
    std::u32string cur;
    auto flush = [&]
    {
        if (cur.empty()) return;
        size_t s = 0, e = cur.size();
        while (s < e && isPunct (cur[s])) ++s;
        while (e > s && isPunct (cur[e - 1])) --e;
        std::u32string core = cur.substr (s, e - s);
        cur.clear();

        bool any = false;
        for (char32_t c : core) if (isLetter (c) || isDigit (c)) any = true;
        if (! any) return;

        WordToken tok;
        std::u32string tts;
        for (char32_t c : core) if (c != U'|') tts.push_back (c);
        tok.ttsText = u32ToUtf8 (tts);
        tok.syllables = syllabifyWord (u32ToUtf8 (core), german, tok.autoCount);
        if (tok.syllables.empty()) tok.syllables.push_back (tok.ttsText);
        pt.words.push_back (std::move (tok));
    };

    for (char32_t c : t)
    {
        if (c == U' ' || c == U'\n' || c == U'\r' || c == U'\t') flush();
        else cur.push_back (c);
    }
    flush();
    return pt;
}

} // namespace senator
