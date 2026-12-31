#pragma once
#include <cmath>
#include <algorithm>

namespace pointly {
namespace drawing {

// Small brush shared by the additional pointers and the motion paths. All
// primitives use the same vector coordinates on the two platform renderers.
template<class Canvas> struct Brush {
    Canvas &c;
    void start(double x,double y) {c.begin(); c.move(x,y);}
    void move(double x,double y) {c.move(x,y);}
    void line(double x,double y) {c.line(x,y);}
    void bend(double a,double b,double d,double e,double x,double y){c.curve(a,b,d,e,x,y);}
    void fill(unsigned color,unsigned edge=0,double w=0) {
        c.close();
        if((color|edge)&255u) c.paint(color,edge,w);
    }
    void stroke(unsigned edge,double w){c.paint(0,edge,w);}
    void dot(double x,double y,double r,unsigned color,unsigned edge=0,double w=0) {
        const double k=.55228475*r;
        start(x,y-r);
        bend(x+k,y-r,x+r,y-k,x+r,y);
        bend(x+r,y+k,x+k,y+r,x,y+r);
        bend(x-k,y+r,x-r,y+k,x-r,y);
        bend(x-r,y-k,x-k,y-r,x,y-r);
        fill(color,edge,w);
    }
    void flare(double x,double y,double w,double h,unsigned color) {
        start(x,y-h);
        bend(x+.14*w,y-.18*h,x+.18*w,y-.14*h,x+w,y);
        bend(x+.18*w,y+.14*h,x+.14*w,y+.18*h,x,y+h);
        bend(x-.14*w,y+.18*h,x-.18*w,y+.14*h,x-w,y);
        bend(x-.18*w,y-.14*h,x-.14*w,y-.18*h,x,y-h);
        fill(color);
    }
};

inline unsigned opacity(unsigned color,double value) {
    return (color&0xffffff00u) | (value<=0 ? 0u:value>=1 ? 255u:unsigned(value*255+.5));
}

template<class Canvas> inline void lightSource(Brush<Canvas> &b,double x,double y,
                                             double scale,unsigned color,double alpha) {
    for(int i=5;i>0;--i) {
        double q=(6-i)*.2;
        b.dot(x,y,i*scale,opacity(color,alpha*(.018+.40*q*q*q)));
    }
}

// A continuous quill stroke with two joins. Dust and tracer highlights
// sample the same curve, so each mote peels off the luminous stroke.
struct Filament {
    struct Point { double x,y; };
    Point p[10];
    Point at(double phase,double angle) const {
        const double u=3*std::clamp(phase,0.,1.);
        const int n=std::min(2,int(u));
        const Point *q=p+3*n;
        const double v=u-n,w=1-v;
        const double a=w*w*w,b=3*w*w*v,d=3*v*v*w,e=v*v*v;
        const double x=a*q[0].x+b*q[1].x+d*q[2].x+e*q[3].x;
        const double y=a*q[0].y+b*q[1].y+d*q[2].y+e*q[3].y;
        const double co=std::cos(angle),si=std::sin(angle);
        return {x*co-y*si,x*si+y*co};
    }

