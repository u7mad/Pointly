#pragma once
#include "Spell.hpp"
#include <algorithm>
#include <cmath>

namespace pointly {
inline constexpr int imageID=9;

// The hotspot belongs to the original pixels (before mirror and rotation).
// Convert to the platform's drawing coordinates only after applying size.
struct ImageOptions {
    double width=0,height=0,size=104,hotX=.5,hotY=.5,opacity=1,rotation=0;
    bool mirror=false,press=true,ring=true;
    bool available() const {return width>0 && height>0 && std::isfinite(width) && std::isfinite(height);}
};
struct ImagePose {
    double x,y,w,h,hotX,hotY,angle,opacity;
    bool mirror;
};
inline ImagePose imagePose(const ImageOptions& image,double x,double y,double length,double opacity,bool thumbnail=false) {
    const double ratio=length/std::max({image.width,image.height,1.});
    return {x,y,image.width*ratio,image.height*ratio,
            thumbnail?.5:std::clamp(image.hotX,0.,1.),thumbnail?.5:std::clamp(image.hotY,0.,1.),
            thumbnail?0.:std::clamp(image.rotation,-180.,180.)*0.017453292519943295,
            thumbnail?1.:opacity*std::clamp(image.opacity,.2,1.),!thumbnail && image.mirror};
}
}

namespace pointly::custom {
template<class C> void placeholder(C& c,double x,double y,double size) {
    drawing::Brush<C> b{c};
    const double k=size/32.;
    auto move=[&](double a,double d){b.start(x+a*k,y+d*k);};
    auto line=[&](double a,double d){b.line(x+a*k,y+d*k);};
    constexpr unsigned mint=0x51e7ccff,slate=0x142438ff;
    move(-11,-12);line(8,-12);line(12,-8);line(12,9);line(9,12);line(-10,12);line(-13,9);line(-13,-10);
    b.fill(slate,mint,1.65*k);
    b.dot(x-6*k,y-5*k,2.35*k,0xffd26fff);
    move(-10,8);line(-4,1);line(0,4);line(6,-3);line(10,3);line(10,8);
    b.fill(0x489095ff);
    b.dot(x+9*k,y+8*k,7.6*k,mint,slate,1.4*k);
    move(5.7,8);line(12.3,8);b.stroke(slate,2*k);
    move(9,4.7);line(9,11.3);b.stroke(slate,2*k);
}

template<class C> void fallback(C& c,double x,double y,double scale,double alpha) {
    drawing::Brush<C> b{c};
    auto line=[&](double a,double d){b.line(x+a*scale,y+d*scale);};
    b.start(x,y);line(5,28);line(11,20.8);line(17,31);
    line(22,28.2);line(16,18);line(26,17);
    b.fill(drawing::opacity(0x52eed0ff,alpha),drawing::opacity(0x11192bff,alpha),2*scale);
    b.start(x+3*scale,y+5*scale);line(6.4,20.8);line(7.6,14.2);
    b.fill(drawing::opacity(0xedfffcff,alpha));
}

template<class C> void pulse(C& c,double x,double y,double scale,double phase,double opacity) {
    if(phase>=1 || phase<=0)return;
    drawing::Brush<C> b{c};
    const double t=1-(1-phase)*(1-phase);
    const double radius=scale*(5+27*t), fade=opacity*(1-phase*phase);
    b.dot(x,y,radius,0,drawing::opacity(0x0a1a2bff,fade*.62),scale*(4.8-2*t));
    b.dot(x,y,radius,0,drawing::opacity(0x57ffdcff,fade),scale*(2.8-1.6*t));
}
}
