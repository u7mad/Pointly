#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "../Core/Image.hpp"

namespace desktop {
// Separate from the legacy keyboard and pointer settings for safe migration.
struct ImageSettings {
    int revision=1, size=104, opacity=100, rotation=0, hotX=5000, hotY=5000;
    int mirror=0, press=1, ring=1;
    bool valid() const {
        return revision==1 && size>=24 && size<=320 && opacity>=20 && opacity<=100 &&
               rotation>=-180 && rotation<=180 && hotX>=0 && hotX<=10000 && hotY>=0 && hotY<=10000 &&
               (mirror==0 || mirror==1) && (press==0 || press==1) && (ring==0 || ring==1);
    }
    pointly::ImageOptions options(int w,int h) const {
        return {double(w),double(h),double(size),hotX/10000.,hotY/10000.,opacity/100.,double(rotation),
                bool(mirror),bool(press),bool(ring)};
    }
    void anchor(double x,double y) {
        hotX=int(std::lround(10000*std::clamp(x,0.,1.)));
        hotY=int(std::lround(10000*std::clamp(y,0.,1.)));
    }
};
static_assert(sizeof(ImageSettings)==36);

using PngBytes=std::vector<unsigned char>;
constexpr size_t maxPngBytes=32u*1024*1024;
inline bool pngDimensions(const PngBytes &data,int &width,int &height) {
    constexpr unsigned char header[]={137,80,78,71,13,10,26,10,0,0,0,13,'I','H','D','R'};
    if (data.size()<57 || data.size()>maxPngBytes || std::memcmp(data.data(),header,sizeof(header))) return false;
    auto number=[&](size_t offset) {
        uint32_t n=0;
        for (int i=0;i<4;++i) n=n*256+data[offset+i];
        return n;
    };
    const auto w=number(16), h=number(20);
    if (!w || !h || w>8192 || h>8192 || uint64_t(w)*h>32000000) return false;
    // Walk bounded chunks before asking the codec to allocate pixels.
    bool payload=false;
    for (size_t i=8;i+12<=data.size();) {
        size_t bytes=number(i);
        if (bytes>data.size()-i-12) return false;
        const auto *kind=data.data()+i+4;
        if (!std::memcmp(kind,"IHDR",4) && i!=8) return false;
        if (!std::memcmp(kind,"IDAT",4) && bytes) payload=true;
        if (!std::memcmp(kind,"IEND",4)) {
            if (bytes || !payload) return false;
            width=int(w); height=int(h);
            return true;
        }
        i+=bytes+12;
    }
    return false;
}
}
