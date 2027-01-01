// Run Tests/Demo.command on macOS or use --png for just the silent PNG demo.
// Everything uses the application bridge. No screen capture or cursor events.
#import <AppKit/AppKit.h>
#import <AVFoundation/AVFoundation.h>
#import <AudioToolbox/AudioToolbox.h>
#import <CoreText/CoreText.h>
#include "../Mac/Bridge.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <optional>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>

namespace {
constexpr int width=1920, height=1080, fps=60, count=27*fps, sampleRate=44100;
constexpr double sunX=1320, sunY=432;
constexpr int sword=780, profiles=980, wand=1170, credits=1485;
constexpr int slash1=sword+46, slash2=sword+136;
constexpr int changeSound=profiles+92;
// Each cast has time for its entire chime and a short silence.
constexpr int cast1=wand+30, cast2=cast1+192;
constexpr int closeUpCount=210, closeUpTap=30;
constexpr double focusX=861, focusY=501;
constexpr int taps[]={65,81,97,113,129,340,400,460,520,580,660,740,slash1,slash2,
                      profiles+35,profiles+66,profiles+124,profiles+155,cast1,cast2};
constexpr int hideAt[]={174,240}, showAt[]={206,271};

double ease(double t) {t=std::clamp(t,0.,1.); return t*t*(3-2*t);}
double ramp(double t,double a,double b){return ease((t-a)/(b-a));}
double lerp(double a,double b,double t){return a+(b-a)*t;}
template<size_t N> bool at(const int (&ids)[N],int frame){return std::find(ids,ids+N,frame)!=ids+N;}
struct RGB{
    double r,g,b;
    RGB(int hex):r(((hex>>16)&255)/255.),g(((hex>>8)&255)/255.),b((hex&255)/255.){}
    RGB(double r,double g,double b):r(r),g(g),b(b){}
    void fill(CGContextRef c,double a=1)const{CGContextSetRGBFillColor(c,r,g,b,a);}
    void stroke(CGContextRef c,double a=1)const{CGContextSetRGBStrokeColor(c,r,g,b,a);}
};
RGB mix(RGB a,RGB b,double t){return {lerp(a.r,b.r,t),lerp(a.g,b.g,t),lerp(a.b,b.b,t)};}
CGColorSpaceRef rgb=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);

