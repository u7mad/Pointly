#pragma once
#include "Spell.hpp"
#include <algorithm>
#include <cmath>

namespace pointly {

// The sword turns about the middle of its leather grip. During the strike
// the point describes the circle (−r sin(a), r − r cos(a)) in sword space.
struct Slash {
    static constexpr double duration=.340, grip=79., wind=.055, sweep=.106;
    static constexpr double back=-.94, through=1.07;
    double birth=-10, x=0, y=0, angle=0, progress=1, initial=0;
    static double ease(double p) {
        p=std::clamp(p,0.,1.);
        return p*p*(3-2*p);
    }
    double swing() const {
        const double age=progress*duration;
        if(age<wind) return initial+(back-initial)*ease(age/wind);
        if(age<wind+sweep) return back+(through-back)*ease((age-wind)/sweep);
        // Let the weight of the blade carry it slightly past neutral.
        if(age<.297) return through-(through+.047)*ease((age-wind-sweep)/(.297-wind-sweep));
        return -.047*(1-ease((age-.297)/(duration-.297)));
    }
    bool advance(double now) {
        if(progress>=1) return false;
        progress=std::clamp((now-birth)/duration,0.,1.);
        return true; // includes the frame that clears the last trail
    }
};

namespace drawing {

// A lens bounded by two circular splines. The inner and outer edges meet at
// both ends with no round caps, even on the small icons.
template<class Canvas> inline void bladeArc(Brush<Canvas> &b,double a,double z,
                                           double radius,double width,unsigned color) {
    if(z-a<.004 || !(color&255)) return;
    constexpr int segments=4;
    auto edge=[&](double start,double end,double w) {
        const double h=(end-start)/segments, dw=w*3.141592653589793/segments;
        double x=0,y=0,tx=0,ty=0;
        for(int i=0;i<=segments;i++) {
            const double t=start+h*i, s=std::sin(t), c=std::cos(t);
            const double u=3.141592653589793*i/segments;
            const double r=radius+w*std::sin(u), dr=dw*std::cos(u);
            const double px=-r*s,py=Slash::grip-r*c;
            const double vx=(-r*c*h-s*dr)/3,vy=(r*s*h-c*dr)/3;
            if(i) b.bend(x+tx,y+ty,px-vx,py-vy,px,py);
            else if(w>0) b.start(px,py);
            x=px;y=py;tx=vx;ty=vy;
        }
    };
    edge(a,z,width);
    edge(z,a,-width);
    b.fill(color);
}
} // namespace drawing

template<class Canvas> inline void cut(Canvas &c,const Slash &slash,bool light) {
    using drawing::opacity;
    using drawing::bladeArc;
    const double t=slash.progress*Slash::duration;
    if(t<=Slash::wind || t>=.308) return;
    drawing::Brush<Canvas> b{c};
    const double strike=Slash::ease((t-Slash::wind)/Slash::sweep);
    const double decay=Slash::ease((t-.158)/.150);
    const double a=Slash::back+1.3*decay;
    const double z=Slash::back+strike*(Slash::through-Slash::back);
    const double pulse=Slash::ease((t-Slash::wind)/.038)*(1-decay);
    const unsigned rim=light?0x7a5dffff:0x0758eaff, glow=light?0x62ffffff:0x1ad9ffff;
    // Cool outer bloom, two separated hairlines, then a hot white leading edge.
    for(int i=5;i>0;--i)
        bladeArc(b,a,z,78.8,(2+2.22*i)*pulse,opacity(i>2?rim:glow,.32*pulse/i));
    bladeArc(b,a+.07,z-.14,69.4,1.55*pulse,opacity(glow,.62*pulse));
    bladeArc(b,a+.10,z-.34,68.9,.47*pulse,opacity(0xffffffu<<8,.94*pulse));
    bladeArc(b,a+.41,z+.04,87.7,.60*pulse,opacity(glow,.91*pulse));
    bladeArc(b,a,z,79.,3.53*pulse,opacity(rim,.88*pulse));
    bladeArc(b,a,z,79.,2.88*pulse,opacity(glow,.98*pulse));
    bladeArc(b,a,z,79.,1.62*pulse,opacity(0xffffffffu,pulse));
    if(t<=.101) return;
    // A small flash at the actual click. Two glints run along the cut.
    const double hit=Slash::ease((t-.101)/.014)*(1-Slash::ease((t-.122)/.116));
    const double q=Slash::ease((t-.101)/.135);
    if(hit>.001) {
        drawing::lightSource(b,0,0,4.6*hit,glow,hit);
        b.flare(0,0,12*hit,21*hit,opacity(0xffffffffu,hit));
        for(int i:{-1,1}) {
            double u=i*(.09+.55*q),r=i>0?80.:86.;
            b.flare(-r*std::sin(u),Slash::grip-r*std::cos(u),
                    hit*4.2,hit*7.6,opacity(0xfff5acffu,hit));
        }
    }
}
} // namespace pointly
