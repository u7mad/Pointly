#pragma once
#include "Preferences.hpp"

namespace desktop {
// Shortcuts are appended after the original fixed-size settings fields.
// Only add the new defaults when no existing command has claimed the key.
inline bool migratePreferences(Preferences &p, size_t bytes) {
    if (bytes==sizeof(p)) return p.valid();
    int first=0;
    if (p.revision==1 && bytes==116) first=Robot;
    else if (p.revision==2 && bytes==156) first=CustomImage;
    else return false;
    if (p.style<0 || p.style>=first-Tiny) return false;
    const Preferences defaults;
    p.revision=defaults.revision;
    for (int i=first; i<ActionCount; ++i) {
        p.keys[i]=defaults.keys[i];
        for (int j=0; j<i; ++j)
            if (p.keys[i]==p.keys[j]) p.keys[i]={0,0};
    }
    return p.valid();
}

constexpr int MagicTap=12;
struct AudioProfile {
    std::wstring name=L"Default";
    int tap=5, transition=7, single=1, volume=40;
    std::wstring files[2], captions[2];
    bool valid() const {
        return !name.empty() && name.size()<=48 && (tap==MagicTap || (tap>=-2 && tap<=5)) &&
            (transition==-1 || transition==-2 || (transition>=6 && transition<=8)) &&
            single>=0 && single<=1 && volume>=0 && volume<=100 &&
            files[0].size()<4096 && files[1].size()<4096 &&
            captions[0].size()<=255 && captions[1].size()<=255;
    }
    bool soundsMatch(const AudioProfile &other) const {
        return tap==other.tap && transition==other.transition && volume==other.volume &&
               files[0]==other.files[0] && files[1]==other.files[1];
    }
};
struct StylePresets {
    std::vector<AudioProfile> sets{AudioProfile{}};
    unsigned selected=0;
    AudioProfile &active() { return sets[selected]; }
    const AudioProfile &active() const { return sets[selected]; }
    bool duplicate(const std::wstring &name) {
        if (sets.size()>=256 || name.empty() || name.size()>48) return false;
        auto copy=active(); copy.name=name;
        sets.push_back(std::move(copy)); selected=unsigned(sets.size()-1);
        return true;
    }
    bool remove() {
        if (sets.size()<=1) return false;
        sets.erase(sets.begin()+selected);
        if (selected>=sets.size()) --selected;
        return true;
    }
};

struct Presets {
    std::array<StylePresets,StyleCount> styles;
    Presets() {
        auto &wand=styles[MagicStyle].active();
        wand.tap=MagicTap;
        wand.transition=-1;
        auto &image=styles[ImageStyle].active();
        image.tap=image.transition=-1;
    }
    void migrate(const Preferences &p, const std::wstring &tap, const std::wstring &transition) {
        for (int i=0;i<StyleCount;++i) {
            auto &sound=styles[i].active();
            sound.volume=p.volume;
            if (i==MagicStyle || i==ImageStyle) continue;
            sound.transition=p.transition;
            if (p.transition==-2) sound.files[1]=transition;
            sound.tap=p.tap;
            sound.single=p.single;
            if (p.tap==-2) sound.files[0]=tap;
        }
    }
    bool uses(const std::wstring &file) const {
        for (const auto &style : styles) for (const auto &entry : style.sets)
            if (entry.files[0]==file || entry.files[1]==file) return true;
        return false;
    }
    // Compact length-prefixed UTF-16 fields. Read the whole value before
    // updating the live table, so partial data never changes a profile.
    using Words = std::vector<uint16_t>;
    static constexpr uint16_t format=5;
    Words encode() const {
        Words out{format,StyleCount};
        auto put=[&](const std::wstring &s){
            out.push_back(uint16_t(s.size()));
            for (auto c:s) out.push_back(uint16_t(c));
        };
        for (const auto &style:styles) {
            if (style.sets.empty() || style.sets.size()>256 || style.selected>=style.sets.size()) return {};
            out.push_back(uint16_t(style.sets.size()));
            out.push_back(uint16_t(style.selected));
            for (const auto &entry:style.sets) {
                if (!entry.valid()) return {};
                out.push_back(uint16_t(entry.tap+2));
                out.push_back(uint16_t(entry.transition+2));
                out.push_back(uint16_t(entry.volume));
                out.push_back(uint16_t(entry.single));
                put(entry.name);
                for (int i=0;i<2;++i) { put(entry.files[i]); put(entry.captions[i]); }
            }
        }
        return out;
    }
    bool decode(const Words &source) {
        if (source.size()<2 || source[0]<1 || source[0]>format) return false;
        // Formats 1 and 2 each wrote nine styles.
        if (source[1]!=(source[0]<3 ? 9 : StyleCount)) return false;
        Presets pending;
        size_t i=2;
        auto get=[&](std::wstring &s,size_t max) {
            if (i>=source.size()) return false;
            size_t len=source[i++];
            if (len>max || len>source.size()-i) return false;
            s.clear();
            while (len--) {
                if (!source[i]) return false;
                s.push_back(wchar_t(source[i++]));
            }
            return true;
        };
        for (int index=0;index<source[1];++index) {
            auto &style=pending.styles[index];
            if (source.size()-i<2) return false;
            size_t count=source[i++];
            style.selected=source[i++];
            if (count>256 || style.selected>=count) return false;
            style.sets.resize(count);
            for (auto &entry:style.sets) {
                if (source.size()-i<4) return false;
                entry.tap=source[i++]-2; entry.transition=source[i++]-2;
                // Map removed built-in taps to Off without losing other settings.
                if (source[0]<5 && (entry.tap==13 || entry.tap==14)) entry.tap=-1;
                entry.volume=source[i++]; entry.single=source[i++];
                if (!get(entry.name,48)) return false;
                for (int j=0;j<2;++j)
                    if (!get(entry.files[j],4095) || !get(entry.captions[j],255)) return false;
                if (!entry.valid()) return false;
            }
        }
        if (i!=source.size()) return false;
        // Revision 1 shipped with the extra Swoosh on the stock wand.
        // Only update that original entry. Keep every duplicate, rename,
        // custom WAV and explicitly chosen transition in the new format.
        if (source[0]==1) {
            auto &wand=pending.styles[MagicStyle].sets.front();
            if (wand.name==L"Default" && wand.tap==MagicTap && wand.transition==7 &&
                    wand.files[0].empty() && wand.files[1].empty()) wand.transition=-1;
        }
        *this=std::move(pending);
        return true;
    }
};

struct ClickState {
    unsigned down=0;
    uint32_t last[5]{};
    unsigned seen=0;
    bool update(int index,bool pressed,uint32_t stamp) {
        if (index<0 || index>=5) return false;
        unsigned bit=1u<<index;
        if (!pressed) { down&=~bit; return false; }
        if (down&bit) return false;
        down|=bit;
        if ((seen&bit) && uint32_t(stamp-last[index])<32) return false;
        seen|=bit; last[index]=stamp;
        return true;
    }
};
}