void rect(CGContextRef c,double x,double y,double w,double h,double radius,RGB color,double a=1) {
    auto p=CGPathCreateWithRoundedRect(CGRectMake(x,y,w,h),radius,radius,nullptr);
    CGContextAddPath(c,p);color.fill(c,a);CGContextFillPath(c);CGPathRelease(p);
}
void gradient(CGContextRef c,CGPoint from,CGPoint to,RGB a,RGB b,RGB d){
    CGFloat colors[]={a.r,a.g,a.b,1,b.r,b.g,b.b,1,d.r,d.g,d.b,1};
    auto g=CGGradientCreateWithColorComponents(rgb,colors,nullptr,3);
    CGContextDrawLinearGradient(c,g,from,to,kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);
    CGGradientRelease(g);
}
void text(CGContextRef c,NSString *str,double x,double baseline,double size,double kern,CGFloat weight,RGB ink,bool centered=false){
    NSFont *font=[NSFont systemFontOfSize:size weight:weight];
    auto attributed=[[NSAttributedString alloc] initWithString:str attributes:@{
        NSFontAttributeName:font, NSKernAttributeName:@(kern),
        NSForegroundColorAttributeName:[NSColor colorWithSRGBRed:ink.r green:ink.g blue:ink.b alpha:1]}];
    auto line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)attributed);
    if(centered)x-=CTLineGetTypographicBounds(line,nullptr,nullptr,nullptr)*.5;
    CGContextSaveGState(c);CGContextTranslateCTM(c,x,baseline);CGContextScaleCTM(c,1,-1);
    CGContextSetTextMatrix(c,CGAffineTransformIdentity);CGContextSetTextPosition(c,0,0);
    CTLineDraw(line,c);CFRelease(line);CGContextRestoreGState(c);
}
CGImageRef sky(bool night,bool closeUp=false) {
    std::vector<uint32_t> pixels(width*height);
    uint32_t rng=409;
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        double u=x/double(width),v=y/double(height);
        double glow=std::exp(-3.9*std::pow(u-.70,2)-4.8*std::pow(v-.47,2));
        RGB color=night ? mix(0x11102c,0x443799,v) : mix(0xffcfad,0xff7770,v);
        color=mix(color,night?0x845bdb:0xffd47a,.63*glow);
        color=mix(color,night?0x191d54:0xfff4dc,.59*(1-u)*std::exp(-6*std::pow(v-.35,2)));
        if(closeUp) {
            // Keep the violet sky behind the sparks, without titles, stars or scenery.
            double halo=std::exp(-6.8*std::pow(u-.455,2)-4.*std::pow(v-.47,2));
            color=mix(mix(0x0b0d24,0x21184b,v),0x47318c,.75*halo);
        }
        rng=rng*1664525u+1013904223u;
        double grain=((rng>>8)/16777215.-.5)*5+.5;
        auto value=[grain](double k){return std::clamp(int(k*255+grain),0,255);};
        pixels[y*width+x]=0xff000000u|(value(color.r)<<16)|(value(color.g)<<8)|value(color.b);
    }
    auto ctx=CGBitmapContextCreate(pixels.data(),width,height,8,width*4,rgb,kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little);
    CGImageRef img=CGBitmapContextCreateImage(ctx);CGContextRelease(ctx);return img;
}
void sparkle(CGContextRef c,double x,double y,double r) {
    CGContextSaveGState(c);CGContextTranslateCTM(c,x,y);
    CGContextMoveToPoint(c,0,-r);
    for(int i=0;i<4;i++){
        CGContextAddCurveToPoint(c,r*.1,-r*.16,r*.18,-r*.11,r,0);
        CGContextRotateCTM(c,M_PI*.5);
    }
    CGContextFillPath(c);CGContextRestoreGState(c);
}
void horizon(CGContextRef c,double t,double night){
    // Four independent layers keep the horizon in continuous, looping motion.
    struct Dune {double y0,y1,y2,y3,y4,y5,y6;int day[3],dusk[3];};
    static constexpr Dune layers[]={
        {632,578,754,741,728,449,490,{0xffaf75,0xff857c,0xf85766},{0xcb82e6,0x8f76e6,0x516aba}},
        {746,624,648,776,904,619,575,{0xff8073,0xfa5578,0xe12e75},{0xb472e8,0x6e61da,0x6d94ff}},
        {822,721,746,877,1008,702,716,{0xcf5085,0x8b3fa2,0x682ea7},{0x6f4dc9,0x483ec3,0x313896}},
        {885,850,978,968,958,734,795,{0x783295,0x392877,0x20205a},{0x212774,0x1c1c4f,0x0c1146}}
    };
    for(int i=0;i<4;i++){
        auto l=layers[i];
        double phase=2*M_PI*t*fps/count;
        double shift=sin(phase+i*1.3)*124,dy=cos(phase*2+i)*25;
        CGContextSaveGState(c);
        CGContextMoveToPoint(c,-10,l.y0+dy*.6);
        CGContextAddCurveToPoint(c,375+shift,l.y1+dy,610+shift,l.y2+dy,920+shift,l.y3+dy);
        CGContextAddCurveToPoint(c,1230+shift,l.y4+dy,1550+shift*.5,l.y5-dy,1930,l.y6-dy);
        CGContextAddLineToPoint(c,1930,height+1);CGContextAddLineToPoint(c,-10,height+1);
        CGContextClosePath(c);CGContextClip(c);
        auto swatch=[&](int j){return mix(l.day[j],l.dusk[j],night);};
        gradient(c,{0,l.y0},{1820,l.y6+390},swatch(0),swatch(1),swatch(2));
        CGContextRestoreGState(c);
    }
}
void background(CGContextRef c,int frame,double night,CGImageRef day,CGImageRef dusk) {
    const double t=double(frame)/fps;
    CGContextSaveGState(c);CGContextTranslateCTM(c,0,height);CGContextScaleCTM(c,1,-1);
    if(night<1)CGContextDrawImage(c,CGRectMake(0,0,width,height),day);
    if(night>0){CGContextSetAlpha(c,night);CGContextDrawImage(c,CGRectMake(0,0,width,height),dusk);}
    CGContextRestoreGState(c);
    double pressure=0;
    for(int i:taps)if(frame>=i&&frame<i+24){
        double q=(frame-i)/24.;
        pressure-=.025*std::sin(q*M_PI*2)*std::sin(q*M_PI);
    }
    double radius=247*(1+pressure);
    CGContextSaveGState(c);
    CGContextAddEllipseInRect(c,CGRectMake(sunX-radius,sunY-radius,2*radius,2*radius));
    CGContextClip(c);
    gradient(c,{sunX-40,168},{sunX+30,680},mix(0xfffdef,0x8679ff,night),
             mix(0xffedb3,0x4c4bc0,night),mix(0xffae72,0x30288f,night));
    CGContextRestoreGState(c);
    double phase=2*M_PI*t*fps/count;
    constexpr double stars[][3]={{1007,265,21},{1048,232,9},{1579,181,14},{1684,430,19},
        {1727,386,8},{894,607,12},{1170,116,7},{1650,563,8}};
    for(auto &s:stars){
        RGB(0xfff9ec).fill(c,.83);
        sparkle(c,s[0],s[1]+8*sin(phase+s[0]),s[2]*(1+.24*sin(phase*5+s[1])));
    }
    horizon(c,t,night);
}
struct Pose {
    int style;
    double size,x,y,night;
    bool light;
};
Pose pose(int f) {
    // Smoothly steer the virtual mouse. The production renderer computes
    // angle, stick, tap acceleration, scale, opacity, and visibility.
    struct Key {int frame; double x,y,arc;};
    constexpr Key keys[]={
        {0,1290,381,0},{21,1290,381,0},
        {44,1135,309,-25},{62,1320,432,9},{143,1320,432,0},
        {167,1484,343,-72},{216,1484,343,0},{234,1228,415,-32},
        {283,1228,415,0},{327,1320,432,56},{350,1320,432,0},
        {387,1430,316,-55},{410,1430,316,0},
        {447,1201,363,-75},{470,1201,363,0},
        {507,1415,445,67},{530,1415,445,0},
        {565,1210,349,-70},{597,1210,349,0},
        {644,1400,388,71},{674,1400,388,0},
        {726,1277,302,-62},{758,1277,302,0},
        {slash1-15,1400,350,70},{slash1+35,1400,350,0},
        {slash2-14,1220,440,-85},{slash2+38,1220,440,0},
        {profiles+17,1194,392,-45},{profiles+79,1194,392,0},
        {profiles+109,1421,357,66},{profiles+167,1421,357,0},
        {cast1-12,1290,453,-69},{cast1+39,1290,453,0},
        {cast1+110,1192,331,-42},
        {cast2-14,1411,427,59},{cast2+36,1411,427,0},
        {credits+43,1242,344,55},{credits+80,1290,381,-36},{count,1290,381,0}
    };
    double x=0,y=0;
    for(size_t i=1;i<std::size(keys);i++)if(f<=keys[i].frame){
        auto a=keys[i-1],b=keys[i];
        double s=ramp(f,a.frame,b.frame);
        x=lerp(a.x,b.x,s);y=lerp(a.y,b.y,s)+b.arc*4*s*(1-s);break;
    }
    int style=f<300?0:f<540?(f-300)/60:f<sword?4+(f-540)/80:f<profiles?7:f<wand?0:8;
    double size=.855-.12*ramp(f,17,59)+.05*ramp(f,156,184)+.11*ramp(f,294,320)
        +.082*ramp(f,sword-27,sword+18)-.136*ramp(f,profiles-25,profiles+15)
        +.15*ramp(f,wand-27,wand+13);
    return {style,size,x,y,ramp(f,wand-26,wand+12),f>=wand};
}
Pose wandPose(int f) {
    // Return to the opening position for a seamless loop.
    const double lift=1-ramp(f,1,closeUpTap-4);
    const double settle=ramp(f,closeUpTap+49,closeUpCount-8);
    const double u=lift+settle;
    const double arc=4*u*(1-u);
    return {8,1.,focusX+126*u+30*arc,focusY+73*u+(lift>0?-37:10)*arc,1.,true};
}
void key(CGContextRef c,double x,double w,NSString* s,RGB ink) {
    rect(c,x,465,w,74,16,ink,.12);
    rect(c,x,461,w,74,16,0xffffff,.73);
    text(c,s,x+w*.5,510,34,-.7,NSFontWeightSemibold,ink,true);
}
void styleStrip(CGContextRef c,int f,int start,int end,int duration,int first,int total) {
    if(f<start-3 || f>end+3) return;
    double selected=0;
    for(int j=1;j<total;++j) selected+=ramp(f,start+j*duration-6,start+j*duration+6);
    CGContextSaveGState(c);CGContextTranslateCTM(c,139,0);
    CGContextSetAlpha(c,ramp(f,start-3,start+10)-ramp(f,end-10,end+3));
    CGContextBeginTransparencyLayer(c,nullptr);
    rect(c,0,457,16+114*total,112,31,0xffffff,.30);
    rect(c,8+114*selected,465,110,96,24,0xffffff,.94);
    for(int j=0;j<total;j++)PointIcon(c,first+j,false,{63.+114*j,514},58);
    CGContextEndTransparencyLayer(c);CGContextRestoreGState(c);
}
void soundProfiles(CGContextRef c,int f,RGB ink) {
    text(c,@"Sound profiles",-4,362,104,-2.35,NSFontWeightBold,ink);
    text(c,@"Two sounds for the same hand",0,424,42,-.8,NSFontWeightMedium,ink);
    double selected=ramp(f,changeSound-9,changeSound+11);
    rect(c,0,465,462,92,28,0xffffff,.35);
    rect(c,8+224*selected,473,222,76,21,0xffffff,.95);
    for(int i=0;i<2;++i) {
        double x=224*i+44;
        text(c,i==0?@"Pop":@"Glass",x+44,523,36,-.8,NSFontWeightSemibold,ink);
        double pulse=0;
        for(int t:taps) if(t<=f && f<t+22 && i==int(t>changeSound)) pulse=1-ramp(f,t,t+22);
        for(int j=0;j<5;++j) {
            double amp=5+(1+std::cos(3.4*j+.63*f))*pulse*7+4*std::sin(j*M_PI/4);
            rect(c,x-13+j*7,511-amp,4.1,2*amp,2.05,ink);
        }
    }
}
void titles(CGContextRef c,int f,const Pose& p){
    RGB ink=mix(0x211936,0xfffaff,p.night);
    constexpr int cuts[]={0,150,300,360,420,480,540,620,700,sword,profiles,wand,credits,count};
    styleStrip(c,f,300,540,60,0,4);
    styleStrip(c,f,540,profiles,80,4,4);
    constexpr int scenes=std::size(cuts)-1;
    for(int i=0;i<scenes;i++){
        double a=i==0?1:ramp(f,cuts[i]-3,cuts[i]+10);
        double b=i==scenes-1?0:ramp(f,cuts[i+1]-11,cuts[i+1]+3);
        if(a-b<=0)continue;
        CGContextSaveGState(c);CGContextSetAlpha(c,a-b);
        CGContextTranslateCTM(c,139,22*(1-a-b));CGContextBeginTransparencyLayer(c,nullptr);
        if(i==0||i==scenes-1) {
            text(c,@"Pointly",-9,439,196,-6,NSFontWeightBold,ink);
            text(c,i==0?@"for macOS and Windows":@"made by a7mad",
                 1,532,46,-1.15,NSFontWeightMedium,ink);
        }else if(i==1){
            text(c,@"Show & hide",-5,401,126,-3,NSFontWeightBold,ink);
            key(c,0,79,@"⌃",ink);key(c,90,79,@"⌥",ink);key(c,180,79,@"P",ink);
            text(c,@"/",298,509,38,0,NSFontWeightRegular,ink,true);
            key(c,335,102,@"Ctrl",ink);key(c,448,88,@"Alt",ink);key(c,547,79,@"P",ink);
        }else if(i>=2&&i<=9) {
            NSString *title=@[@"Tiny hand",@"Cat paw",@"Middle child",@"Classic arrow",
                              @"Robot",@"Foam finger",@"Dragon",@"Sword"][i-2];
            text(c,title,-5,i==9?355:398,115,-2.7,NSFontWeightBold,ink);
            if(i==9)text(c,@"Tap to slash",0,424,46,-1.0,NSFontWeightMedium,ink);
        }else if(i==10) {
            soundProfiles(c,f,ink);
        }else {
            text(c,@"Magic wand",-5,425,118,-2.7,NSFontWeightBold,ink);
            text(c,@"Tap for golden sparks",0,515,49,-1.1,NSFontWeightMedium,0xffdf92);
        }
        CGContextEndTransparencyLayer(c);CGContextRestoreGState(c);
    }
}
// The PNG is drawn by the overlay's native renderer. Keep the click point
// fixed during the close-up, including while the picture is pressed.
constexpr int pngFrames=6*fps;
constexpr int pngTaps[]={104,166,228};
constexpr CGPoint targets[]={{980,588},{1314,266},{1624,479}};
constexpr double boardX=1370, boardY=527, boardSize=564;
constexpr double hotX=.14, hotY=.05, sampleSize=136., zoom=3.16;
constexpr int navy=0x11192b,mint=0x43e2c5;
double flight(int f){return ramp(f,49,94)-ramp(f,267,327);}
Pose pngPose(int f) {
    constexpr double x=boardX+(hotX-.5)*sampleSize*zoom;
    constexpr double y=boardY+(hotY-.5)*sampleSize*zoom;
    struct Key {int frame; double x,y,arc;};
    constexpr Key keys[]={
        {0,x,y,0},{49,x,y,0},
        {94,targets[0].x,targets[0].y,-66},{124,targets[0].x,targets[0].y,0},
        {156,targets[1].x,targets[1].y,-97},{186,targets[1].x,targets[1].y,0},
        {218,targets[2].x,targets[2].y,-86},{267,targets[2].x,targets[2].y,0},
        {327,x,y,117},{pngFrames,x,y,0}
    };
    for(size_t i=1;i<std::size(keys);++i)if(f<=keys[i].frame){
        auto a=keys[i-1],b=keys[i];
        double u=ramp(f,a.frame,b.frame);
        return {9,.5,lerp(a.x,b.x,u),lerp(a.y,b.y,u)+b.arc*4*u*(1-u),1.,true};
    }
    std::abort();
}
CGImageRef resource(NSString *filename) {
    auto path=[@"Resources" stringByAppendingPathComponent:filename];
    auto provider=CGDataProviderCreateWithFilename(path.fileSystemRepresentation);
    auto image=provider?CGImageCreateWithPNGDataProvider(provider,nullptr,true,kCGRenderingIntentDefault):nullptr;
    if(provider)CGDataProviderRelease(provider);
    if(!image){NSLog(@"Could not open %@",path);std::exit(1);}
    return image;
}
void logo(CGContextRef c,CGImageRef image,double x,double y,double side) {
    CGContextSaveGState(c);CGContextTranslateCTM(c,x,y+side);CGContextScaleCTM(c,1,-1);
    CGContextSetInterpolationQuality(c,kCGInterpolationHigh);
    CGContextDrawImage(c,CGRectMake(0,0,side,side),image);
    CGContextRestoreGState(c);
}
void circle(CGContextRef c,double x,double y,double r,RGB ink,double opacity=1,double line=0) {
    auto bounds=CGRectMake(x-r,y-r,2*r,2*r);
    if(line>0) {
        ink.stroke(c,opacity);CGContextSetLineWidth(c,line);CGContextStrokeEllipseInRect(c,bounds);
    } else {
        ink.fill(c,opacity);CGContextFillEllipseInRect(c,bounds);
    }
}
void glow(CGContextRef c,CGPoint p,double radius,RGB ink,double alpha){
    CGFloat colors[]={ink.r,ink.g,ink.b,alpha, ink.r,ink.g,ink.b,.48*alpha, ink.r,ink.g,ink.b,0};
    auto g=CGGradientCreateWithColorComponents(rgb,colors,nullptr,3);
    CGContextDrawRadialGradient(c,g,p,0,p,radius,0);
    CGGradientRelease(g);
}
// Cache the subtle dot field and the halo over the ink background.
CGImageRef inkBackground() {
    auto c=CGBitmapContextCreate(nullptr,width,height,8,width*4,rgb,kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little);
    RGB(navy).fill(c);CGContextFillRect(c,CGRectMake(0,0,width,height));
    glow(c,{1380,616},870,0x1d5363,.54);
    glow(c,{310,1150},800,0x2a3d5a,.27);
    for(int y=0;y<height;y+=48) for(int x=768;x<width;x+=48){
        double a=.16*ramp(x,768,1220)*ramp(y,0,286)*ramp(height-y,0,234);
        circle(c,x,y,1.62,0xb0e7f5,a);
    }
    auto result=CGBitmapContextCreateImage(c);CGContextRelease(c);return result;
}
void star(CGContextRef c,double x,double y,double radius) {
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,x,y);CGContextScaleCTM(c,radius,radius);
    CGContextMoveToPoint(c,-.085,-.90);
    for(int i=0;i<4;i++) {
        CGContextAddCurveToPoint(c,-.06,-1.035,.06,-1.035,.085,-.90);
        CGContextAddCurveToPoint(c,.187,-.333,.333,-.187,.90,-.085);
        CGContextRotateCTM(c,M_PI*.5);
    }
    CGContextClip(c);
    gradient(c,{-.18,-.7},{.33,.87},0xfff6be,0xffd764,0xff9c2a);
    CGContextRestoreGState(c);
}
void board(CGContextRef c,double amount) {
    if(amount<=0)return;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,boardX,boardY);
    double scale=.81+.19*amount;
    CGContextScaleCTM(c,scale,scale);
    CGContextSetAlpha(c,amount);CGContextBeginTransparencyLayer(c,nullptr);
    constexpr double half=boardSize*.5,cell=boardSize/12;
    rect(c,-half-3,-half-3,boardSize+6,boardSize+6,55,0x86cfda,.38);
    auto path=CGPathCreateWithRoundedRect(CGRectMake(-half,-half,boardSize,boardSize),52,52,nullptr);
    CGContextAddPath(c,path);CGContextClip(c);CGPathRelease(path);
    gradient(c,{-half,-half},{half,half},0x2c435c,0x192d43,0x172338);
    for(int j=0;j<12;j++)for(int i=j%2;i<12;i+=2) {
        RGB(0x060f1c).fill(c,.35);
        CGContextFillRect(c,CGRectMake(i*cell-half,j*cell-half,cell,cell));
    }
    CGContextEndTransparencyLayer(c);CGContextRestoreGState(c);
}
void target(CGContextRef c,int f,int i) {
    auto p=targets[i];
    double a=ramp(f,52+7*i,79+7*i)-ramp(f,267+4*i,287+4*i);
    if(a<=0)return;
    double selected=ramp(f,pngTaps[i],pngTaps[i]+13);
    double pulse=std::sin(M_PI*selected);
    double radius=46*a*(1-.45*pulse+.045*std::sin(.07*f+i));
    glow(c,p,146,mix(0xffbc42,mint,selected),.15*a);
    if(selected<.5)star(c,p.x,p.y,radius);
    else {
        // The clicked star becomes a check. The pointer's own ring is
        // composited over it at the real hotspot by PointDraw.
        circle(c,p.x,p.y,.72*radius,mint);
        CGContextSaveGState(c);CGContextTranslateCTM(c,p.x,p.y);CGContextScaleCTM(c,radius,radius);
        CGContextMoveToPoint(c,-.33,.01);CGContextAddLineToPoint(c,-.10,.24);CGContextAddLineToPoint(c,.35,-.25);
        CGContextSetLineWidth(c,.15);CGContextSetLineCap(c,kCGLineCapRound);
        CGContextSetLineJoin(c,kCGLineJoinRound);RGB(navy).stroke(c);CGContextStrokePath(c);
        CGContextRestoreGState(c);
    }
}
void pngCard(CGContextRef c,int f,CGImageRef icon) {
    const double stage=flight(f),phase=2*M_PI*f/pngFrames;
    logo(c,icon,132,120,130);
    text(c,@"Pointly",275,204,67,-2.5,NSFontWeightBold,0xf4f9ff);
    text(c,@"Custom",136,488,184,-6,NSFontWeightHeavy,0xf5fcff);
    text(c,@"PNG",136,663,184,-6,NSFontWeightHeavy,mint);
    text(c,@"Turn your image into a pointer.",145,754,44,-.9,NSFontWeightMedium,0xb2c7dc);
    text(c,@"made by a7mad",145,940,33,-.35,NSFontWeightMedium,0x9cafc8);

    // A shallow, inclined orbit echoes the stroke around the Pointly icon.
    CGContextSaveGState(c);CGContextTranslateCTM(c,boardX,boardY);
    CGContextRotateCTM(c,-.47+.06*std::sin(phase));
    RGB(0x87f7ed).stroke(c,.26-.17*stage);CGContextSetLineWidth(c,2.3);
    CGContextStrokeEllipseInRect(c,CGRectMake(-504,-206,1008,412));
    for(int i=0;i<2;i++) {
        double angle=phase+i*M_PI;
        double x=504*std::cos(angle),y=206*std::sin(angle);
        circle(c,x,y,12,mint,.12);
        circle(c,x,y,5,mint,.9);
    }
    CGContextRestoreGState(c);
    double card=1-ramp(f,49,74)+ramp(f,293,327);
    board(c,card);
    if(card>0) {
        star(c,1651,252+9*sin(phase),55*card);
        star(c,1054,774+8*sin(phase),27*card);
        star(c,1713,322+7*sin(phase),16*card);
    }
    for(int i=0;i<3;i++)target(c,f,i);
}

