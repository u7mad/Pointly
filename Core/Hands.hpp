#pragma once
#include "Spell.hpp"

namespace pointly::drawing {

// The facets on the articulated hand share a chamfer and one directional
// highlight. No font glyphs, bitmaps or off-screen surfaces are required.
template<class Canvas> inline void plate(Brush<Canvas> &b,double x,double y,
        double w,double h,double k,unsigned fill,unsigned edge,double lineWidth) {
    b.start(x+k,y); b.line(x+w-k,y); b.line(x+w,y+k); b.line(x+w,y+h-k);
    b.line(x+w-k,y+h); b.line(x+k,y+h); b.line(x,y+h-k); b.line(x,y+k);
    b.fill(fill,edge,lineWidth);
}

template<class Canvas> inline void robot(Canvas &c,bool light,double press) {
    Brush<Canvas> b{c};
    const unsigned shell=light?0x405391ff:0xe7f2faff;
    const unsigned rim=light?0xe7fdffff:0x101c35ff;
    const unsigned edge=0x121b30ff;
    const unsigned bevel=light?0x252853ff:0x8fa7c2ff;
    const unsigned high=light?0x8caaf9ff:0xffffffffu;
    const unsigned amber=light?0xfd6393ff:0xff7c27ff;
    const unsigned signal=light?0x8cffe0ff:0x19e0f6ff;

    // Pistons and knuckle boots, drawn behind the armour.
    plate(b,-6,9,12,42,4,0x273b56ff,rim,2);
    plate(b,-6,74,32,18,3,0x36415bff,rim,2.1);
    for(int i=0;i<3;++i){
        double y=78.9+3.6*i;
        b.start(-4.3,y); b.line(24,y); b.stroke(edge,1.9);
        b.start(-1.3,y-.45); b.line(4,y-.45); b.stroke(0xabceedff,1.1);
    }
    // Index cap. A short lamp at the end lights up on contact.
    plate(b,-7.2,1.16,14.4,16.45,4.3,shell,rim,2.32);
    b.start(1,2.28); b.line(6.2,6); b.line(6.2,13.1);
    b.line(2.8,16.5); b.line(.2,16.5); b.line(2,12.65);
    b.line(2,5.6); b.fill(bevel);
    b.start(-4.62,10.5); b.line(-4.62,6.83); b.line(-2.29,4.1); b.stroke(high,1.22);
    plate(b,-4.42,10,8.84,4.52,1.5,press>.01?signal:amber,edge,1.25);
    if(press>.01) lightSource(b,0,11.85,1.7,signal,press);
    b.start(-3.6,19.75); b.line(3.6,19.75); b.stroke(0x8ab3e2ff,1.1);
    plate(b,-7.25,21.9,14.5,16.7,3.49,shell,rim,2.1);
    b.start(1,22.9); b.line(4,22.9); b.line(6.2,25.8); b.line(6.2,35);
    b.line(3.88,37.8); b.line(.1,37.8); b.line(2.6,34.1); b.line(2.6,25.1);
    b.fill(bevel);
    b.start(-3.5,25.42); b.line(-3.5,33.5); b.stroke(high,1.3);
    b.dot(0,30,3.84,0x465d78ff,edge,1.17);
    b.dot(0,30,1.6,0xa1c4daff);
    // Proximal thumb and outer shell.
    b.start(-14,50.93); b.line(-6,46.1); b.line(2,56.5);
    b.line(-6,68.1); b.line(-16.3,59.24); b.fill(0x28344fff,rim,2.1);
    b.start(-25.66,43.14); b.line(-17.48,42.4); b.line(-8.58,49.3);
    b.line(-9.42,56.43); b.line(-15.91,62.63); b.line(-27.15,53.7);
    b.line(-28.2,47.4); b.fill(shell,rim,2.23);
    b.start(-26.43,50.09); b.line(-15.2,56.2); b.line(-10.32,53.23);
    b.line(-10.48,56); b.line(-16.12,61.12); b.line(-26.12,53.1); b.fill(bevel);
    b.start(-17.98,44.45); b.line(-23.52,45.12); b.line(-25.4,47.64); b.stroke(high,1.35);
    b.start(-11.08,53.1); b.line(-6,42.14); b.line(29.4,42.14);
    b.line(39.13,51.1); b.line(37,70.3); b.line(26.4,80.18);
    b.line(-4.7,80.18); b.line(-12.01,72.31); b.line(-15.2,62.26);
    b.fill(shell,rim,2.32);
    b.start(26.58,47.24); b.line(37.9,51.6); b.line(35.86,69.97);
    b.line(26.2,79.12); b.line(-4.14,79.12); b.line(-8.62,74.26);
    b.line(21.6,74.26); b.line(26.51,69.66); b.fill(bevel);
    b.start(-9.24,60.76); b.line(-11.32,64.31); b.line(-9.11,70.44); b.stroke(high,2.4);
    // Raised digits grip the front edge of the back plate.
    for(int i=0;i<3;++i) {
        const double x=6.15+i*11.73, y=35.6+3.8*i, height=19.4-i*1.83;
        plate(b,x,y,11.81,height,3.41,shell,rim,2.01);
        b.start(x+2.04,y+height-4.76); b.line(x+7.59,y+height-4.76);
        b.line(x+7.59,y+.99); b.line(x+10.86,y+3.73); b.line(x+10.86,y+height-3.56);
        b.line(x+8.08,y+height-1); b.line(x+3.87,y+height-1); b.fill(bevel);
        b.start(x+2.93,y+4.23); b.line(x+6.7,y+4.23); b.stroke(high,1.39);
        b.start(x+2.51,y+height-5.27); b.line(x+8.53,y+height-5.27); b.stroke(edge,1.52);
    }
    // Battery readout in an inset, dark blue window.
    plate(b,-4.54,58.1,30.63,15.67,4.9,0x15203cff,edge,1.5);
    for(int i=0;i<3;++i) {
        const double x=.6+i*6.7;
        b.start(x+2.52,61.8); b.line(x+6.36,61.8); b.line(x+3.47,69.96);
        b.line(x-.32,69.96); b.fill(i<2 || press>.1?signal:amber);
    }
    b.dot(30.69,65.35,2.45,0x596b87ff,edge,1.14);
    b.start(29.76,66.28); b.line(31.62,64.42); b.stroke(high,1.02);
    plate(b,-10.06,86.18,40.12,12.65,3.62,shell,rim,2.34);
    b.start(13.5,87.51); b.line(23.7,87.51); b.line(18.2,97.6); b.line(8,97.6);
    b.fill(amber);
    b.start(3.86,87.51); b.line(8.05,87.51); b.line(2.6,97.6); b.line(-1.59,97.6);
    b.fill(bevel);
    b.start(-5.7,90.3); b.line(-3.25,90.3); b.stroke(high,1.51);
    b.start(21.95,94.45); b.line(25.96,94.45); b.stroke(edge,1.47);
}

// A fabric seam around the rim and a varsity numeral on the back give the
// foam finger its characteristic silhouette even at menu-bar size.
template<class Canvas> inline void foam(Canvas &c,bool light) {
    Brush<Canvas> b{c};
    const unsigned edge=light?0xfffff5ff:0x461231ff;
    const unsigned face=light?0x3743d7ff:0xf73142ff;
    const unsigned seam=light?0xd2e4ffff:0xffecd6ff;
    const unsigned dark=light?0x1b1b81ff:0xae0d36ff;
    const unsigned bright=light?0x738fffff:0xff8965ff;
    b.start(-1.73,1.3);
    b.bend(4.3,.42,9.37,4.37,9.78,10.4);
    b.line(10.51,31.4);
    b.bend(14.4,28.84,21.1,29.1,24.17,35.05);
    b.bend(30.46,32.28,36.12,36.45,36.91,41.28);
    b.bend(43.17,41.42,46.83,46.63,46.24,54.16);
    b.line(44.58,65.4); b.bend(43.41,74.51,36.04,80.6,32.6,83.2);
    b.line(34.8,94.95); b.bend(35.19,97.1,33.17,98.73,30.43,98.73);
    b.line(-10.73,98.73); b.bend(-13.2,98.73,-14.7,96.72,-14.32,94.62);
    b.line(-12.13,83.46);
    b.bend(-19.54,79.8,-23.71,70.8,-31.08,60.1);
    b.bend(-40.29,46.26,-27.86,35.38,-17.03,44.7);
    b.line(-12.25,49.24); b.line(-11.02,10.92);
    b.bend(-10.8,5.32,-7.6,1.72,-1.73,1.3);
    b.fill(face,edge,2.6);
    // Right and lower bevel.
    b.start(3.38,3.74); b.bend(8.71,6.49,8.36,12.66,8.4,19.6);
    b.line(9.21,33.25); b.line(5.54,36.73);
    b.line(4.9,13.06); b.bend(4.83,8.74,4.42,5.04,3.38,3.74); b.fill(dark);
    b.start(42.1,45.28); b.bend(48.48,54.31,42.28,73.52,31.02,81.78);
    b.line(33.35,96.27); b.line(-12.36,96.73); b.line(-11.79,91.98);
    b.line(26.29,91.8); b.line(24.71,80.18); b.bend(39.1,70.01,41.51,62.43,42.1,45.28);
    b.fill(dark);
    b.start(-30.76,57.14); b.line(-9.67,80.94);
    b.line(-11.52,82.3); b.bend(-17.84,78.17,-22.69,69.83,-30.76,57.14); b.fill(dark);
    b.start(-6.36,32.17); b.line(-5.47,11.84);
    b.bend(-5.28,8.52,-4.01,6.85,-1,6.35); b.stroke(bright,3.04);
    b.start(-29.32,51.25); b.bend(-28.87,46.09,-24.57,45.51,-21.02,48.31);
    b.stroke(bright,2.83);
    // Continuous contrasting piping travels over all four knuckles.
    b.start(-8.59,83.38); b.bend(-15.03,80.33,-19.75,72.44,-29.64,58.21);
    b.bend(-37.12,47.36,-27.26,38.42,-18.17,47.41);
    b.line(-9.66,56.05); b.line(-8.3,11.25);
    b.bend(-7.86,2.34,6.27,1,6.81,11.04); b.line(7.5,37.64);
    b.bend(10.37,30.69,21.55,30.14,22.62,39.39);
    b.bend(27.36,33.17,34.6,37.64,34.28,44.48);
    b.bend(45.26,40.85,47.85,67.38,29.01,81.47);
    b.line(31.7,95.6); b.line(-11,95.6); b.line(-8.59,83.38);
    b.move(7.5,37.6); b.line(7.5,41.21);
    b.move(22.6,39.4); b.line(22.6,43.79);
    b.move(34.28,44.47); b.line(34.28,48.16);
    b.stroke(seam,1.78);
    b.start(-9.01,84.66); b.line(29.38,84.66); b.move(-10.37,89.76); b.line(30.76,89.76);
    b.stroke(seam,1.87);
    // Chamfered block number with an offset extrusion.
    for(int layer=1;layer>=0;--layer) {
        const double x=layer*1.67,y=layer*2.17;
        b.start(x-.4,51.3+y); b.line(9+x,45.5+y); b.line(18.26+x,45.5+y);
        b.line(18.26+x,71.2+y); b.line(23.65+x,71.2+y); b.line(23.65+x,78.2+y);
        b.line(.29+x,78.2+y); b.line(.29+x,71.2+y); b.line(6.43+x,71.2+y);
        b.line(6.43+x,56.33+y); b.line(-.4+x,60.13+y);
        b.fill(layer?edge:0xfff9edff,dark,1.38);
    }
    for(int side=-1;side<=1;side+=2){
        double x=11.24+side*17.95,y=61.43;
        b.start(x,y-5.7);
        for(int i=1;i<10;++i) {
            double a=i*.62831853,r=i%2==0?5.69:2.71;
            b.line(x+std::sin(a)*r,y-std::cos(a)*r);
        }
        b.fill(0xffd854ff,dark,.78);
    }
}

// A small wyvern's paw. The hooked talons, spines and overlapping scales
// share the same contours in the emerald and lilac variants.
template<class Canvas> inline void dragon(Canvas &c,bool light) {
    Brush<Canvas> b{c};
    const unsigned edge=light?0xfcf2ffff:0x132538ff;
    const unsigned ink=light?0x331345ff:0x072e3cff;
    const unsigned skin=light?0xb486ffff:0x43cf8aff;
    const unsigned shade=light?0x8146c6ff:0x0b916fff;
    const unsigned scaleColor=light?0x663cb3ff:0x036268ff;
    const unsigned shine=light?0xf5beffff:0xbbf79aff;
    const unsigned bone=0xfff8dfff, ivory=0xefbb75ff;
    const unsigned fin=light?0xf06db0ff:0xff883bff;
    const unsigned spine=light?0xffb6d8ff:0xffdb56ff;
    // Three spines along the back of the knuckles.
    for(int i=0;i<3;++i) {
        const double x=28.5+6*i-2.74*i*i,y=44+i*15;
        b.start(x-6,y-1);
        b.bend(x+.2,y-1,x+8.6,y-7,x+13.42,y-13.13);
        b.bend(x+15,y-4,x+12,y+9,x-2.3,y+14.23);
        b.fill(fin,edge,2.1);
        b.start(x-3,y+12);
        b.bend(x+5.12,y+4.7,x+10,y-3.3,x+12.68,y-10.45);
        b.bend(x+12.35,y-1,x+8,y+7.47,x-3,y+12);
        b.fill(spine);
    }
    // Raised index and the thick palm.
    b.start(-6.88,18.06);
    b.bend(-5.72,11.39,4.58,10.49,7.11,20.76);
    b.bend(8.06,24.52,6.32,26.57,7.55,30.49);
    b.bend(8.62,33.88,7.59,36.62,9.53,39.52);
    b.bend(16.48,32.21,31.57,35.01,35.34,46.04);
    b.bend(45.19,56.53,38.42,71.18,30.69,76.79);
    b.bend(22.94,82.6,23.39,85.79,22.04,91.69);
    b.line(-5.61,90.38);
    b.bend(-6.36,82.61,-14.55,80.86,-17.96,71.96);
    b.bend(-21.44,61.37,-19.62,59.43,-23.59,51.88);
    b.bend(-27.91,43.66,-17.88,39.23,-12.48,45.39);
    b.line(-9.84,49.66);
    b.bend(-7.03,40.22,-10.86,36.42,-8.18,29.51);
    b.bend(-9.56,25.12,-9.11,20.15,-6.88,18.06);
    b.fill(skin,edge,2.33);
    b.start(2.32,15.5);
    b.bend(10.84,27.8,1.71,40.53,15.62,44.25);
    b.bend(22.4,46.6,38.4,51.5,34.82,61.8);
    b.bend(29.71,76.51,20.27,79.76,8.38,83.32);
    b.line(20.43,89.25); b.bend(24.28,76.4,29.31,78.6,36.33,68.01);
    b.bend(43.43,57.3,36.26,38.92,22.03,36.85);
    b.line(8.33,41.1); b.bend(3.19,30.06,8.72,20.19,2.32,15.5); b.fill(shade);
    b.start(-6.01,19.5); b.bend(-4.06,22.21,-3.1,23.06,-2.44,26.57);
    b.move(-5.58,32.08); b.bend(-6.24,35.2,-5.26,39.17,-5.75,42.34);
    b.move(-14.22,63.64); b.bend(-13.14,70.07,-10.64,73.19,-6.55,75.48);
    b.stroke(shine,2.9);
    b.start(-6.79,29.64); b.bend(-4.5,27.76,-.88,27.05,2.45,28.7);
    b.move(-7.72,39.19); b.bend(-6.33,37.36,-2.98,36.17,.27,37.18);
    b.stroke(scaleColor,1.42);
    // Ivory nail follows the pointing finger and reaches the true hotspot.
    b.start(-6.81,19.35);
    b.bend(-7.34,11.39,-2.24,5.06,0,.99);
    b.bend(-.15,8.62,7.23,11.61,6.03,20.26);
    b.bend(1.79,17.37,-2.83,17.49,-6.81,19.35);
    b.fill(bone,edge,2);
    b.start(-.21,6.55); b.bend(.12,11.32,-.48,13.76,-1.94,16.8);
    b.bend(.16,16.64,3.91,17.53,5.02,18.55); b.bend(4.47,13.9,.94,11.65,-.21,6.55);
    b.fill(ivory);
    // Crooked thumb, with the talon angled away from the pointing finger.
    b.start(-24.2,50.54);
    b.bend(-28.14,43.01,-27.5,38.34,-24.44,32.46);
    b.bend(-23.57,38.04,-16.42,39.69,-15.74,44.61);
    b.bend(-19.39,43.84,-22.76,46.14,-24.2,50.54);
    b.fill(bone,edge,1.96);
    b.start(-24.58,36.8); b.line(-22.55,44.97); b.line(-17.69,43.97);
    b.bend(-19.23,41.17,-22.71,40.56,-24.58,36.8); b.fill(ivory);
    b.start(-10.62,48.68); b.bend(-10.03,51.17,-7.14,55.32,-8.06,57.72);
    b.stroke(ink,1.58);
    // Three curled fingers and their smaller forward hooks.
    for(int i=2;i>=0;--i) {
        const double x=11.43+11.63*i,y=32.41+3.52*i;
        b.start(x-6.25,y+9.32);
        b.bend(x-7.26,y-3.57,x+6.96,y-3.4,x+6.96,y+9.09);
        b.bend(x+7.21,y+16.65,x+5.61,y+20.44,x+1.72,y+21.89);
        b.bend(x-3.29,y+23.32,x-8.58,y+17.76,x-6.25,y+9.32);
        b.fill(skin,ink,1.97);
        b.start(x+3.08,y+2.71);
        b.bend(x+7.89,y+6.44,x+6.82,y+22.6,x-1.38,y+20.64);
        b.bend(x+2.76,y+16.19,x+3.86,y+9.54,x+3.08,y+2.71);
        b.fill(shade);
        b.start(x-3.38,y+8.16); b.bend(x-3.13,y+5.47,x-1.65,y+4.17,x+.4,y+4.17); b.stroke(shine,1.97);
        b.start(x-4.7,y+16.1);
        b.bend(x-4.34,y+11.57,x+4.4,y+11.31,x+4.11,y+16.68);
        b.bend(x+3.98,y+21.1,x-.12,y+24.82,x-3.46,y+26.01);
        b.bend(x-2.4,y+22.71,x-5.9,y+20.16,x-4.7,y+16.1);
        b.fill(bone,ink,1.65);
        b.start(x+1.84,y+14.89);
        b.bend(x+3.65,y+16.92,x+2.77,y+20.2,x-2.08,y+24.25);
        b.bend(x-.16,y+21.36,x+1.16,y+16.75,x+1.84,y+14.89);
        b.fill(ivory);
    }
    for(int i=0;i<5;++i) {
        const double x=i<3?.53+8.72*i:4.8+8.72*(i-3);
        const double y=i<3?62.5+i:70.64+(i-3);
        b.start(x-3.62,y);
        b.bend(x-3.13,y+6,x+2.15,y+8.4,x+3.88,y);
        b.bend(x+1.1,y+2.12,x-.5,y+2.31,x-3.62,y);
        b.fill(i<3?shade:scaleColor);
        b.start(x-1.9,y-.91); b.line(x+.67,y-.6); b.stroke(shine,1.29);
    }
    // Engraved gilt bracelet and a faceted garnet.
    b.start(-8.25,82.27); b.bend(-7.71,79.26,26.56,79.11,26.23,82.58);
    b.line(24.43,95.38); b.bend(24.09,99.34,-6.76,99.34,-6.78,95.51);
    b.line(-8.25,82.27); b.fill(0xffbc41ff,edge,2.55);
    b.start(-6.1,84.35); b.bend(1.71,82.14,17.61,82.12,23.89,84.35); b.stroke(0xfff0a1ff,2.43);
    b.start(-6.03,93.96); b.bend(1.14,97.69,16.97,97,23.45,94); b.stroke(0xa35529ff,2.69);
    b.start(-6.67,88.45); b.line(25,88.45); b.stroke(0x9c492fff,1.22);
    b.start(8.92,78.69); b.line(18.09,88.24); b.line(8.92,98.77); b.line(-.27,88.24);
    b.fill(0xffdf6dff,ink,1.67);
    b.start(8.92,82.05); b.line(14.68,88.33); b.line(8.92,95.43); b.line(3.14,88.33);
    b.fill(0xe53a70ff,0x5f243bff,1.19);
    b.start(8.92,82.61); b.line(9.26,88.27); b.line(4.15,88.27); b.fill(0xffb5c3ff);
    b.start(9.26,88.27); b.line(13.79,88.27); b.line(8.92,94.77); b.fill(0x8e175eff);
}
} // namespace pointly::drawing
