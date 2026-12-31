#pragma once
#include <algorithm>
#include <cmath>
#include "Art.hpp"
#include "Slash.hpp"
#include "Image.hpp"

namespace pointly {
inline constexpr int swordID=7, wandID=8;
inline constexpr double spellDuration=1.35;
struct Options {
    int style=0;
    bool stick=true, light=false, flashes=true;
    double size=.5;
    ImageOptions image{};
};
struct Rect { double left,top,right,bottom; };
inline double clamp01(double x) {return std::clamp(x,0.,1.);}
inline double sqr(double x) { return x*x; }
inline double lengthFor(double size) {
    return 104.*std::pow(1.515,4*clamp01(size)-2.);
}

// Times are monotonic seconds. Coordinates are logical points measured from
// the upper-left of the display with the cursor. No accumulated frame count.
struct Motion {
    double x=0,y=0,angle=0,alpha=0,enter=0,press=0,flash=1;
    int kind=0, burstLevel=0;
    // A few independent spells can coexist during fast clicks. Each stays
    // fixed at its contact point, even when the wand has already moved on.
    struct Cast { double birth=-10,x=0,y=0,progress=1; int seed=0; };
    Cast casts[3]{};
    int sequence=0;
    Slash slash{};
    double pulse=1, clickedX=0, clickedY=0;
    void resetDisplay() {
        previous=impact=pending=tapped=-10;
        flash=1; press=0;
        for(auto &cast:casts) cast=Cast{};
        slash=Slash{}; pulse=1;
    }
    double impact=-10, pending=-10, flashX=0, flashY=0;
    double duration() const { return kind==0?.115:(kind==1?.130:.140); }
    void land(double time) {
        impact=time; burstLevel=kind-1; pending=-10;
        flashX=x; flashY=y;
    }
    bool visible=false;
    double previous=-10, change=-10, tapped=-10, startAlpha=0, startEnter=0;
    double anchor=0, lastW=0,lastH=0;