// Short, interactive-guide demo. Each chapter triggers the real overlay at
// the marked targets. The first click of a cast uses only the wand sample.
constexpr int guideFrames=18*fps;
constexpr int guideCuts[]={0,218,413,606,840,guideFrames};
constexpr int guideClicks[]={89,162,295,368,490,563,680,935,1008};
constexpr int guideStyles[]={0,1,7,8,9};
int chapter(int f){
    return int(std::upper_bound(std::begin(guideCuts),std::end(guideCuts),f)-guideCuts)-1;
}
constexpr CGPoint guideSpots[]={{1185,520},{1470,377}};
Pose guidePose(int f) {
    int i=chapter(f);
    int tap=guideClicks[i==4?7:2*i];
    double x=0,y=0;
    auto fly=[&](int a,int b,CGPoint from,CGPoint to,double arc){
        double u=ramp(f,a,b);
        x=lerp(from.x,to.x,u);
        y=lerp(from.y,to.y,u)+4*arc*u*(1-u);
    };
    if(f<=tap+16)
        fly(guideCuts[i]+5,tap-12,{1478,455},guideSpots[0],-86);
    else if(i==3)
        fly(tap+28,tap+142,guideSpots[0],{1462,428},56);
    else if(f<=tap+90)
        fly(tap+16,tap+61,guideSpots[0],guideSpots[1],-85);
    else
        fly(tap+90,guideCuts[i+1]-2,guideSpots[1],{1478,455},16);
    return {guideStyles[i],.94,x,y,1.,true};
}
void guideCard(CGContextRef c,int f,CGImageRef icon){
    int i=chapter(f),start=guideCuts[i],end=guideCuts[i+1];
    NSString *titles[] = {@"Tiny hand",@"Cat paw",@"Sword",@"Magic wand",@"Custom PNG"};
    NSString *tips[] = {@"Show the pointer and click.",@"Switch styles as you point.",
        @"Click to draw a slash.",@"Click for golden sparks.",@"Set the tip, then click."};
    NSString *shortcuts[] = {@"P",@"2",@"8",@"9",@"0"};
    const double a=(i?ramp(f,start,start+13):1)*(i==4?1:1-ramp(f,end-13,end));
    logo(c,icon,111,91,117);
    text(c,@"Pointly",240,173,62,-2,NSFontWeightBold,0xf5fbff);
    text(c,@"made by a7mad",122,976,32,-.4,NSFontWeightMedium,0xb2c8de);
    for(int k=0;k<5;k++) {
        double x=1280+k*109;
        rect(c,x,960,94,7,3.5,0x415674);
        double amount=std::clamp((f-guideCuts[k]+1.)/(guideCuts[k+1]-guideCuts[k]),0.,1.);
        if(amount>0.)rect(c,x,960,94*amount,7,3.5,mint);
    }
    CGContextSaveGState(c);
    CGContextSetAlpha(c,a);
    CGContextBeginTransparencyLayer(c,nullptr);
    CGContextTranslateCTM(c,0,14*(1-a));
    text(c,[NSString stringWithFormat:@"0%d   /   05",i+1],125,325,34,.8,NSFontWeightBold,mint);
    text(c,titles[i],116,472,108,-3.1,NSFontWeightBold,0xf5fbff);
    text(c,tips[i],123,551,47,-1,NSFontWeightMedium,0xc2d7eb);
    for(int k=0;k<2;k++){
        double y=692+80*k;
        text(c,k?@"Windows":@"Mac",125,y,34,-.45,NSFontWeightMedium,0x93b2cc);
        text(c,k?@"Ctrl  +  Alt  +":@"Ctrl  +  Option  +",326,y,36,-.45,NSFontWeightSemibold,0xe1f0ff);
        double x=k?569:634;
        rect(c,x,y-44,62,59,14,mint);
        text(c,shortcuts[i],x+31,y-2,38,-.45,NSFontWeightBold,navy,true);
    }
    for(int k=0;k<(i==3?1:2);k++) {
        const auto pos=guideSpots[k];
        int click=guideClicks[(i==4?7:2*i)+k];
        double t=ramp(f,click,click+12);
        double scale=1-.28*std::sin(t*M_PI);
        glow(c,pos,164,mix(0xfabb65,mint,t),.25);
        circle(c,pos.x,pos.y,69*scale,0x192d48);
        circle(c,pos.x,pos.y,69*scale,mix(0xf9cc80,mint,t),.85,3);
        if(t<.5)star(c,pos.x,pos.y,38*scale);
        else {
            CGContextMoveToPoint(c,pos.x-24,pos.y+1);
            CGContextAddLineToPoint(c,pos.x-6,pos.y+18);
            CGContextAddLineToPoint(c,pos.x+26,pos.y-17);
            RGB(mint).stroke(c);CGContextSetLineWidth(c,10);CGContextSetLineCap(c,kCGLineCapRound);
            CGContextSetLineJoin(c,kCGLineJoinRound);CGContextStrokePath(c);
        }
    }
    CGContextEndTransparencyLayer(c);CGContextRestoreGState(c);
}

