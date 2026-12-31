// The app icons and the optional sample cursor share one vector drawing.
// Run MakeIcons.sh on macOS to regenerate all raster sizes.
#import <AppKit/AppKit.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>

using RGB = unsigned;
struct Stop { CGFloat at; RGB rgb; CGFloat alpha=1; };
static const CGGradientDrawingOptions extendColors = kCGGradientDrawsBeforeStartLocation | kCGGradientDrawsAfterEndLocation;

static CGColorRef color(RGB rgb, double a=1) {
    return [NSColor colorWithSRGBRed:(rgb>>16)/255. green:((rgb>>8)&255)/255.
                                blue:(rgb&255)/255. alpha:a].CGColor;
}

struct Canvas {
    CGContextRef c;
    CGColorSpaceRef space;
    double scale;
    void save() { CGContextSaveGState(c); }
    void restore() { CGContextRestoreGState(c); }
    void begin() { CGContextBeginPath(c); }
    void move(double x,double y) { CGContextMoveToPoint(c,x,y); }
    void line(double x,double y) { CGContextAddLineToPoint(c,x,y); }
    void curve(double x1,double y1,double x2,double y2,double x,double y) {
        CGContextAddCurveToPoint(c,x1,y1,x2,y2,x,y);
    }
    void close() { CGContextClosePath(c); }
    void clip() { CGContextClip(c); }
    void fill(RGB value,double opacity=1.) {
        CGContextSetFillColorWithColor(c,color(value,opacity));
        CGContextFillPath(c);
    }
    void stroke(RGB value,double opacity,double width) {
        CGContextSetStrokeColorWithColor(c,color(value,opacity));
        CGContextSetLineWidth(c,width);
        CGContextStrokePath(c);
    }
    void shadow(RGB value,double opacity,double dy,double blur) {
        CGContextSetShadowWithColor(c,CGSizeMake(0,-dy*scale),blur*scale,color(value,opacity));
    }
    void gradient(CGPoint a,CGPoint b,std::initializer_list<Stop> stops,double radius=0) {
        CGFloat rgb[32],locations[8];
        int n=0;
        for(auto s:stops) {
            locations[n]=s.at;
            rgb[4*n]=(s.rgb>>16)/255.;
            rgb[4*n+1]=((s.rgb>>8)&255)/255.;
            rgb[4*n+2]=(s.rgb&255)/255.;
            rgb[4*n+3]=s.alpha;
            ++n;
        }
        auto g=CGGradientCreateWithColorComponents(space,rgb,locations,n);
        if(radius) CGContextDrawRadialGradient(c,g,a,0,b,radius,0);
        else CGContextDrawLinearGradient(c,g,a,b,extendColors);
        CGGradientRelease(g);
    }
    void glow(CGPoint p,double radius,RGB rgb,double alpha) {
        gradient(p,p,{{0,rgb,alpha},{.48,rgb,alpha*.46},{1,rgb,0}},radius);
    }
};

static void tile(Canvas &p) {
    p.begin();
    p.move(512,100);
    p.line(630,100);
    p.curve(730,100,813,100,870,157);
    p.curve(924,211,924,294,924,394);
    p.line(924,630);
    p.curve(924,730,924,813,867,870);
    p.curve(813,924,730,924,630,924);
    p.line(394,924);
    p.curve(294,924,211,924,154,867);
    p.curve(100,813,100,730,100,630);
    p.line(100,394);
    p.curve(100,294,100,211,157,154);
    p.curve(211,100,294,100,394,100);
    p.close();
}

static void pointer(Canvas &p) {
    p.begin();
    p.move(-23,41);
    p.curve(-11,15,11,15,23,41);
    p.line(238,437);
    p.curve(255,469,234,490,201,475);
    p.line(93,425);
    p.curve(82,420,75,425,75,438);
    p.line(75,612);
    p.curve(75,632,63,644,43,644);
    p.line(-43,644);
    p.curve(-63,644,-75,632,-75,612);
    p.line(-75,438);
    p.curve(-75,425,-82,420,-93,425);
    p.line(-201,475);
    p.curve(-234,490,-255,469,-238,437);
    p.close();
}