    template<class Canvas> void sweep(Brush<Canvas> &b,double start,double end,
                                      double angle, double width,double alpha,
                                      unsigned amber,unsigned gold) const {
        constexpr int count=42;
        Point path[count+1],normal[count+1];
        for(int i=0;i<=count;++i) path[i]=at(start+(end-start)*i/count,angle);
        for(int i=0;i<=count;++i) {
            const Point l=path[i?i-1:0],r=path[i<count?i+1:i];
            const double dx=r.x-l.x,dy=r.y-l.y,t=double(i)/count;
            const double f=width*std::sin(t*3.14159265)*(.45+1.25*t)
                          /std::sqrt(dx*dx+dy*dy+.000001);
            normal[i]={-dy*f,dx*f};
        }
        auto band=[&](double halfWidth,unsigned pigment,double intensity,double offset=0.) {
            b.start(path[0].x,path[0].y);
            auto edge=[&](int i,double w){
                const double r=w+offset*std::sin(i*.157+angle*3);
                b.line(path[i].x+r*normal[i].x,path[i].y+r*normal[i].y);
            };
            for(int i=1;i<=count;++i) edge(i,halfWidth);
            for(int i=count-1;i>0;--i) edge(i,-halfWidth);
            b.fill(opacity(pigment,alpha*intensity));
        };
        band(6.2,amber,.065);
        band(3.1,gold,.17);
        band(1.48,amber,.87);
        band(1.10,gold,.99);
        band(.50,0xfffee7ff,1.);
        band(.22,0xffe58bff,.87,3.1);
    }
};
} // namespace drawing

// Anchored at contact in screen space. Curves wind in different directions,
// forming a loose knot of gold with a longer tail lifted above the wand.
template<class Canvas> inline void spell(Canvas &c,double t,int seed,bool light) {
    if(!(t>=0 && t<1)) return;
    using drawing::opacity;
    using drawing::Filament;
    static constexpr Filament thread[]={
        {{{0,0},{-54,20},{-93,-58},{-45,-67},
             {3,-76},{-7,-12},{-52,-32},{-97,-52},{-58,-111},{16,-124}}},
        {{{0,0},{21,-75},{93,-86},{99,-48},
             {105,-10},{42,-17},{58,-55},{74,-93},{111,-80},{138,-34}}},
        {{{0,0},{-24,-16},{-90,1},{-82,38},
             {-74,75},{-2,58},{31,27},{64,-4},{90,18},{64,65}}},
        {{{0,0},{-7,45},{-64,5},{-57,-18},
             {-50,-41},{27,-21},{25,-62},{23,-103},{-63,-103},{-103,-72}}}
    };
    drawing::Brush<Canvas> b{c};
    const unsigned amber=light?0xbe5b06ff:0xe97b08ff;
    const unsigned gold=light?0xffb51bff:0xffbd26ff;
    constexpr unsigned cream=0xffe599ff, white=0xffffeeff;
    const double twist=.36*std::sin(seed*2.4)+.27*(t-.24);
    auto fade=[](double v) { v=std::clamp(v,0.,1.); return v*v*(3-2*v); };
    auto noise=[seed](unsigned key) {
        unsigned v=key*0x9e3779b9u+unsigned(seed)*0x53c487a9u;
        v=(v^(v>>16))*0x7feb352du; v=(v^(v>>15))*0x846ca68bu;
        return double(v^(v>>16))/4294967296.;
    };
    auto twinkle=[&](double x,double y,double r,double a){
        if(a<.015 || r<.1) return;
        b.dot(x,y,r*1.31,opacity(gold,.052*a));
        b.dot(x,y,r*.66,opacity(gold,.22*a));
        b.flare(x,y,r,r*1.52,opacity(amber,.92*a));
        b.flare(x,y,r*.89,r*1.36,opacity(cream,a));
        b.flare(x,y,r*.60,r*.88,opacity(white,a));
    };
    const double energy=(.55+.45*fade(t/.074))*(1-fade((t-.35)/.50));
    if(energy>.005) {
        // Small changes in opacity across the penumbra keep it soft on
        // dark surfaces without relying on platform blur filters.
        for(int k=28;k>0;--k) {
            const double q=k/28.;
            b.dot(0,0,53*q*energy,opacity(gold,.155*energy*std::exp(-4.7*q)));
        }
    }
    for(int i=0;i<4;++i) {
        const double age=t-i*.036;
        if(age<=0) continue;
        const double travel=std::min(1.,age/(.55+.11*noise(i)));
        const double end=travel*(1.78-.78*travel);
        const double start=fade((age-.077)/.691);
        const double alpha=fade(age/.053)*(1-fade((age-.31)/.46));
        if(end<=start || alpha<.004) continue;
        const double angle=twist+.30*(noise(i+7)-.5);
        thread[i].sweep(b,start,end,angle,(i==3?.71:1.48)*(.60+.40*alpha),alpha,amber,gold);
        const auto head=thread[i].at(end,angle);
        twinkle(head.x,head.y,(4.7+2*std::sin(22*age+i))*alpha,alpha);
    }
    // Motes are released along the curves, then decouple and settle under
    // gravity. Slightly different fall rates and orbital phases keep the
    // glitter moving after the bright stroke has burned away.
    for(unsigned i=0;i<104;++i) {
        double u=noise(i*5+30),v=noise(i*5+31),w=noise(i*5+32);
        const double loc=.08+.87*u;
        const unsigned lane=i%4;
        const double born=lane*.036+loc*.30+v*.08;
        const double age=(t-born)/(.48+.23*w);
        if(age<0 || age>=1) continue;
        auto p=thread[lane].at(loc,twist+.30*(noise(lane+7)-.5));
        double a=6.28318*noise(i*5+33)+(i%3==0?-1.:1.)*age*3.6;
        const double dist=(4+31*v)*(.32+age*.88);
        double x=p.x+dist*std::cos(a)+14*age*std::sin(5*u);
        double y=p.y+dist*std::sin(a)+age*(56*age-16);
        double r2=x*x+y*y;
        if(r2>146*146) {double s=146/std::sqrt(r2); x*=s; y*=s;}
        double flicker=.5+.5*std::sin(15*age+i*2.63+17*t);
        const double alpha=fade(age/.148)*(1-fade((age-.57)/.43))*(1-fade((t-.76)/.24));
        if(alpha<.012) continue;
        if(i%5==0) {
            twinkle(x,y,(2.1+5.9*w)*(.37+.79*flicker)*std::sqrt(alpha),alpha*(.58+.42*flicker));
        } else {
            const double r=(.56+noise(i*5+34)*1.22)*(.64+.49*flicker)*std::sqrt(alpha);
            const double f=alpha*(.44+.56*flicker);
            b.dot(x,y,r*2.58,opacity(gold,.14*f));
            b.dot(x,y,r,opacity(amber,f));
            b.dot(x,y,r*.73,opacity(i%2?cream:white,f));
        }
    }
    if(energy>.004) {
        const double size=energy*(.90+.10*std::sin(26*t-.86));
        for(int k=16;k>0;--k) {
            const double q=k/16.;
            b.dot(0,0,21*q*size,opacity(cream,.29*size*(1-q)*(1-q)));
        }
        b.flare(0,0,27*size,35*size,opacity(gold,energy));
        b.flare(0,0,20*size,31*size,opacity(white,energy));
        b.dot(0,0,5*size,opacity(white,energy));
    }
}
} // namespace pointly
