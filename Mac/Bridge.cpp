#include "Bridge.h"
#include "../Core/Pointer.hpp"
#include "../Core/Sound.hpp"

// Both the overlay and thumbnail drawing run on the app's main thread.
// The bridge owns its copies even when the Swift import view is dismissed.
struct ImageRef {
    CGImageRef bitmap=nullptr;
    void set(CGImageRef next) {
        if(next==bitmap) return;
        if(next) CGImageRetain(next);
        if(bitmap) CGImageRelease(bitmap);
        bitmap=next;
    }
    ~ImageRef(){set(nullptr);}
};
static ImageRef thumbnail;
struct Quartz {
    CGContextRef c;
    CGImageRef bitmap;
    explicit Quartz(CGContextRef context,CGImageRef source):c(context),bitmap(source) {
        CGContextSetLineJoin(c,kCGLineJoinRound);
        CGContextSetLineCap(c,kCGLineCapRound);
    }
    void begin(){CGContextBeginPath(c);}
    void move(double x,double y){CGContextMoveToPoint(c,x,y);}
    void line(double x,double y){CGContextAddLineToPoint(c,x,y);}
    void curve(double x,double y,double i,double j,double u,double v){CGContextAddCurveToPoint(c,x,y,i,j,u,v);}
    void close(){CGContextClosePath(c);}
    static double channel(unsigned color,int shift){return ((color>>shift)&255)/255.;}
    void paint(unsigned f,unsigned s,double w){
        if(f&255) CGContextSetRGBFillColor(c,channel(f,24),channel(f,16),channel(f,8),channel(f,0));
        if(s&255) {
            CGContextSetRGBStrokeColor(c,channel(s,24),channel(s,16),channel(s,8),channel(s,0));
            CGContextSetLineWidth(c,w);
        }
        CGContextDrawPath(c, (s&255)?((f&255)?kCGPathFillStroke:kCGPathStroke):kCGPathFill);
    }
    void image(const pointly::ImagePose& p) {
        if(!bitmap)return;
        CGContextSaveGState(c);
        CGContextTranslateCTM(c,p.x,p.y);
        CGContextRotateCTM(c,p.angle);
        CGContextScaleCTM(c,p.mirror ? -1:1,-1);
        CGContextSetInterpolationQuality(c,kCGInterpolationHigh);
        CGContextSetAlpha(c,p.opacity);
        CGContextDrawImage(c,CGRectMake(-p.hotX*p.w,(p.hotY-1)*p.h,p.w,p.h),bitmap);
        CGContextRestoreGState(c);
    }
    void stick(double x,double y,double u,double v,double width,unsigned color){
        CGContextSaveGState(c);
        begin(); move(x,y); line(u,v); CGContextSetLineWidth(c,width);
        CGContextSetLineCap(c,kCGLineCapButt);
        CGContextReplacePathWithStrokedPath(c); CGContextClip(c);
        double k=channel(color,24),a=channel(color,0);
        CGFloat values[]={k,k,k,a,k,k,k,a,k,k,k,0}, stops[]={0,.18,1};
        auto rgb=CGColorSpaceCreateDeviceRGB();
        auto gradient=CGGradientCreateWithColorComponents(rgb,values,stops,3);
        CGContextDrawLinearGradient(c,gradient,{x,y},{u,v},0);
        CGGradientRelease(gradient); CGColorSpaceRelease(rgb); CGContextRestoreGState(c);
    }
};
struct PointerState {pointly::Motion m; pointly::Options o; ImageRef image;};
PointerRef PointCreate(){return new PointerState;}
void PointResetDisplay(PointerRef p){p->m.resetDisplay();}
void PointSetImage(PointerRef p,CGImageRef bitmap,double size,double hotX,double hotY,
                   double opacity,double rotation,bool mirror,bool press,bool ring) {
    p->image.set(bitmap);
    auto w=bitmap?double(CGImageGetWidth(bitmap)):0.,h=bitmap?double(CGImageGetHeight(bitmap)):0.;
    p->o.image={w,h,size,hotX,hotY,opacity,rotation,mirror,press,ring};
}
void PointSetImageIcon(CGImageRef bitmap){thumbnail.set(bitmap);}
void PointFree(PointerRef p){delete p;}
void PointShow(PointerRef p,bool on,double now){p->m.show(on,now);}
void PointClick(PointerRef p,double now){p->m.click(now,p->o.style);}
void PointClickAt(PointerRef p,double now,CGPoint xy){p->m.click(now,p->o.style,xy.x,xy.y);}
void PointOptions(PointerRef p,int style,double size,bool stick,bool light,bool flashes){
    if(p->o.style!=style) p->m.resetDisplay();
    p->o={style,stick,light,flashes,size,p->o.image};
}
bool PointStep(PointerRef p,double now,CGPoint xy,CGSize wh,bool pressed){return p->m.step(now,xy.x,xy.y,wh.width,wh.height,pressed);}
bool PointActive(PointerRef p){return p->m.active();}
CGRect PointBounds(PointerRef p){
    auto r=pointly::bounds(p->m,p->o);
    return CGRectMake(r.left,r.top,r.right-r.left,r.bottom-r.top);
}
void PointDraw(PointerRef p,CGContextRef c,CGPoint origin){
    if(!p->m.active()) return;
    Quartz q(c,p->image.bitmap);
    auto pose=p->m;
    if(pose.alpha<1) {
        CGContextSaveGState(c); CGContextSetAlpha(c,pose.alpha);
        CGContextBeginTransparencyLayer(c,nullptr); pose.alpha=1;
        pointly::draw(q,pose,p->o,-origin.x,-origin.y);
        CGContextEndTransparencyLayer(c); CGContextRestoreGState(c);
    } else pointly::draw(q,pose,p->o,-origin.x,-origin.y);
}
void PointIcon(CGContextRef c,int style,bool light,CGPoint center,double length){
    pointly::ImageOptions image;
    if(thumbnail.bitmap){
        image.width=CGImageGetWidth(thumbnail.bitmap); image.height=CGImageGetHeight(thumbnail.bitmap);
    }
    Quartz q(c,thumbnail.bitmap); pointly::icon(q,style,light,center.x,center.y,length,image);
}
CFDataRef PointSoundCreate(int effect){
    auto wav=pointly::sound(effect,1);
    return CFDataCreate(nullptr,wav.data(),wav.size());
}
