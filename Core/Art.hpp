#pragma once
#include <cmath>
#include "Relics.hpp"
#include "Hands.hpp"

// All coordinates are in pointer space. The leading edge of the tip is the
// hotspot (0,0), Y runs towards the wrist, and the nominal height is 100.
// Use round caps and joins. Colours are packed as 0xRRGGBBAA.
namespace pointly {

inline constexpr double stickX(int style) {
    return style == 0 ? 11.2 : style == 1 ? 6.8 :
           style == 4 || style == 5 ? 10. : style == 6 ? 8. : 0.;
}

inline constexpr double stickY(int style) {
    return style == 1 ? 73. : style == 3 ? 51. : 83.;
}

namespace drawing {

template<class Canvas> struct Pen {
    Canvas &c;
    double scale;
    unsigned ink, paper;

    void start(double x, double y) { c.begin(); move(x,y); }
    void move(double x, double y) { c.move(x*scale, y*scale); }
    void line(double x, double y) { c.line(x*scale, y*scale); }
    void curve(double x1, double y1, double x2, double y2, double x, double y) {
        c.curve(x1*scale, y1*scale, x2*scale, y2*scale,
                x*scale, y*scale);
    }
    void fill(unsigned color) { c.close(); c.paint(color, 0, 0); }
    void outline(double width) { c.close(); c.paint(paper, ink, width*scale); }
    void stroke(double width) { c.paint(0, ink, width*scale); }

    void cuff(double x, double base, double w) {
        start(x-18*w, base-15);
        curve(x-18*w, base-24, x+17.8*w, base-24, x+18*w, base-15.1);
        curve(x+17.7*w, base-10.3, x+16*w, base-0.6, x+14*w, base);
        line(x-13.8*w, base);
        curve(x-16.2*w, base-0.2, x-17.7*w, base-10.6, x-18*w, base-15);
        outline(2.7);

        start(x-11.5*w, base-14.5);
        curve(x-11.3*w, base-11.1, x-10.5*w, base-7.1, x-9.6*w, base-4.2);
        move(x-4*w, base-16.2);
        curve(x-4*w, base-12.9, x-3.6*w, base-7.1, x-3*w, base-4.6);
        move(x+4.3*w, base-16.1);
        curve(x+4.2*w, base-12.3, x+4*w, base-8, x+3.6*w, base-4.5);
        move(x+11.7*w, base-14.5);
        curve(x+11.6*w, base-11.5, x+11.1*w, base-7.2, x+10*w, base-4.1);
        stroke(2.7);
    }

    void tinyHand() {
        start(0,1.3);
        curve(5.9,1.3, 7.4,6.7, 6,12.3);
        curve(4.2,20.2, 5.7,28.2, 6.7,38.1);
        curve(10.4,31.7, 17.4,32.8, 20.1,39.4);
        curve(25.6,37.4, 30,40.7, 31.8,44.9);
        curve(38.4,45.7, 40.8,50.3, 40.5,56.6);
        curve(40.1,66.2, 34.1,73.7, 26,81.7);
        line(-2.6,81.9);
        curve(-7.6,79.5, -12.4,76.6, -13.1,70.5);
        curve(-14.5,58.1, -21,55.8, -28.5,50.9);
        curve(-34.4,47, -29.4,37.6, -20.2,39);
        curve(-10.7,40.3, -11,52.4, -7.2,52.8);
        curve(-4.2,53.1, -7.3,31.9, -10.1,16.6);
        curve(-11.6,7.9, -6.3,1.3, 0,1.3);
        outline(2.65);

        start(17.3,62);
        curve(15.7,67.3, 9.5,72.2, 12.3,77.3);
        move(13.7,77.5);
        curve(15.6,74.6, 21,73.8, 24.9,67.5);
        stroke(2.7);
        cuff(11.2, 98.65, 1);
    }

    void middleChild() {
        start(0,1.35);
        curve(7,1.35, 8.9,7, 7.1,15);
        curve(5.9,21.7, 6.1,29.2, 7.3,37.1);
        curve(13.7,36.6, 17.5,38.8, 19.3,43.8);
        curve(27.1,43.9, 29.2,49.4, 28.3,58.7);
        curve(27.1,69.3, 22.9,76.9, 16.1,81.3);
        line(-15.3,81.8);
        curve(-21.1,78.1, -29.4,69.4, -29.5,62.8);
        curve(-29.7,57.3, -26.7,51.8, -22.2,46.5);
        curve(-23.2,36.2, -13.8,29.8, -7.8,36.6);
        curve(-9.2,25.1, -9.3,13.1, -7.4,7.4);
        curve(-6.3,3.3, -3.4,1.3, 0,1.35);
        outline(2.75);

        start(-22.2,46.4);
        curve(-21.5,51.7, -20.4,55.8, -21.5,61.1);
        move(-7.8,36.3);
        curve(-7.3,39.4, -7,42.4, -7,45);
        move(7.2,36.6);
        line(8.6,44.8);
        move(19.2,43.6);
        curve(19.8,45.1, 19.8,46.4, 19.8,47.4);
        move(4.8,61.2);
        curve(2.4,68.8, -3.5,72.2, -.1,77.3);
        move(1.3,77.6);
        curve(4.7,74, 8.5,74.1, 12.5,66.9);
        stroke(2.65);
        cuff(0, 98.65, 1.035);
    }

    void catPaw() {
        // A tuft extending across the top of the handle.
        start(-2,77.8);
        curve(-1.8,86.1, 5.1,91.6, 8.4,82.8);
        curve(11,85.6, 14.7,85.6, 16.7,83.5);
        curve(21.1,85.1, 22.4,80.3, 22.2,77.4);
        fill(ink);

        start(-24.8,47.6);
        curve(-24.8,34.7, -18.9,28.8, -13.3,28.2);
        curve(-13.1,19.7, -8.8,13.1, -3.4,10.8);
        curve(-.7,7.6, 8.1,8.6, 11.9,19.5);
        curve(18.5,18, 24.2,21.9, 26.4,28.1);
        curve(34.2,29.2, 38.3,36.8, 38.1,46.9);
        curve(37.9,64, 27,83.1, 7.7,83.6);
        curve(-13.6,84.2, -24.8,68.3, -24.8,47.6);
        outline(2.4);

        start(-13.5,28.2);
        curve(-9.4,28, -4.8,34.1, -4.5,44.1);
        move(11.9,19.3);
        curve(13.3,27.4, 12.2,39.3, 10.8,50.7);
        move(26.4,28);
        curve(27.5,32.8, 26.6,40.6, 25.3,46);
        stroke(2.4);

        // One short, curved claw.
        start(-3.5,11);
        curve(-2,9, -.7,5.1, 0,1.2);
        curve(1.7,4.3, 5.8,9, 2.8,15.2);
        curve(.8,12.4, -.4,11.1, -3.5,11);
        outline(2.35);

        // Ink markings follow the silhouette of the paw.
        start(-23.1,60.3);
        curve(-15.3,54, -12.8,55.4, -8.4,67);
        curve(-6.9,71.4, -3.6,64.1, 1.2,68.9);
        curve(7.8,75.4, 11.8,77.4, 22.5,78.5);
        curve(8,89, -17.6,84.9, -23.1,60.3);
        fill(ink);

        start(38.5,47.3);
        curve(35.8,46, 27.6,47.2, 30.2,53.3);
        curve(32.9,59.3, 21.9,57.6, 21.7,64.7);
        curve(21.6,68.2, 25.1,72.4, 29,73.2);
        curve(34.9,66.9, 38.2,56.6, 38.5,47.3);
        fill(ink);

        start(.6,84.2);
        curve(3.1,88.7, 6.1,87.7, 7.4,82.2);
        curve(9.1,83.5, 11.9,85.3, 14.7,83.3);
        curve(16.6,85.1, 18.4,84.4, 19.3,82.8);
        c.paint(0, paper, 2.6*scale);
    }

    void arrow() {
        start(0,1.9);
        line(32,77.4);
        line(0,66.2);
        line(-29.4,77.4);
        c.close();
        c.paint(ink, paper, 3.9*scale);
    }
};

} // namespace drawing

template<class Canvas> inline void art(Canvas &c, int style, bool light, double press) {
    drawing::Pen<Canvas> p{c, 1.,
                           light ? 0xffffffffu : 0x000000ffu,
                           light ? 0x000000ffu : 0xffffffffu};
    switch (style) {
        case 1: p.catPaw(); break;
        case 2: p.middleChild(); break;
        case 3: p.arrow(); break;
        case 4: drawing::robot(c,light,press); break;
        case 5: drawing::foam(c,light); break;
        case 6: drawing::dragon(c,light); break;
        case 7: drawing::sword(c,light,press); break;
        case 8: drawing::wand(c,light,press); break;
        default: p.tinyHand(); break;
    }
}

namespace drawing {

// Each stroke is a tapered brush mark. The negative widths put the heavier
// end towards the centre. Coordinates use a radius of 100 for the long rays.
struct Ray { double x1,y1,x2,y2,width; };

template<class Canvas> inline void rays(Pen<Canvas> &p, const Ray* rays, int count) {
    for (int i=0; i<count; ++i) {
        const Ray &r = rays[i];
        double x=r.x1, y=r.y1, dx=r.x2-x, dy=r.y2-y;
        double d = dx*dx + dy*dy;
        if (!d) continue;
        double width = r.width;
        if (width < 0) { width=-width; x=r.x2; y=r.y2; dx=-dx; dy=-dy; }
        const double f=width/std::sqrt(d), a=-dy*f, b=dx*f;
        p.start(x,y);
        p.curve(x+dx*.07+a*.29, y+dy*.07+b*.29,
                x+dx*.85+a*1.15, y+dy*.85+b*1.15,
                x+dx+a*.54, y+dy+b*.54);
        p.line(x+dx-a*.14,y+dy-b*.14);
        p.curve(x+dx*.94-a, y+dy*.94-b, x+dx*.15-a*.51, y+dy*.15-b*.51, x,y);
        p.fill(p.ink);
    }
}

template<class Canvas> inline void comic(Pen<Canvas> &p) {
    // Two contours with opposite winding leave a clear centre with either
    // the non-zero or even-odd path filling rule.
    p.start(-14,-84);
    p.curve(-10,-81, -1,-52, 4,-38);
    p.curve(9,-44, 33,-69, 39,-72);
    p.curve(39,-63, 36,-49, 35,-40);
    p.curve(48,-44, 83,-59, 87,-57);
    p.curve(87,-54, 62,-31, 53,-21);
    p.curve(74,-21, 101,-17, 100,-13);
    p.curve(99,-10, 67,-5, 45,0);
    p.curve(49,7, 75,40, 70,42);
    p.line(7,26);
    p.curve(4,34, 2,79, -2,84);
    p.curve(-5,88, -14,45, -19,27);
    p.line(-40,54);
    p.curve(-45,59, -38,26, -38,19);
    p.curve(-54,25, -82,43, -83,40);
    p.curve(-84,38, -54,11, -44,-2);
    p.curve(-61,-5, -100,-6, -100,-11);
    p.curve(-99,-14, -64,-20, -40,-24);
    p.curve(-52,-35, -60,-46, -56,-48);
    p.curve(-54,-49, -32,-37, -23,-33);
    p.line(-14,-84);
    p.c.close();

    p.move(-12.5,-71);
    p.curve(-16,-56, -13,-32, -20,-31);
    p.curve(-24,-30, -32,-34, -46,-39);
    p.line(-36,-22.5);
    p.curve(-45,-19, -75,-15, -86,-11);
    p.curve(-68,-8, -43,-6, -42,-3);
    p.curve(-41,0, -56,15, -68,30);
    p.curve(-48,19, -37,12, -35,16);
    p.curve(-33,19, -36,33, -36,42);
    p.curve(-30,35, -22,21, -19,21);
    p.curve(-15,22, -10,48, -3,71);
    p.curve(-2,54, 0,24, 5,23);
    p.line(62,34);
    p.curve(57,24, 39,2, 42,-1);
    p.curve(44,-2, 86,-10, 88,-13);
    p.curve(87,-15, 47,-16, 48,-21);
    p.curve(49,-24, 70,-46, 78,-52);
    p.curve(66,-48, 34,-34, 31,-36);
    p.curve(29,-38, 33,-56, 34,-63);
    p.line(2,-31);
    p.curve(-1,-40, -9,-65, -12.5,-71);
    p.fill(p.ink);
}
} // namespace drawing

// Draw underneath the pointer, centred on the point of contact. Quick taps
// progress from a few strokes to a full comic flash. Progress is normalized.
template<class Canvas> inline void burst(Canvas &c, int kind, bool light, double progress) {
    if (progress < 0. || progress >= 1.) return;
    static constexpr drawing::Ray sparse[] = {
        {-47,-12, -96,-26,-2.4}, {-27,-40, -55,-70,2.5},
        {-6,-46, -11,-86,2.7}, {22,-48, 43,-89,2.25},
        {51,-43, 68,-55,-2.4}, {58,-10, 96,-18,2.45},
        {49,11, 94,35,2.2}, {15,54, 19,89,2.8},
        {-23,51, -42,92,2.4}, {-47,56, -66,74,2.2}, {-48,20,-87,40,2.35}
    };
    static constexpr drawing::Ray lively[] = {
        {-11,-34,-22,-89,2.4}, {-20,-48,-28,-75,2.2}, {0,-36,31,-84,2.3},
        {0,-36,6,-65,3.5}, {20,-30,31,-43,3.1}, {22,-20,59,-39,3.3},
        {25,-7,92,-16,3.6}, {23,4,73,24,3.1}, {13,25,51,74,2.7},
        {0,36,6,88,2.7}, {-6,34,-11,57,3.2}, {-16,26,-54,79,3.6},
        {-33,39,-48,57,-2.6}, {-28,13,-100,35,-3.1}, {-28,13,-54,35,-3.6},
        {-32,0,-84,3,3.5}, {-57,-6,-72,-6,-2.6}, {-28,-15,-74,-44,3.75},
        {-21,-26,-41,-54,-2.6}
    };
    static constexpr drawing::Ray full[] = {
        {-12,-28,-17,-65,3.7}, {11,-52,17,-80,2.6}, {10,-29,35,-93,3.5},
        {28,-22,73,-56,4.0}, {31,-14,53,-23,3.8}, {29,-2,97,7,4.2},
        {45,6,76,12,-2.9}, {54,49,86,80,-3.0}, {12,27,43,74,3.9},
        {18,51,27,69,2.2}, {-5,32,-8,87,4.4}, {-19,31,-35,65,-3.2},
        {-42,40,-62,63,3.2}, {-33,25,-81,69,3.6}, {-39,18,-70,28,4.6},
        {-39,18,-100,14,-3.1}, {-44,-5,-62,-8,3.5}, {-36,-14,-73,-38,3.9},
        {-25,-20,-72,-81,4.1}
    };
    double q = progress >= .30 ? 0. : 1.-progress/.30;
    double size = kind == 0 ? 1. : kind == 1 ? 1.2 : kind == 2 ? 1.38 : 1.5;
    drawing::Pen<Canvas> p{c, size*(.75+.25*q*q), light ? 0xffffffffu : 0x000000ffu, 0};
    switch (kind) {
        case 0: drawing::rays(p, sparse, sizeof sparse/sizeof *sparse); break;
        case 1: drawing::rays(p, lively, sizeof lively/sizeof *lively); break;
        case 2: drawing::rays(p, full, sizeof full/sizeof *full); break;
        default: drawing::comic(p); break;
    }
}
} // namespace pointly