static void drawPointer(Canvas &p,bool sample) {
    p.save();
    CGContextTranslateCTM(p.c,282,204);
    CGContextRotateCTM(p.c,-.627);
    p.save();
    p.shadow(0x020913,sample?.42:.65,sample?12:28,sample?17:32);
    pointer(p);p.fill(0x044458);
    if(sample) {pointer(p);p.stroke(0x10314a,.93,11);}
    p.restore();
    p.save();
    CGContextTranslateCTM(p.c,-10,14);
    pointer(p);p.fill(0x087785);
    p.restore();
    p.save();
    pointer(p);p.clip();
    p.gradient({-85,55},{81,656},{{0,0xe1fff0},{.29,0x86ffdb},{.62,0x40e1c7},{1,0x1ebbb7}});
    p.begin();
    p.move(0,10);
    p.line(265,0);p.line(265,672);p.line(0,672);p.line(0,10);
    p.close();p.clip();
    p.gradient({-18,49},{82,645},{{0,0x9fffe4},{.33,0x4aeac9},{.70,0x18c2b4},{1,0x049dad}});
    p.restore();
    p.save();
    pointer(p);p.clip();
    p.glow({-90,185},212,0xebfff8,.35);
    pointer(p);p.stroke(0xf1fffa,.45,9);
    p.restore();
    p.restore();
}

static void star(Canvas &p,double x,double y,double r) {
    p.save();
    CGContextTranslateCTM(p.c,x,y);
    CGContextScaleCTM(p.c,r,r);
    p.begin();p.move(-.085,-.90);
    for(int i=0;i<4;i++){
        p.curve(-.06,-1.035,.06,-1.035,.085,-.90);
        p.curve(.187,-.333,.333,-.187,.90,-.085);
        CGContextRotateCTM(p.c,M_PI*.5);
    }
    p.close();p.clip();
    p.gradient({-.18,-.7},{.33,.87},{{0,0xfff6be},{.44,0xffd764},{1,0xff9c2a}});
    p.restore();
}

static void orbit(Canvas &p,bool front) {
    p.save();
    p.begin();
    if(front) {
        p.move(179,645);
        p.curve(129,822,703,618,855,422);
        p.curve(859,416,858,412,851,417);
        p.curve(619,648,142,738,193,619);
        p.close();
    } else {
        p.move(179,645);
        p.curve(201,564,364,450,528,386);
        p.curve(377,456,216,576,192,627);
        p.close();
    }
    if(front) {
        auto path=CGContextCopyPath(p.c);
        p.save();
        p.shadow(0x031533,.62,12,15);
        p.fill(0x10939e);
        p.restore();
        CGContextAddPath(p.c,path);
        CGPathRelease(path);
    }
    p.clip();
    p.gradient({190,705},{795,445},{{0,0x0695b7},{.175,0x32dfe2},{.46,0xb2fff4},{.89,0x47edcf},{1,0x7dffde}});
    p.restore();
}

static void drawIcon(Canvas &p,bool compact=false) {
    p.save();
    p.shadow(0x000513,.30,13,19);
    tile(p);p.fill(0x11192b);
    p.restore();

    p.save();
    tile(p);p.clip();
    p.gradient({403,90},{587,933},{{0,0x314361},{.26,0x202d44},{.60,0x141f35},{1,0x0b1222}});
    p.glow({511,546},344,0x145969,.45);
    p.glow({410,39},496,0x6683a7,.26);
    p.glow({585,923},304,0x15677e,.16);
    tile(p);p.stroke(0x050c1a,.23,17);
    tile(p);p.stroke(0xbbf5ff,.14,13);
    p.save();
    tile(p);CGContextSetLineWidth(p.c,9);
    CGContextReplacePathWithStrokedPath(p.c);
    p.clip();
    p.gradient({432,103},{436,912},{{0,0xd8f4ff,.57},{.28,0xa8d9f2,.06},{.7,0xc3e8f9,.02},{1,0x87adc4,.25}});
    p.restore();

    // At toolbar scale the rim of the orbit would be less than half a
    // pixel wide. Give that space to the arrow and align the sparkle.
    if(compact) {
        p.save();
        CGContextTranslateCTM(p.c,-75,-48);
        CGContextScaleCTM(p.c,1.105,1.105);
        drawPointer(p,false);
        p.restore();
        star(p,736,288,113);
    } else {
        orbit(p,false);
        drawPointer(p,false);
        orbit(p,true);
        p.glow({726,276},139,0xffbf54,.16);
        star(p,726,276,84);
    }
    p.restore();
}

