#include "../Core/Pointer.hpp"
#include "../Core/Sound.hpp"
#include "../Windows/Preferences.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

namespace {
struct Probe {
    int shapes=0, sticks=0,points=0,images=0;
    double x=0, y=0, lastWidth=0;
    pointly::Rect bounds;
    pointly::ImagePose pose{};
    void image(const pointly::ImagePose& p) {
        assert(p.w>0 && p.h>0 && p.opacity>0 && p.opacity<=1);
        pose=p;
        ++images;
        for(double x:{0.,1.})for(double y:{0.,1.}){
            const double dx=(x-p.hotX)*p.w*(p.mirror?-1.:1.),dy=(y-p.hotY)*p.h;
            move(p.x+dx*std::cos(p.angle)-dy*std::sin(p.angle),
                 p.y+dx*std::sin(p.angle)+dy*std::cos(p.angle));
        }
    }
    void begin(){}
    void move(double u,double v){
        assert(std::isfinite(u) && std::isfinite(v));
        assert(u>=bounds.left && u<=bounds.right && v>=bounds.top && v<=bounds.bottom);
        x=u; y=v; points++;
    }
    void line(double a,double b){move(a,b);}
    void curve(double,double,double,double,double a,double b){move(a,b);}
    void close(){}
    void paint(unsigned fill,unsigned stroke,double width){
        assert(fill || stroke);
        assert(std::isfinite(width) && width>=0);
        shapes++;
    }
    void stick(double a,double b,double u,double v,double width,unsigned color){
        assert(width>0 && (color&255));
        move(a,b); move(u,v);
        sticks++;lastWidth=width;
    }
};
void renderTests(){
    for(int style=0;style<10;style++) for(int step=0;step<5;step++)
    for(int mask=0;mask<8;mask++){
        pointly::Options o{style,(mask&1)>0,(mask&2)>0,(mask&4)>0,step*.25};
        pointly::Motion m;
        m.show(true,0);
        int plain=0;
        for(int f=1;f<245;f++){
            double t=f/120.;
            if (f==70 || f==91 || f==103 || f==121 || f==144) m.click(t,style,705,436);
            m.step(t,900+880*std::sin(t*13),599+580*std::cos(t*15),1800,1200,false);
            Probe c;
            c.bounds=pointly::bounds(m,o);
            pointly::draw(c,m,o);
            if(f==65) plain=c.shapes;
            assert(!c.images); // A default pointer is visible before the first import.
            assert(c.shapes>0 && c.points>0 && c.sticks==int(o.stick && style<7));
            if (style<4 && f>65) assert((c.shapes>plain) == (o.flashes && m.flash<1));
            if (style<8 && f==104) assert(m.flash<1 && m.press>0);
            if (style<8 && f==162) assert(m.burstLevel==3 && m.flash<1);
        }
        if(style==8){
            assert(m.sequence==5 && m.flash==1);
            for(auto cast:m.casts) {
                assert(cast.x==705 && cast.y==436);
                assert(cast.progress>0 && cast.progress<1);
            }
            m.click(2.04,style,-90,720);
            m.step(2.045,766,431,1800,1200,false);
            Probe magic,normal;
            magic.bounds=normal.bounds=pointly::bounds(m,o);
            pointly::draw(magic,m,o);
            bool flashes=o.flashes;
            o.flashes=false;
            pointly::draw(normal,m,o);
            assert((magic.shapes>normal.shapes)==flashes);
            m.resetDisplay();
            for(auto cast:m.casts) assert(cast.progress==1);
        }
        m.show(false,2.05);
        m.step(2.08,80,60,1800,1200,false);
        const double partial=m.alpha;
        assert(partial>0 && partial<1);
        m.show(true,2.08);
        m.step(2.08,80,60,1800,1200,false);
        assert(std::abs(m.alpha-partial)<1e-8);
        m.show(false,2.12);
        m.step(2.4,0,0,1800,1200,false);
        assert(!m.active());
        Probe c;
        pointly::draw(c,m,o);
        assert(c.shapes==0 && c.sticks==0);
    }
    std::puts("Pointer: 400 style, size, color, flash and stick combinations. Rapid taps and reversal passed.");
}
void imageTests() {
    using namespace pointly;
    int poses=0;
    for(int angle=-180;angle<=180;angle+=15) for(bool mirrored:{false,true})
    for(double sx:{0.,.14,.5,1.}) for(double sy:{0.,.05,.5,1.}) for(double ratio:{.2,1.,5.}){
        Options o{imageID};
        o.image={ratio*120,120,320,sx,sy,.43,double(angle),mirrored,true,true};
        Motion m;
        m.show(true,0);m.step(.8,136,290,1400,900,false);
        auto render=[&](){
            Probe c;
            c.bounds=bounds(m,o);
            draw(c,m,o);
            assert(c.images==1 && c.sticks==0);
            assert(c.pose.x==m.x && c.pose.y==m.y && c.pose.mirror==mirrored);
            assert(c.pose.hotX==sx && c.pose.hotY==sy);
            assert(std::abs(c.pose.w/c.pose.h-ratio)<1.e-9 && std::abs(c.pose.opacity-.43)<1.e-9);
            assert(std::abs(c.pose.angle-angle*std::acos(-1.)/180)<1.e-9);
            return c;
        };
        auto rest=render();
        assert(rest.shapes==0 && std::max(rest.pose.w,rest.pose.h)==320);
        m.click(.8,imageID,136,290);
        m.step(.858,500,501,1400,900,false);
        auto pressed=render();
        assert(pressed.shapes==2 && pressed.pose.w<rest.pose.w && pressed.bounds.left<136);
        o.image.press=o.image.ring=false;
        auto plain=render();
        assert(plain.pose.w==rest.pose.w && plain.shapes==0);
        m.step(1.13,500,501,1400,900,false);
        assert(!m.step(1.18,500,501,1400,900,false));
        Probe thumb;
        thumb.bounds={0,0,64,64};
        icon(thumb,imageID,false,32,32,50,o.image);
        assert(thumb.images==1 && !thumb.pose.mirror && !thumb.pose.angle && thumb.pose.opacity==1);
        ++poses;
    }
    std::printf("PNG: %d transformations, pinned hotspot, aspect, opacity, independent effects and idle passed.\n",poses);
}
void slashTests(){
    pointly::Motion m;
    pointly::Options o{pointly::swordID,true,false,true,.5};
    m.show(true,0); m.step(.5,200,300,1400,900,false);
    const pointly::Layout rest(m,o);
    m.click(.5,pointly::swordID,200,300);
    m.step(.555,200,300,1400,900,false);
    assert(m.slash.swing()<-.92);
    m.step(.66,200,300,1400,900,false);
    assert(m.slash.swing()>1.04);
    const pointly::Layout end(m,o);
    const double grip=end.length*pointly::Slash::grip/100.;
    assert(std::abs(end.x+grip*std::sin(end.angle)-rest.x-grip*std::sin(rest.angle))<1e-6);
    assert(std::abs(end.y+grip*std::cos(end.angle)-rest.y-grip*std::cos(rest.angle))<1e-6);
    m.step(.68,970,620,1400,900,false);
    assert(m.slash.x==200 && m.slash.y==300);
    Probe arc,plain;
    arc.bounds=pointly::bounds(m,o);
    pointly::draw(arc,m,o);
    o.flashes=false;
    plain.bounds=pointly::bounds(m,o);
    pointly::draw(plain,m,o);
    assert(arc.shapes>plain.shapes+6 && plain.bounds.left>350 && arc.bounds.left<200);
    assert(m.step(.85,970,620,1400,900,false) && m.slash.progress==1 && m.slash.swing()==0);
    m.click(1,pointly::swordID);
    m.resetDisplay();
    assert(m.slash.progress==1);
    std::puts("Sword: grip pivot, anchored cut, visibility toggle, arc clearance and recovery passed.");
}
struct SpellProbe : Probe {
    int gold=0, highlights=0;
    void paint(unsigned fill,unsigned stroke,double width) {
        Probe::paint(fill,stroke,width);
        const unsigned red=fill>>24, green=(fill>>16)&255, blue=(fill>>8)&255;
        if((fill&255)<20) return;
        if(red>182 && red>green && green>blue+48) ++gold;
        if(red>240 && green>225 && blue>180) ++highlights;
    }
};
void spellTests(){
    for(bool light:{true,false}) for(int seed=0;seed<360;seed+=9){
        SpellProbe glow,dust,end;
        glow.bounds=dust.bounds=end.bounds={-170,-170,170,170};
        pointly::spell(glow,.38,seed,light);
        pointly::spell(dust,.69,seed,light);
        pointly::spell(end,1.,seed,light);
        assert(glow.gold>16 && glow.highlights>6 && dust.gold>1 && end.shapes==0);
    }
    pointly::Motion m;
    m.show(true,0); m.step(.5,320,240,1400,900,false);
    m.click(.5,pointly::wandID,320,240);
    const auto &cast=m.casts[1];
    assert(cast.progress==0);
    for(int step=1;step<=136;++step){
        assert(m.step(.5+step*.01,720,550,1400,900,false) || cast.progress==1);
        assert(cast.x==320 && cast.y==240);
        if(step<135) assert(cast.progress>0 && cast.progress<1);
    }
    assert(cast.progress==1);
    assert(!m.step(1.87,720,550,1400,900,false));
    std::puts("Wand: golden trails, highlights, fixed contact, independent timing, final frame and idle passed.");
}
void audioTests(){
    assert(pointly::sound(-1,1).empty() && pointly::sound(0,0).empty());
    for(int effect=0;effect<=12;++effect){
        auto a=pointly::sound(effect,1);
        auto b=pointly::sound(effect,.5);
        assert(a.size()>1000 && a.size()==b.size() && !std::memcmp(a.data(),"RIFF",4));
        assert(desktop::pcmAtVolume(a,50)==b);
        assert(a[44]==0 && a[45]==0 && a.back()==0 && a[a.size()-2]==0);
        if(effect==14) {
            assert(a.size()==44+74088*2);
            int peak=0;
            for(size_t i=44;i<a.size();i+=2)
                peak=std::max(peak,std::abs(int(int16_t(a[i] | (int(a[i+1])<<8)))));
            assert(peak>15000 && peak<19200);
        }
        if(effect==12){
            assert(a.size()==44+105840*2);
            int peak=0,step=0,last=0;
            for(size_t i=44;i<a.size();i+=2) {
                const int sample=int16_t(a[i] | int(a[i+1])<<8);
                peak=std::max(peak,std::abs(sample));
                step=std::max(step,std::abs(sample-last)); last=sample;
                if(i<44+440 || i>a.size()-4400) assert(std::abs(sample)<500);
            }
            assert(peak==7008 && step<8000);
        }
        a[43]=255;
        assert(desktop::pcmAtVolume(a,60).empty());
    }
    assert(pointly::sound(13,1).empty() && pointly::sound(14,1).empty());
    desktop::Preferences p;
    assert(p.valid() && !p.unique(desktop::Toggle,p.keys[desktop::Quit]));
    p.style=8;
    assert(p.valid());
    p.style=9;
    assert(p.valid());
    p.style=10;
    assert(!p.valid());
    std::puts("Audio: 13 effects, volume scaling, malformed WAV and Windows preferences passed.");
}
}
int main(){renderTests();imageTests();slashTests();spellTests();audioTests();}