enum class Film { reel, wand, png, guide };
constexpr int framesFor(Film film) {
    return film==Film::guide?guideFrames:film==Film::png?pngFrames:film==Film::wand?closeUpCount:count;
}
struct Scene {
    Film film;
    CGImageRef day=nullptr,dusk=nullptr,icon=nullptr;
    PointerRef pointer=PointCreate();
    explicit Scene(Film film=Film::reel):film(film){
        if(film==Film::png || film==Film::guide){
            dusk=inkBackground();
            icon=resource(@"Pointly.png");
            auto bitmap=resource(@"Sample.png");
            PointSetImage(pointer,bitmap,sampleSize,hotX,hotY,1.,0.,false,true,true);
            CGImageRelease(bitmap);
        }else{
            if(film==Film::reel)day=sky(false);
            dusk=sky(true,film==Film::wand);
        }
    }
    ~Scene(){
        if(day)CGImageRelease(day);
        if(icon)CGImageRelease(icon);
        CGImageRelease(dusk);PointFree(pointer);
    }
    Pose step(int f){
        Pose p=film==Film::guide?guidePose(f):film==Film::png?pngPose(f):film==Film::wand?wandPose(f):pose(f);
        double t=f/double(fps);
        if(f==0) PointShow(pointer,true,-1);
        if(film==Film::reel && at(showAt,f))PointShow(pointer,true,t);
        if(film==Film::reel && at(hideAt,f))PointShow(pointer,false,t);
        PointOptions(pointer,p.style,p.size,film!=Film::guide,p.light,true);
        if(film==Film::guide?at(guideClicks,f):film==Film::png?at(pngTaps,f):film==Film::wand?f==closeUpTap:at(taps,f))
            PointClickAt(pointer,t,{p.x,p.y});
        PointStep(pointer,t,{p.x,p.y},{width,height},false);
        return p;
    }
    void draw(CGContextRef c,int f,Pose p){
        if(film!=Film::reel) CGContextDrawImage(c,CGRectMake(0,0,width,height),dusk);
        CGContextSaveGState(c);CGContextTranslateCTM(c,0,height);CGContextScaleCTM(c,1,-1);
        if(film==Film::guide){
            guideCard(c,f,icon);
            int i=chapter(f);
            double scale=i==4?1.95:1.30;
            double visible=(i?ramp(f,guideCuts[i],guideCuts[i]+10):1)*(i==4?1:1-ramp(f,guideCuts[i+1]-10,guideCuts[i+1]));
            CGContextSetAlpha(c,visible);
            CGContextBeginTransparencyLayer(c,nullptr);
            CGContextTranslateCTM(c,p.x,p.y);
            CGContextScaleCTM(c,scale,scale);
            CGContextTranslateCTM(c,-p.x,-p.y);
        } else if(film==Film::png){
            pngCard(c,f,icon);
            double scale=lerp(zoom,1.7,flight(f));
            CGContextTranslateCTM(c,p.x,p.y);
            CGContextScaleCTM(c,scale,scale);
            CGContextTranslateCTM(c,-p.x,-p.y);
        } else if(film==Film::wand) {
            CGContextTranslateCTM(c,focusX,focusY);
            CGContextScaleCTM(c,1.20,1.20);
            CGContextTranslateCTM(c,-focusX,-focusY);
        } else {
            background(c,f,p.night,day,dusk);
            titles(c,f,p);
        }
        if(PointActive(pointer))PointDraw(pointer,c,CGPointZero);
        else PointIcon(c,3,false,{p.x+7,p.y+13},33);
        if(film==Film::guide) CGContextEndTransparencyLayer(c);
        CGContextRestoreGState(c);
    }
};
void png(CGContextRef c,NSString* filename) {
    auto image=CGBitmapContextCreateImage(c);
    NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithCGImage:image];
    NSData *data=[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    if(![data writeToFile:filename atomically:YES])std::abort();
    CGImageRelease(image);
}
void preview(NSString *folder) {
    Scene scene;
    auto c=CGBitmapContextCreate(nullptr,width,height,8,width*4,rgb,kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little);
    for(int f=0;f<count;f++) {
        auto p=scene.step(f);
        constexpr int stills[]={0,106,194,348,407,458,518,581,635,746,slash1+10,slash2+10,
                                profiles+52,profiles+133,cast1+20,cast1+45,cast2+26,credits+99};
        if(at(stills,f)){
            scene.draw(c,f,p);png(c,[folder stringByAppendingFormat:@"/%04d.png",f]);
        }
    }
    CGContextRelease(c);
}
void check(bool ok,AVAssetWriter *writer) {
    if(!ok){NSLog(@"Recording error: %@",writer.error);std::exit(1);}
}
struct Effects {
    std::vector<int16_t> pcm;
    CMAudioFormatDescriptionRef description=nullptr;
    static constexpr int batch=sampleRate/fps;
    explicit Effects(Film film):pcm(framesFor(film)*batch) {
        // Mix the same mono effects used by the app. No background track.
        if(film==Film::guide) {
            for(int f:guideClicks) {
                int i=chapter(f);
                if(i==3) add(f,12,.78);
                else add(f,i==1?3:0,.35);
            }
        } else if(film==Film::wand) {
            add(closeUpTap,12,1.0);
        } else {
            for(int i:taps) {
                const int style=pose(i).style;
                if(style==8) add(i,12,1.0);           // Magic only
                else if(style==7) add(i,0,.39);       // Soft
                else if(i<profiles) add(i,5,.49);     // Impact
                else if(i<changeSound) add(i,3,.49);  // Pop
                else add(i,2,.31);                    // Glass
            }
            for(int i:showAt)add(i,7,.37);
            for(int i:hideAt)add(i,10,.37);
        }
        AudioStreamBasicDescription format{};
        format.mSampleRate=sampleRate;format.mFormatID=kAudioFormatLinearPCM;
        format.mFormatFlags=kAudioFormatFlagIsSignedInteger|kAudioFormatFlagIsPacked;
        format.mFramesPerPacket=1;format.mChannelsPerFrame=1;
        format.mBitsPerChannel=16;format.mBytesPerFrame=2;format.mBytesPerPacket=2;
        if(CMAudioFormatDescriptionCreate(nullptr,&format,0,nullptr,0,nullptr,nullptr,&description)) std::abort();
    }
    ~Effects(){CFRelease(description);}
    void add(int frame,int effect,double gain){
        auto data=PointSoundCreate(effect);
        const auto *wav=CFDataGetBytePtr(data);
        const size_t length=CFDataGetLength(data);
        if(length<=44 || (length-44)/2+frame*batch>pcm.size()) {
            fprintf(stderr,"Effect %d is missing or exceeds the demo duration\n",effect);
            std::exit(1);
        }
        for(size_t i=44,j=frame*batch;i+1<length;i+=2,j++){
            int16_t s=static_cast<int16_t>(wav[i]|(wav[i+1]<<8));
            pcm[j]=std::clamp(pcm[j]+int(gain*s),-32768,32767);
        }
        CFRelease(data);
    }
    bool append(AVAssetWriterInput *track,int i) {
        CMBlockBufferRef block=nullptr;
        auto mem=pcm.data()+i*batch;
        if(CMBlockBufferCreateWithMemoryBlock(nullptr,mem,2*batch,kCFAllocatorNull,nullptr,
                                               0,2*batch,0,&block))return false;
        CMSampleTimingInfo timing={CMTimeMake(1,sampleRate),CMTimeMake(i*batch,sampleRate),kCMTimeInvalid};
        CMSampleBufferRef samples=nullptr;
        size_t bytes=2;
        auto err=CMSampleBufferCreateReady(nullptr,block,description,batch,1,&timing,1,&bytes,&samples);
        CFRelease(block);
        if(err)return false;
        bool ok=[track appendSampleBuffer:samples];CFRelease(samples);return ok;
    }
};
void render(NSString *folder,Film film) {
    const int frames=framesFor(film);
    NSString *name=film==Film::guide?@"Pointly-Guide.mp4":film==Film::png?@"Pointly-PNG.mp4":film==Film::wand?@"Pointly-Wand.mp4":@"Pointly-Demo.mp4";
    NSString *file=[folder stringByAppendingPathComponent:name];
    NSError *error=nil;
    auto writer=[AVAssetWriter assetWriterWithURL:[NSURL fileURLWithPath:file] fileType:AVFileTypeMPEG4 error:&error];
    if(!writer){NSLog(@"%@",error);std::exit(1);}
    writer.shouldOptimizeForNetworkUse=YES;
    auto video=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:@{
        AVVideoCodecKey:AVVideoCodecTypeH264,AVVideoWidthKey:@(width),AVVideoHeightKey:@(height),
        AVVideoCompressionPropertiesKey:@{AVVideoAverageBitRateKey:@(film==Film::guide?3600000:12000000),
            AVVideoExpectedSourceFrameRateKey:@(fps),AVVideoMaxKeyFrameIntervalKey:@(fps),
            AVVideoProfileLevelKey:AVVideoProfileLevelH264HighAutoLevel}
    }];
    video.mediaTimeScale=fps*100;
    auto pixels=[AVAssetWriterInputPixelBufferAdaptor assetWriterInputPixelBufferAdaptorWithAssetWriterInput:video
        sourcePixelBufferAttributes:@{(id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),
        (id)kCVPixelBufferWidthKey:@(width),(id)kCVPixelBufferHeightKey:@(height),
        (id)kCVPixelBufferCGImageCompatibilityKey:@YES,(id)kCVPixelBufferCGBitmapContextCompatibilityKey:@YES}];
    [writer addInput:video];
    AVAssetWriterInput *audio=nil;
    std::optional<Effects> effects;
    if(film!=Film::png) {
        effects.emplace(film);
        audio=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeAudio outputSettings:@{
            AVFormatIDKey:@(kAudioFormatMPEG4AAC),AVSampleRateKey:@(sampleRate),AVNumberOfChannelsKey:@1,
            AVEncoderBitRateKey:@128000}];
        [writer addInput:audio];
    }
    check([writer startWriting],writer);
    [writer startSessionAtSourceTime:kCMTimeZero];
    Scene scene(film);
    int f=0,a=audio?0:frames,stalled=0;
    while(f<frames||a<frames) @autoreleasepool {
        check(writer.status==AVAssetWriterStatusWriting,writer);
        bool progress=false;
        if(a<frames&&audio.readyForMoreMediaData){
            check(effects->append(audio,a++),writer);progress=true;
            if(a==frames)[audio markAsFinished];
        }
        if(f<frames&&video.readyForMoreMediaData){
            CVPixelBufferRef buf=nullptr;
            check(!CVPixelBufferPoolCreatePixelBuffer(nullptr,pixels.pixelBufferPool,&buf),writer);
            CVPixelBufferLockBaseAddress(buf,0);
            auto ctx=CGBitmapContextCreate(CVPixelBufferGetBaseAddress(buf),width,height,8,
                     CVPixelBufferGetBytesPerRow(buf),rgb,kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little);
            auto p=scene.step(f);scene.draw(ctx,f,p);
            if(!f && film==Film::reel)png(ctx,[folder stringByAppendingPathComponent:@"Pointly-Cover.png"]);
            CGContextRelease(ctx);CVPixelBufferUnlockBaseAddress(buf,0);
            check([pixels appendPixelBuffer:buf withPresentationTime:CMTimeMake(f,fps)],writer);
            CVPixelBufferRelease(buf);
            f++;progress=true;
            if(f%180==0)fprintf(stderr,"Rendered %d/%d\n",f,frames);
            if(f==frames)[video markAsFinished];
        }
        if(progress)stalled=0;
        else {
            if(++stalled>=5000){
                fprintf(stderr,"Stopped at video %d / audio %d\n",f,a);
                [writer cancelWriting];std::exit(1);
            }
            [NSThread sleepForTimeInterval:.002];
        }
    }
    [writer endSessionAtSourceTime:CMTimeMake(frames,fps)];
    dispatch_semaphore_t done=dispatch_semaphore_create(0);
    [writer finishWritingWithCompletionHandler:^{dispatch_semaphore_signal(done);}];
    dispatch_semaphore_wait(done,DISPATCH_TIME_FOREVER);
    check(writer.status==AVAssetWriterStatusCompleted,writer);
}
}
int main(int argc,char **argv){
    @autoreleasepool {
        if(argc<2)return 2;
        NSString *folder=[NSString stringWithUTF8String:argv[1]];
        if(argc>2 && strcmp(argv[2],"--guide")==0)render(folder,Film::guide);
        else if(argc>2 && strcmp(argv[2],"--png")==0)render(folder,Film::png);
        else if(argc>2) preview(folder);
        else {
            render(folder,Film::wand);
            render(folder,Film::reel);
            render(folder,Film::png);
        }
        CGColorSpaceRelease(rgb);
    }
}