static void u16(NSMutableData *d, unsigned n) {
    uint16_t value=CFSwapInt16HostToLittle(n);
    [d appendBytes:&value length:2];
}
static void u32(NSMutableData *d, unsigned n) {
    uint32_t value=CFSwapInt32HostToLittle(n);
    [d appendBytes:&value length:4];
}
static NSData *dib(CGContextRef c,unsigned n) {
    // A bottom-up BGRA bitmap and a DWORD-aligned transparency mask for
    // older Win32 icon loaders. The large entry in the ICO uses PNG.
    NSMutableData *bytes=[NSMutableData data];
    unsigned maskStride=((n+31)/32)*4;
    u32(bytes,40); u32(bytes,n); u32(bytes,n*2); u16(bytes,1); u16(bytes,32);
    u32(bytes,0); u32(bytes,n*(4*n+maskStride));
    for(int k=0;k<4;++k) u32(bytes,0);
    auto mask=[NSMutableData dataWithLength:n*maskStride];
    auto bits=(unsigned char*)mask.mutableBytes;
    auto pixels=(const unsigned char*)CGBitmapContextGetData(c);
    for(unsigned y=0;y<n;++y) for(unsigned x=0;x<n;++x) {
        auto rgba=pixels+4*((n-1-y)*n+x);
        unsigned a=rgba[3];
        if(!a) bits[y*maskStride+x/8]|=128u>>(x%8);
        auto channel=[&](unsigned i) { return a?std::min(255u,(rgba[i]*255+a/2)/a):0u; };
        u32(bytes,(a<<24)|(channel(0)<<16)|(channel(1)<<8)|channel(2));
    }
    [bytes appendData:mask];
    return bytes;
}

int main(int argc,char** argv) {
    if(argc!=2) return 2;
    @autoreleasepool {
        auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto bitmap=[&](int n) {
            return CGBitmapContextCreate(nullptr,n,n,8,4*n,space,kCGImageAlphaPremultipliedLast);
        };
        auto master=bitmap(2048);
        CGContextTranslateCTM(master,0,2048);
        CGContextScaleCTM(master,2,-2);
        Canvas full{master,space,2};
        drawIcon(full);
        auto sample=bitmap(512);
        const double factor=512./622.;
        CGContextTranslateCTM(sample,0,512);
        CGContextScaleCTM(sample,factor,-factor);
        CGContextTranslateCTM(sample,-206,-184);
        Canvas art{sample,space,factor};
        drawPointer(art,true);
        auto stamp=CGBitmapContextCreateImage(sample);
        NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithCGImage:stamp];
        NSData *cursor=[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        if(![cursor writeToFile:@"Sample.png" atomically:YES])return 1;
        CGImageRelease(stamp);
        CGContextRelease(sample);
        auto small=bitmap(256);
        CGContextTranslateCTM(small,0,256);
        CGContextScaleCTM(small,.25,-.25);
        Canvas compact{small,space,.25};
        drawIcon(compact,true);
        auto reduced=CGBitmapContextCreateImage(small);
        CGContextRelease(small);
        auto source=CGBitmapContextCreateImage(master);
        CGContextRelease(master);
        NSString *setPath=[NSString stringWithUTF8String:argv[1]];
        NSMutableData *ico=[NSMutableData data], *images=[NSMutableData data];
        u16(ico,0); u16(ico,1); u16(ico,8);
        for(int n: {16,20,24,32,48,64,128,256,512,1024}) {
            auto c=bitmap(n);
            CGContextSetInterpolationQuality(c,kCGInterpolationHigh);
            CGContextDrawImage(c,CGRectMake(0,0,n,n),n<=24?reduced:source);
            auto im=CGBitmapContextCreateImage(c);
            NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithCGImage:im];
            NSData* png=[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
            if(n==1024 && ![png writeToFile:@"Pointly.png" atomically:YES]) return 1;
            for(int px: {16,32,128,256,512}) for(int f: {1,2}) if(px*f==n) {
                auto name=[NSString stringWithFormat:@"icon_%dx%d%@.png",px,px,f==2?@"@2x":@""];
                if(![png writeToFile:[setPath stringByAppendingPathComponent:name] atomically:YES]) return 1;
            }
            if(n<=256) {
                NSData *content=n<128?dib(c,n):png;
                u16(ico,n==256?0:n*257);
                u16(ico,0); u16(ico,1); u16(ico,32);
                u32(ico,(unsigned)content.length);
                u32(ico,(unsigned)images.length+6+16*8);
                [images appendData:content];
            }
            CGImageRelease(im);
            CGContextRelease(c);
        }
        [ico appendData:images];
        if(![ico writeToFile:@"Pointly.ico" atomically:YES]) return 1;
        CGImageRelease(reduced);
        CGImageRelease(source);
        CGColorSpaceRelease(space);
    }
}
