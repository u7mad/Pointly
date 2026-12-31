// Optional rebuild from Windows/Setup on macOS.
// clang++ -std=c++17 Wizard.cpp -framework CoreGraphics -o /tmp/wizard && /tmp/wizard
#include <CoreGraphics/CoreGraphics.h>
#include <cmath>
#include <cstdio>
#include <cstdint>

static void star(CGContextRef c,double x,double y,double r,bool gold=false) {
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,x,y);
    CGContextScaleCTM(c,r,r);
    CGContextBeginPath(c);
    CGContextMoveToPoint(c,-.085,-.90);
    for (int i=0;i<4;i++) {
        CGContextAddCurveToPoint(c,-.06,-1.035,.06,-1.035,.085,-.90);
        CGContextAddCurveToPoint(c,.187,-.333,.333,-.187,.90,-.085);
        CGContextRotateCTM(c,M_PI*.5);
    }
    CGContextClosePath(c);
    if (gold) CGContextSetRGBFillColor(c,1,.84,.39,1);
    else CGContextSetRGBFillColor(c,.75,.99,.95,.95);
    CGContextFillPath(c);
    CGContextRestoreGState(c);
}

// The wizard draws a 164 by 314 sidebar at standard display scale. Generate
// the bitmap at twice that resolution to preserve the fine lines on HiDPI.
int main() {
    constexpr int w=328,h=628;
    auto provider=CGDataProviderCreateWithFilename("../../Resources/Pointly.png");
    if(!provider) return 1;
    auto icon=CGImageCreateWithPNGDataProvider(provider,nullptr,true,kCGRenderingIntentDefault);
    CGDataProviderRelease(provider);
    if(!icon) return 1;
    auto rgb=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto c=CGBitmapContextCreate(nullptr,w,h,8,4*w,rgb,kCGImageAlphaPremultipliedLast);
    if (!c) return 1;
    CGContextTranslateCTM(c,0,h);
    CGContextScaleCTM(c,2,-2);
    const CGFloat colors[]={.067,.098,.169,1, .126,.18,.276,1, .04,.072,.149,1};
    const CGFloat stops[]={0,.43,1};
    auto g=CGGradientCreateWithColorComponents(rgb,colors,stops,3);
    CGContextDrawLinearGradient(c,g,{95,0},{60,314},kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);
    CGGradientRelease(g);

    const CGFloat aura[]={.263,.887,.773,.65, .15,.827,.8,.31, .14,.71,.85,0};
    g=CGGradientCreateWithColorComponents(rgb,aura,stops,3);
    CGContextDrawRadialGradient(c,g,{73,119},0,{73,119},108,0);
    CGGradientRelease(g);

    // The stacked arcs echo the orbit on the icon.
    const CGFloat ink[]={.043,.31,.4,1, .108,.64,.66,1, .361,.98,.82,1};
    g=CGGradientCreateWithColorComponents(rgb,ink,stops,3);
    for(int i=0;i<5;i++) {
        CGContextSaveGState(c);
        CGContextTranslateCTM(c,0,17*i);
        CGContextSetAlpha(c,.15+.15*i);
        CGContextSetLineWidth(c,.6+.22*i);
        CGContextSetRGBStrokeColor(c,.26,.88,.79,1);
        CGContextBeginPath(c);
        CGContextMoveToPoint(c,-5,203);
        CGContextAddCurveToPoint(c,36,257,134,215,175,146);
        CGContextStrokePath(c);
        CGContextRestoreGState(c);
    }
    for(int i=0;i<3;i++) {
        CGContextSaveGState(c);
        CGContextTranslateCTM(c,0,28*i);
        CGContextBeginPath(c);
        CGContextMoveToPoint(c,-5,241);
        CGContextAddCurveToPoint(c,38,302,135,261,175,183);
        CGContextAddLineToPoint(c,175,320);
        CGContextAddLineToPoint(c,-5,320);
        CGContextClosePath(c);
        CGContextClip(c);
        CGContextSetAlpha(c,.31+.29*i);
        CGContextDrawLinearGradient(c,g,{25,316},{120,210},kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);
        CGContextRestoreGState(c);
    }
    CGGradientRelease(g);

    star(c,23,47,4.4);
    star(c,126,28,2.3);
    star(c,147,61,3);
    star(c,27,193,3.5);
    star(c,120,187,6,true);
    star(c,139,174,2.3);
    star(c,73,215,2.4);

    CGContextSaveGState(c);
    CGContextSetInterpolationQuality(c,kCGInterpolationHigh);
    CGContextTranslateCTM(c,0,183);
    CGContextScaleCTM(c,1,-1);
    CGContextDrawImage(c,{{13,0},{138,138}},icon);
    CGContextRestoreGState(c);
    CGImageRelease(icon);

    // A bottom-up uncompressed 24-bit DIB for the NSIS bitmap loader.
    FILE* out=std::fopen("Wizard.bmp","wb");
    if(!out) return 1;
    auto write=[&](uint32_t n,int bytes=4){ for(int i=0;i<bytes;i++) std::fputc((n>>(8*i))&255,out); };
    static_assert(w%4==0);
    write(0x4d42,2);write(54+w*h*3);write(0);write(54);
    write(40);write(w);write(h);write(1,2);write(24,2);write(0);write(3*w*h);
    write(3780);write(3780);write(0);write(0);
    auto pixels=static_cast<unsigned char*>(CGBitmapContextGetData(c));
    for(int y=h-1;y>=0;y--) for(int x=0;x<w;x++){
        auto pix=pixels+4*(x+y*w);
        std::fputc(pix[2],out);std::fputc(pix[1],out);std::fputc(pix[0],out);
    }
    CGContextRelease(c); CGColorSpaceRelease(rgb);
    return std::fclose(out);
}