    bool active() const { return visible || alpha>0; }
    void show(bool on, double now) {
        if(on==visible) return;
        change=now; visible=on; startAlpha=alpha;
        startEnter=on && alpha==0 ? 1 : enter;
        if(!on) resetDisplay();
        if(on && !alpha) previous=-10;
    }
    void click(double now,int style=0) {click(now,style,x,y);}
    void click(double now,int style,double px,double py) {
        if(!visible) return;
        pulse=1;
        if(style==imageID) {
            pending=impact=-10; flash=1; kind=0; tapped=now;
            clickedX=px; clickedY=py;
            pulse=0;
            return;
        }
        if(style==swordID) {
            slash.advance(now);
            slash={now,px,py,.26+.65*angle,0,slash.swing()};
        } else slash=Slash{};
        if(style==wandID) {
            sequence=(sequence+1)%360;
            casts[sequence%3]={now,px,py,0,sequence};
            pending=impact=-10; flash=1; kind=0; tapped=now;
            return;
        }
        if(pending>0) land(std::min(now,pending));
        kind=now-tapped<.36 ? std::min(4,kind+1) : 0;
        tapped=now;
        if(kind>0) pending=tapped+duration();
    }
    bool step(double now,double px,double py,double w,double h,bool pressed) {
        const double dt=now-previous;
        const bool moved=(x!=px || y!=py || w!=lastW || h!=lastH);
        // Follow the hotspot exactly. The hand pivots towards a point below
        // the display. Only its horizontal anchor has inertia (clip 2).
        const double target=std::min(px+.30*w,w*1.052);
        if(dt<0 || dt>.17 || w!=lastW || h!=lastH) anchor=target;
        else anchor+=(target-anchor)*(1-std::exp(-dt/.10467));
        if(std::abs(anchor-target)<.03) anchor=target;
        previous=now; x=px; y=py; lastW=w; lastH=h;
        const double oldAngle=angle,oldEnter=enter,oldPress=press,oldFlash=flash,oldAlpha=alpha;
        angle=std::clamp(std::atan2(anchor-px,h*1.12-py),.02,1.40);
        double t=std::max(0.,now-change);
        // Measured in clip 3. Only the reveal moves. Keep partial opacity
        // if the user reverses direction before a transition has completed.
        if(visible){
            alpha=1-(1-startAlpha)*sqr(clamp01(1-t/.085));
            enter=startEnter*(sqr(clamp01(1-t/.17))
                  - (t>.13 && t<.31 ? .025*sqr(std::sin((t-.13)*17.45329252)) : 0.));
        } else {
            alpha=startAlpha*sqr(clamp01(1-t/.09));
            enter=startEnter;
        }
        double age=std::max(0.,now-tapped);
        // Lift and release, including very brief clicks between refreshes.
        if(pending>0 && now>=pending) land(pending);
        double phase=clamp01(age/duration());
        press=phase<1 ? std::sin(3.14159265359*(phase-.06*std::sin(phase*3.14159265359))) : 0;
        if(pressed && age<.01) press=std::max(press,.08);
        flash=clamp01((now-impact)/.130);
        bool magic=false;
        for(auto &cast:casts) if(cast.progress<1) {
            cast.progress=clamp01((now-cast.birth)/spellDuration);
            magic=true;
        }
        const bool pulsing=pulse<1;
        if(pulsing) pulse=clamp01(age/.32);
        return slash.advance(now) || pulsing || magic || moved || oldAngle!=angle || oldEnter!=enter || oldPress!=press ||
               oldFlash!=flash || oldAlpha!=alpha;
    }
};

// Affine adapter for the same cubic Bezier paths on Quartz and GDI+.
template<class C> struct Transform {
    C &c;
    double dx,dy,a,b,scale,alpha;
    Transform(C &canvas,double x,double y,double angle,double units,double opacity)
        :c(canvas),dx(x),dy(y),a(units*std::cos(angle)),b(units*std::sin(angle)),scale(units),alpha(opacity){}
    double X(double x,double y) const {return dx+a*x+b*y;}
    double Y(double x,double y) const {return dy-b*x+a*y;}
    void begin() {c.begin();}
    void move(double x,double y) {c.move(X(x,y),Y(x,y));}
    void line(double x,double y) {c.line(X(x,y),Y(x,y));}
    void curve(double x,double y,double u,double v,double i,double j) {
        c.curve(X(x,y),Y(x,y),X(u,v),Y(u,v),X(i,j),Y(i,j));
    }
    void close() {c.close();}
    unsigned fade(unsigned color) const {
        return (color & ~255u) | unsigned((color & 255)*alpha+.5);
    }
    void paint(unsigned fill,unsigned stroke,double width) {c.paint(fade(fill),fade(stroke),width*scale);}
};

struct Layout {
    double x,y,length,stickEnd,angle;
    Layout(const Motion &m,const Options &o) :
        x(m.x+12*m.enter), y(m.y+8*m.enter),
        length(lengthFor(o.size)*(1-.025*m.enter)),stickEnd(0),angle(m.angle) {
        if(o.style==imageID){
            // During reveal, rotation and press the chosen pixel stays put.
            x=m.x; y=m.y; angle=0;
            length=std::clamp(o.image.size,24.,320.)*(1.-.04*m.enter)*(1.-(o.image.press?.11*m.press:0.));
            return;
        }
        if(o.style==swordID) {
            length*=1.35;
            angle=.26+.65*m.angle;
            const double turn=m.slash.swing();
            const double radius=length*Slash::grip/100.;
            x+=radius*(std::sin(angle)-std::sin(angle+turn));
            y+=radius*(std::cos(angle)-std::cos(angle+turn));
            angle+=turn;
            return;
        }
        if(o.style==wandID) {
            angle=.26+.65*m.angle+.17*m.press;
            length*=1.72*(1-.05*m.press);
            return;
        }
        int level=std::min(m.kind,3);
        constexpr double lift[]={.18,.30,.42,.59}, flex[]={.10,.15,.20,.26};
        double delta=m.press*lift[level]*length;
        x+=std::cos(angle)*delta;
        y-=std::sin(angle)*delta;
        angle-=m.press*lift[level]*.157;
        length*=1+m.press*flex[level];
        stickEnd=6.75*length;
    }
};
inline Rect bounds(const Motion &m,const Options &o) {
    Layout g(m,o);
    if(o.style==imageID) {
        // A tight transformed rectangle keeps the layered window small even
        // for a corner hotspot on a long, narrow or rotated PNG.
        Rect rect{g.x-3,g.y-3,g.x+31,g.y+36};
        if(o.image.available()){
            auto p=imagePose(o.image,g.x,g.y,g.length,m.alpha);
            const double co=std::cos(p.angle),si=std::sin(p.angle);
            const double dx=p.w*(p.mirror?-1.:1.);
            const double x=p.x-p.hotX*dx*co+p.hotY*p.h*si;
            const double y=p.y-p.hotX*dx*si-p.hotY*p.h*co;
            const double u=co*dx,v=si*dx,a=-si*p.h,b=co*p.h;
            rect={x+std::min(0.,u)+std::min(0.,a)-3,y+std::min(0.,v)+std::min(0.,b)-3,
                  x+std::max(0.,u)+std::max(0.,a)+3,y+std::max(0.,v)+std::max(0.,b)+3};
        }
        if(o.image.ring && m.pulse<1) {
            rect.left=std::min(rect.left,m.clickedX-36.);
            rect.top=std::min(rect.top,m.clickedY-36.);
            rect.right=std::max(rect.right,m.clickedX+36.);
            rect.bottom=std::max(rect.bottom,m.clickedY+36.);
        }
        return {std::floor(rect.left),std::floor(rect.top),std::ceil(rect.right),std::ceil(rect.bottom)};
    }
    double radius=1.17*g.length+3;
    double end=o.stick?g.stickEnd:0, margin=g.length*.26+4;
    Rect b{std::floor(g.x-std::max(radius,-end*std::sin(g.angle)+margin)),std::floor(g.y-radius),
        std::ceil(g.x+std::max(radius,end*std::sin(g.angle)+margin)),
        std::ceil(g.y+std::max(radius,end*std::cos(g.angle)+margin))};
    if(o.flashes && o.style==swordID) {
        if(m.slash.progress<1) {
            const double r=1.35*lengthFor(o.size)*1.08+4;
            b.left=std::min(b.left,std::floor(m.slash.x-r)); b.top=std::min(b.top,std::floor(m.slash.y-r));
            b.right=std::max(b.right,std::ceil(m.slash.x+r)); b.bottom=std::max(b.bottom,std::ceil(m.slash.y+r));
        }
    } else if(o.flashes && o.style==wandID) {
        const double r=1.74*lengthFor(o.size)+4;
        for(const auto &cast:m.casts) if(cast.progress<1) {
            b.left=std::min(b.left,std::floor(cast.x-r)); b.right=std::max(b.right,std::ceil(cast.x+r));
            b.top=std::min(b.top,std::floor(cast.y-r)); b.bottom=std::max(b.bottom,std::ceil(cast.y+r));
        }
    } else if(o.flashes && m.flash<1) {
        const double r=1.58*lengthFor(o.size)+3;
        b.left=std::min(b.left,std::floor(m.flashX-r)); b.top=std::min(b.top,std::floor(m.flashY-r));
        b.right=std::max(b.right,std::ceil(m.flashX+r)); b.bottom=std::max(b.bottom,std::ceil(m.flashY+r));
    }
    return b;
}

template<class C> void draw(C &c,const Motion &m,const Options &o,double ox=0,double oy=0,double scale=1){
    if(m.alpha<=0) return;
    Layout g(m,o);
    if(o.style==imageID) {
        const double hx=ox+g.x*scale,hy=oy+g.y*scale;
        if(o.image.available()) c.image(imagePose(o.image,hx,hy,g.length*scale,m.alpha));
        else custom::fallback(c,hx,hy,scale,m.alpha);
        if(o.image.ring) custom::pulse(c,ox+m.clickedX*scale,oy+m.clickedY*scale,scale,m.pulse,m.alpha);
        return;
    }
    int style=std::clamp(o.style,0,wandID);
    Transform<C> path(c,ox+g.x*scale,oy+g.y*scale,g.angle,scale*g.length/100.,m.alpha);
    if(o.flashes && style==swordID) {
        if(m.slash.progress<1) {
            Transform<C> arc(c,ox+scale*m.slash.x,oy+scale*m.slash.y,m.slash.angle,
                             scale*lengthFor(o.size)*.0135,m.alpha);
            cut(arc,m.slash,o.light);
        }
    } else if(o.flashes && style==wandID) {
        for(const auto &cast:m.casts) if(cast.progress<1) {
            Transform<C> sky(c,ox+scale*cast.x,oy+scale*cast.y,0,scale*lengthFor(o.size)/100.,m.alpha);
            spell(sky,cast.progress,cast.seed,o.light);
        }
    } else if(o.flashes && m.flash<1) {
        Transform<C> rays(c,ox+scale*m.flashX,oy+scale*m.flashY,0,scale*lengthFor(o.size)/100.,m.alpha);
        burst(rays,m.burstLevel,o.light,m.flash);
    }
    if(o.stick && style<swordID) {
        double x=stickX(style),y=stickY(style);
        c.stick(path.X(x,y),path.Y(x,y),path.X(x,675),path.Y(x,675),path.scale*16.7,
                path.fade(o.light?0xffffffffu:0x000000ffu));
    }
    const double gleam=style==swordID ? Slash::ease((m.slash.progress-.16)/.13)
                                     *(1-Slash::ease((m.slash.progress-.37)/.24)) : m.press;
    art(path,style,o.light,gleam);
}
template<class C> void icon(C &c,int style,bool light,double cx,double cy,double length,const ImageOptions& image={}) {
    if(style==imageID) {
        if(image.available()) c.image(imagePose(image,cx,cy,length,1.,true));
        else custom::placeholder(c,cx,cy,length);
        return;
    }
    if(style>=swordID) length*=1.075;
    const double angle=style>=swordID ? .69:.46, f=(style==3?.42:(style==1?.44:.49));
    Transform<C> path(c,cx-std::sin(angle)*length*f,cy-std::cos(angle)*length*f,angle,length*.01,1);
    art(path,style,light,0);
}
}
