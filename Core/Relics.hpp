#pragma once
#include "Spell.hpp"

namespace pointly::drawing {

// Two faceted stones in a fine gold bezel. The local axis points along
// the grip, with the same upper-left light as the blade bevel.
template<class Canvas> inline void jewel(Brush<Canvas> &b,double x,double y,double r,bool light) {
    b.start(x,y-r); b.line(x+.78*r,y); b.line(x,y+r); b.line(x-.78*r,y);
    b.fill(light?0x188ed7ff:0xdc164eff,0x3a172aff,.93);
    b.start(x,y-.83*r); b.line(x-.65*r,y); b.line(x+.07*r,y+.09*r);
    b.fill(light?0xb0ffffff:0xffb4abff);
    b.start(x+.07*r,y+.09*r); b.line(x+.64*r,y); b.line(x,y+.83*r);
    b.fill(light?0x2139a4ff:0x860937ff);
    b.dot(x-.21*r,y-.31*r,.16*r,0xffffffffu);
}

// A double-edged arming sword, with a beveled blade, swept quillons and
// the raised ridges of its cord-wrapped leather grip.
template<class Canvas> inline void sword(Canvas &c,bool light,double press) {
    Brush<Canvas> b{c};
    const unsigned edge=light?0xf7fcffff:0x171b30ff;
    const unsigned metal=light?0x6286cbff:0xe5f8ffff;
    const unsigned shadow=light?0x272865ff:0x8ab4e0ff;
    const unsigned shine=light?0xbaebffff:0xffffffffu;
    const unsigned gold=light?0xffc65aff:0xffbe39ff;
    const unsigned brass=0xb26124ff;
    const unsigned deep=0x60332aff;
    const unsigned gleam=0xfff4a9ff;
    b.start(0,.82);
    b.line(7.1,14.8); b.line(7.1,53.5);
    b.line(8.8,56.2); b.line(7.3,60.3); b.line(7.3,65.6);
    b.line(-7.3,65.6); b.line(-7.3,60.3); b.line(-8.8,56.2);
    b.line(-7.1,53.5); b.line(-7.1,14.8);
    b.fill(metal,edge,1.6);
    b.start(0,2.7); b.line(6.3,15.1); b.line(6.3,53.7); b.line(7.9,56.3);
    b.line(6.4,60.4); b.line(6.4,65); b.line(0,65);
    b.fill(shadow);
    b.start(-6.35,15.2); b.line(0,2.7); b.line(-4.45,16);
    b.line(-4.45,53.8); b.line(-5.8,56.4); b.line(-4.5,60.4);
    b.line(-4.5,64); b.line(-6.35,64); b.line(-6.35,60.4);
    b.line(-7.83,56.3); b.line(-6.35,53.8);
    b.fill(shine);
    b.start(0,2.7); b.line(6.3,15.1); b.line(6.3,53.8);
    b.line(7.8,56.3); b.line(6.4,60.4); b.line(6.4,65);
    b.line(4.7,65); b.line(4.7,60.4); b.line(6.1,56.4);
    b.line(4.8,53.9); b.line(4.8,16); b.fill(metal);
    b.start(.02,8.5); b.line(.7,18); b.line(.7,47.7); b.line(0,55.7);
    b.line(-.52,48); b.line(-.52,18); b.fill(light?0x267fb1ff:0x608dc7ff);
    // Reflections across both blade faces.
    b.start(-6.1,30); b.line(6.2,18); b.line(6.2,22.8); b.line(-6.1,35.3);
    b.fill(0xffffff7du);
    b.start(-6.1,38.5); b.line(6.2,26.3); b.line(6.2,28.3); b.line(-6.1,40.5);
    b.fill(0xffffff66u);
    b.start(0,45.5); b.line(2.7,50); b.line(0,54.5); b.line(-2.7,50);
    b.fill(brass);
    b.start(0,47.2); b.line(1.5,50); b.line(0,52.8); b.line(-1.5,50);
    b.fill(gleam);
    // Leather grip.
    b.start(-4.5,66); b.line(4.5,66);
    b.bend(3.36,75,3.36,82.1,4.5,90.4);
    b.line(-4.5,90.4);
    b.bend(-3.36,82.1,-3.36,75,-4.5,66);
    b.fill(0x312046ff,edge,1.5);
    for(int i=0;i<4;++i) {
        const double y=73.5+i*3.65;
        b.start(-3.3,y-2.3); b.line(3.32,y+.4); b.stroke(0x75538aff,1.4);
        b.start(-3.3,y); b.line(3.32,y-2.5); b.stroke(0x38214bff,2.55);
        b.start(-3.3,y); b.line(3.32,y-2.5); b.stroke(0xc49aafff,1.15);
    }
    b.start(-4.5,68); b.line(4.5,68); b.line(4.15,71.8); b.line(-4.15,71.8);
    b.fill(gold,deep,.85);
    b.start(-4.2,87.4); b.line(4.2,87.4); b.line(5.3,90.6); b.line(-5.3,90.6);
    b.fill(gold,edge,1.24);
    b.start(-3.9,88.3); b.line(-1.05,88.3); b.stroke(gleam,1.1);
    // Symmetrical gilded wings. Central diamond joins their roots.
    for (int side=-1;side<=1;side+=2) {
        const double u=side;
        b.start(0,61);
        b.line(10*u,60.4);
        b.bend(14*u,60,19*u,56.4,22.5*u,53.5);
        b.bend(22.7*u,58.4,21*u,61.3,18.4*u,63.6);
        b.line(20.1*u,63.6);
        b.bend(17.8*u,66.6,13.6*u,68.9,10.2*u,69.2);
        b.line(11.9*u,70.8);
        b.line(0,69.6);
        b.fill(gold,edge,1.7);
        b.start(4*u,65.5);
        b.bend(10*u,65.3,16*u,62.3,19.6*u,58.8);
        b.bend(16*u,64.5,13*u,66.3,5*u,68);
        b.fill(brass);
        b.start(6*u,63.2);
        b.bend(11*u,63.2,17*u,60.2,20.7*u,56.1);
        b.bend(17*u,59.1,13*u,61.4,10*u,61.6);
        b.line(6*u,61.8);
        b.fill(gleam);
    }
    b.start(0,54.8); b.line(9.7,63.5); b.line(0,73.2); b.line(-9.7,63.5);
    b.fill(gold,0x492333ff,1.5);
    b.start(0,55.7); b.line(-8.55,63.5); b.line(-6,63.5); b.line(0,57.5);
    b.fill(gleam);
    b.start(0,72.1); b.line(8.55,63.5); b.line(6,63.5); b.line(0,69.5);
    b.fill(brass);
    jewel(b,0,63.5,6.16,light);
    b.dot(0,94.1,5.18,gold,edge,1.45);
    jewel(b,0,94.1,3.86,light);
    b.flare(-6.45,26.8,3.2+2*press,5.1+3*press,0xffffffffu);
    if (press>.01) b.flare(6.5,43.2,5*press,8*press,0xffffffffu);
}

// Asymmetric holly branch. The grain flows continuously into the darker
// fluted handle, with collars and inlaid filigree following its knots.
template<class Canvas> inline void wand(Canvas &c,bool light,double press) {
    Brush<Canvas> b{c};
    const unsigned edge=light?0xffecc3ff:0x180f1aff;
    const unsigned bark=light?0xd0955bff:0x582b25ff;
    const unsigned grain=light?0x864334ff:0x271321ff;
    const unsigned high=light?0xffe1a0ff:0xb56138ff;
    const unsigned pin=light?0xfffbd3ff:0xeeac5bff;
    const unsigned gold=0xe9a343ff, glint=0xffe490ff;
    const unsigned gem=light?0x5fffffff:0x4cdeffff;
    // Shafts are wider at the shoulder; keep the hotspot precision at the tip.
    b.start(-.83,1.45);
    b.bend(-.84,.13,.6,.1,.81,1.31);
    b.bend(1.11,3.92,.93,19.9,1.48,28.4);
    b.bend(1.85,34.7,1.41,45.2,2.67,55.4);
    b.bend(2.87,57.5,4.3,59.7,3.8,61.7);
    b.line(-3.1,62.6);
    b.bend(-3.58,55.7,-1.6,47.1,-1.63,38.4);
    b.bend(-1.63,27.31,-.88,11.6,-.83,1.45);
    b.fill(bark,edge,1.12);
    b.start(-.6,3);
    b.bend(-.45,21.8,-2.23,47.9,-2.38,55.8);
    b.bend(-2.29,59.2,-.65,60.6,-.18,60.7);
    b.bend(-1.52,54.5,-.36,45.1,-.45,37.1);
    b.bend(-.12,20.7,.22,11,-.6,3);
    b.fill(high);
    b.start(.6,22.4);
    b.bend(.46,42,1.52,44,1.17,51.7);
    b.bend(1.12,54.8,.49,57.9,.57,61.7);
    b.line(3.63,61.3);
    b.bend(1.74,56.9,2.09,48.8,.6,22.4);
    b.fill(grain);
    b.start(-1.1,25.1); b.bend(-.81,17.4,-.7,13.5,-.42,9.3);
    b.stroke(pin,.31);
    b.start(-1.87,51.3); b.bend(-1.17,46.6,-.96,41.5,-1.12,37.7);
    b.stroke(pin,.36);
    // Affixed golden wire disappearing behind the grain.
    b.start(-1.86,46.7);
    b.bend(-.76,47.9,1.5,49.03,2.13,48.6);
    b.move(-2.1,49.3); b.bend(-1.29,51,1.52,52.1,2.21,51.9);
    b.stroke(gold,.69);
    b.start(-2.4,54.6); b.bend(-.84,56.3,1.69,56.8,2.53,56.5);
    b.stroke(glint,.64);

    // Naturally knotted shoulder and finger rest.
    b.start(-2.9,55.8);
    b.bend(-2.25,59.6,2.19,60.4,4.17,56.8);
    b.bend(4.1,59.7,6,60.2,5.72,62.8);
    b.bend(5.6,64.3,4.45,65.1,4.43,66.85);
    b.bend(4.41,68.3,6.1,68.6,5.8,70.5);
    b.bend(5.12,74,3.84,72.9,3.89,78.2);
    b.bend(3.91,84.6,5.73,86.9,5.72,89.3);
    b.bend(5.71,91.8,4.42,92.1,5.09,94.3);
    b.bend(6.08,97,4.19,99.3,1.08,99.3);
    b.bend(-1.13,99.3,-3.65,99.6,-5.11,96.9);
    b.bend(-6.02,95.18,-4.8,92.2,-5.31,89.75);
    b.bend(-6.17,85.9,-4.2,84.2,-3.93,80.4);
    b.bend(-3.72,77.7,-4.18,75.5,-5.14,72.8);
    b.bend(-6,70,-4.9,68,-5.4,65.9);
    b.bend(-6.4,62.5,-6.7,61.7,-4.88,60.1);
    b.bend(-3.85,59.2,-3.75,58.6,-2.9,55.8);
    b.fill(bark,edge,1.17);
    b.start(3.48,58.6);
    b.bend(5.7,62,4.5,65.5,2.83,66.6);
    b.bend(2.52,68.7,5.6,68.8,4.5,71.5);
    b.bend(1.52,77,2.5,84.8,4.91,89.75);
    b.bend(3.74,92.2,5.7,95.39,3.47,97.41);
    b.bend(1.72,99.17,-1.52,99.3,-3.71,97);
    b.bend(4.13,96.4,-.24,85.4,1.39,81);
    b.bend(1.04,74.3,2.99,73.8,2.01,69.73);
    b.bend(1.15,66.9,1.66,63.9,3.48,58.6);
    b.fill(grain);
    b.start(-3.08,59.55);
    b.bend(-6.23,62.8,-2.7,64.2,-3.92,67.81);
    b.bend(-5.81,70.28,-3.73,72.2,-3.23,74);
    b.bend(.03,80.6,-5.65,84.3,-3.46,90.1);
    b.bend(-4.71,94.5,-4.01,96.5,-1.01,97.14);
    b.bend(-3.09,92.9,-.58,90.6,-1.58,87.45);
    b.bend(-2.27,84.08,1.83,77.03,-1.2,72.4);
    b.bend(-3.6,68.6,-1.19,63.3,-3.08,59.55);
    b.fill(high);
    b.start(-4.9,62);
    b.bend(-6.4,65.4,-1.02,69.23,-4.28,72.2);
    b.move(3.76,61.57); b.bend(2.97,65.38,-.34,65.25,.45,70);
    b.move(-3.42,73.63); b.bend(.84,80.63,-4.61,83.5,-3.35,88.76);
    b.move(3.94,71.18); b.bend(-2.36,79.8,2.67,83.25,.51,89.65);
    b.move(-.92,90.86); b.bend(2.56,94.61,-2.98,97,1.35,98.1);
    b.stroke(grain,.72);
    // Individually shaped, curved bands and a luminous turquoise cabochon.
    b.start(-5.3,61.53);
    b.bend(-2.98,61.4,-2.59,63.25,.24,64.15);
    b.bend(2.49,63.24,3.18,60.78,5.01,60.71);
    b.line(5.17,61.94);
    b.bend(3.52,62.54,3.02,65.03,.14,66);
    b.bend(-2.48,65.89,-3,63.16,-5.38,62.93);
    b.fill(gold,grain,.53);
    b.start(-5,62.17); b.bend(-3.41,62.29,-1.71,64.54,.18,64.75);
    b.stroke(glint,.61);
    b.start(-4.9,70.26); b.bend(-2.92,72.61,.42,72.26,5,68.91);
    b.line(5,70.97); b.bend(1,73.62,-2.19,74.21,-4.9,72.02);
    b.fill(gold,grain,.56);
    b.start(-4.4,70.86); b.bend(-3,72.59,1.25,72.03,3.94,70.21);
    b.stroke(glint,.75);
    b.start(-4.41,87.17); b.bend(-1.6,88.29,1.6,90.25,5.08,88.29);
    b.line(5.23,90.1); b.bend(1.77,92.06,-2.26,90.97,-4.5,89.21);
    b.fill(gold,grain,.61);
    b.start(-3.89,88.18); b.bend(-1.82,89.83,.11,90.28,3,89.77);
    b.stroke(glint,.72);
    b.dot(-.12,66.57,2.96,glint,0x32192aff,.78);
    b.dot(-.12,66.57,1.93,0x136793ff,0x62341fff,.43);
    b.dot(-.48,66.19,1.26,gem);
    b.dot(-.79,65.76,.61,0xffffffffu);
    // White-gold point and a compact glow. The core stays on the pixel
    // being clicked, so the effect never moves the target out of sight.
    b.start(-.97,1.34); b.bend(-.73,-.34,.75,-.29,.97,1.34);
    b.line(.96,5.44); b.line(-.97,5.33);
    b.fill(gold,edge,.51);
    b.start(-.97,4); b.line(.89,4); b.stroke(0xffe9a4ff,.54);
    lightSource(b,0,0,1.34+1.69*press,light?0xffea7cff:0xffb529ff,.68+.31*press);
    b.dot(0,0,1.64+.47*press,0xfffbd6ff,0xdb870fee,.55);
    b.flare(0,0,2.76+press*3.5,3.19+press*3.9,0xffffffffu);
}
} // namespace pointly::drawing
