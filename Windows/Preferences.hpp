#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include <array>
#include <string>

namespace desktop {
// Modifiers follow the Win32 RegisterHotKey masks. Keep the on-disk layout
// independent of pointer size so x64 and ARM64 installations can share it.
struct Shortcut {
    int mods, vk;
    bool operator==(Shortcut other) const { return mods == other.mods && vk == other.vk; }
};
enum Action { Toggle, Present, Hold, Quit, Tiny, Paw, Middle, Arrow, Robot, Foam, Dragon, Sword, Wand, CustomImage, ActionCount };
constexpr int StyleCount=ActionCount-Tiny;
constexpr int SwordStyle=Sword-Tiny, MagicStyle=Wand-Tiny, ImageStyle=CustomImage-Tiny;
struct Preferences {
    int revision = 3;
    int stick = 1, flashes = 1, panel = 1, light = 0, style = 0;
    int size = 50, tap = 5, single = 1, transition = 7, volume = 40;
    int panelX = -99999, panelY = 0;
    Shortcut keys[ActionCount] = {
        {3,'P'}, {3,'T'}, {3,0}, {3,'Q'}, {3,'1'}, {3,'2'}, {3,'3'}, {3,'4'},
        {3,'5'}, {3,'6'}, {3,'7'}, {3,'8'}, {3,'9'}, {3,'0'}
    };
    bool valid() const {
        if (revision != 3 || style < 0 || style >= StyleCount || size < 0 || size > 100 ||
            volume < 0 || volume > 100 || tap < -2 || tap > 5 ||
            (transition != -1 && transition != -2 && (transition < 6 || transition > 8))) return false;
        for (int b : {stick, flashes, panel, light, single}) if (b != 0 && b != 1) return false;
        for (auto key : keys)
            if (key.mods < 0 || key.mods > 15 || key.vk < 0 || key.vk > 255) return false;
        return true;
    }
    bool unique(int action, Shortcut candidate) const {
        if (!candidate.mods && !candidate.vk) return true;
        for (int i=0; i<ActionCount; ++i) if (i != action && keys[i] == candidate) return false;
        return true;
    }
};

using Wave = std::vector<unsigned char>;
inline uint32_t readLE(const unsigned char *p, int n) {
    uint32_t x=0;
    for (int i=0; i<n; ++i) x |= uint32_t(p[i]) << (i*8);
    return x;
}

// Validate a user-selected PCM WAV before asynchronous playback. The input
// stays intact. Apply volume only to the copy submitted to PlaySound.
inline Wave pcmAtVolume(const Wave &input, int volume) {
    if (input.size()<44 || input.size()>16*1024*1024 || memcmp(input.data(), "RIFF", 4) ||
        memcmp(input.data()+8,"WAVE",4) || readLE(input.data()+4,4) != input.size()-8) return {};
    size_t start=0, length=0;
    int bytes=0, channels=0, rate=0;
    for (size_t i=12; i+8<=input.size();) {
        auto p = input.data()+i;
        size_t n=readLE(p+4,4);
        if (n>input.size()-i-8) return {};
        if (!memcmp(p,"fmt ",4)) {
            if (n<16 || bytes || readLE(p+8,2)!=1) return {};
            channels=readLE(p+10,2);
            rate=readLE(p+12,4);
            int bits=readLE(p+22,2);
            if ((bits!=8 && bits!=16) || channels<1 || channels>2 || rate<4000 || rate>192000) return {};
            bytes=bits/8;
            if (readLE(p+20,2)!=unsigned(bytes*channels) || readLE(p+16,4)!=unsigned(rate*channels*bytes)) return {};
        } else if (!memcmp(p,"data",4)) {
            if (start) return {};
            start=i+8;
            length=n;
        }
        i+=8+n+(n&1);
    }
    if (!bytes || !length || length%(bytes*channels) || length>size_t(bytes*channels*rate*15)) return {};
    Wave out=input;
    volume=std::clamp(volume,0,100);
    for (size_t i=start; i<start+length; i+=bytes) {
        if (bytes==1) out[i]=128+(int(out[i])-128)*volume/100;
        else {
            int sample=static_cast<int16_t>(readLE(out.data()+i,2))*volume/100;
            out[i]=sample&255;
            out[i+1]=(sample>>8)&255;
        }
    }
    return out;
}
}
