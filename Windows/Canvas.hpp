#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <cmath>
#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <vector>
#include "../Core/Pointer.hpp"
#include "ImageSettings.hpp"

namespace desktop {
using namespace Gdiplus;
using std::max;
using std::min;

struct ImageAsset {
    std::unique_ptr<Bitmap> pixels;
    int width=0,height=0;
    bool loaded() const { return bool(pixels); }
};

struct Canvas {
    Graphics &g;
    GraphicsPath path{FillModeWinding};
    PointF current{};
    Bitmap *source;
    explicit Canvas(Graphics &graphics,Bitmap *src=nullptr):g(graphics),source(src) {}
    void image(const pointly::ImagePose &p) {
        if (!source || p.opacity<=0 || p.w<=0 || p.h<=0) return;
        auto state=g.Save();
        g.TranslateTransform(REAL(p.x),REAL(p.y));
        g.RotateTransform(REAL(p.angle*57.29577951308232));
        if (p.mirror) g.ScaleTransform(-1.f,1.f);
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        ImageAttributes attrs;
        attrs.SetWrapMode(WrapModeTileFlipXY);
        if (p.opacity<1) {
            ColorMatrix tint{};
            for (int i=0;i<5;++i) tint.m[i][i]=1;
            tint.m[3][3]=REAL(p.opacity);
            attrs.SetColorMatrix(&tint,ColorMatrixFlagsDefault,ColorAdjustTypeBitmap);
        }
        RectF dest(REAL(-p.hotX*p.w),REAL(-p.hotY*p.h),REAL(p.w),REAL(p.h));
        g.DrawImage(source,dest,0.f,0.f,REAL(source->GetWidth()),REAL(source->GetHeight()),UnitPixel,&attrs);
        g.Restore(state);
    }
    static Color rgba(unsigned c) { return Color((c<<24)|(c>>8)); }
    void begin() { path.Reset(); path.SetFillMode(FillModeWinding); }
    void move(double x,double y) { path.StartFigure(); current=PointF(x,y); }
    void line(double x,double y) { PointF p(x,y); path.AddLine(current,p); current=p; }
    void curve(double ax,double ay,double bx,double by,double x,double y) {
        PointF p(x,y); path.AddBezier(current,PointF(ax,ay),PointF(bx,by),p); current=p;
    }
    void close() { path.CloseFigure(); }
    void paint(unsigned fill, unsigned outline, double width) {
        if (fill) { SolidBrush brush(rgba(fill)); g.FillPath(&brush,&path); }
        if (outline && width>0) {
            Pen pen(rgba(outline),REAL(width));
            pen.SetLineJoin(LineJoinRound); pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
            g.DrawPath(&pen,&path);
        }
    }
    void stick(double x1,double y1,double x2,double y2,double width,unsigned col) {
        if (std::hypot(x2-x1,y2-y1)<.01 || width<=0) return;
        PointF a(x1,y1), b(x2,y2);
        Color colors[] = {rgba(col), rgba(col), rgba(col&0xffffff00)};
        REAL positions[]={0,.18f,1};
        LinearGradientBrush gradient(a,b,colors[0],colors[2]);
        gradient.SetInterpolationColors(colors,positions,3);
        Pen pen(&gradient,REAL(width));
        g.DrawLine(&pen,a,b);
    }
};

// A top-down premultiplied DIB gives true per-pixel transparency. Reuse the
// backing store across frames even when the moving stick changes dimensions.
struct Surface {
    HDC dc=CreateCompatibleDC(nullptr);
    HBITMAP image=nullptr;
    HGDIOBJ old=nullptr;
    BYTE *pixels=nullptr;
    int w=0,h=0;
    Surface() = default;
    Surface(const Surface&)=delete;
    Surface &operator=(const Surface&)=delete;
    void clear() {
        if (image) { SelectObject(dc,old); DeleteObject(image); image=nullptr; }
        pixels=nullptr; w=h=0;
    }
    ~Surface() { clear(); if (dc) DeleteDC(dc); }
    bool ensure(int width,int height) {
        if (!dc || width<1 || height<1 || width>8192 || height>8192) return false;
        if (w>=width && h>=height) return true;
        int newW=max(w,(width+127)&~127), newH=max(h,(height+127)&~127);
        clear();
        BITMAPINFO info{};
        auto &header=info.bmiHeader;
        header.biSize=sizeof(header); header.biWidth=newW; header.biHeight=-newH;
        header.biBitCount=32; header.biPlanes=1; header.biCompression=BI_RGB;
        image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
        if (!image) return false;
        old=SelectObject(dc,image); w=newW; h=newH;
        return true;
    }
    template<class Draw>
    bool paint(HWND hwnd,int x,int y,int width,int height,Draw draw) {
        if (!ensure(width,height)) return false;
        {
            Bitmap target(width,height,w*4,PixelFormat32bppPARGB,pixels);
            Graphics g(&target);
            g.Clear(Color(0,0,0,0));
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(PixelOffsetModeHalf);
            g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
            draw(g);
            g.Flush(FlushIntentionSync);
        }
        if (!hwnd) return true;
        POINT destination{x,y}, source{};
        SIZE size{width,height};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        return !!UpdateLayeredWindow(hwnd,nullptr,&destination,&size,dc,&source,0,&blend,ULW_ALPHA);
    }
};

struct Box {
    float x,y,w,h;
    bool contains(float px,float py) const { return px>=x && px<x+w && py>=y && py<y+h; }
    Box inset(float d) const { return {x+d,y+d,w-d*2,h-d*2}; }
    RectF rect() const { return RectF(x,y,w,h); }
};

inline void rounded(GraphicsPath &p,Box b,float radius) {
    auto [x,y,w,h]=b;
    float d=min(min(w,h),radius*2);
    if (d<=0) { p.AddRectangle(b.rect()); return; }
    p.AddArc(x,y,d,d,180,90); p.AddArc(x+w-d,y,d,d,270,90);
    p.AddArc(x+w-d,y+h-d,d,d,0,90); p.AddArc(x,y+h-d,d,d,90,90); p.CloseFigure();
}

constexpr unsigned white=0xfff1f6ff, muted=0xffacbfd7, mint=0xff43e2c5;
constexpr unsigned ink=0xff11192b, card=0xff202d44, onMint=0xff092921;
struct UI {
    Graphics &g;
    Canvas canvas;
    FontFamily font{L"Segoe UI"};
    FontFamily symbols{L"Segoe MDL2 Assets"};
    pointly::ImageOptions options;
    explicit UI(Graphics &graphics,Bitmap *src,const pointly::ImageOptions &image):
        g(graphics),canvas(g,src),options(image) {}
    void logo(Box b,Bitmap *mark) {
        if (mark) g.DrawImage(mark,b.rect());
    }
    void box(Box b,float r,unsigned color,unsigned edge=0,float width=1) {
        GraphicsPath p;
        rounded(p,b,r);
        if (color) { SolidBrush fill{Color(color)}; g.FillPath(&fill,&p); }
        if (edge) { Pen pen(Color(edge),width); g.DrawPath(&pen,&p); }
    }
    void text(Box b,const wchar_t* value,float size=14,unsigned color=white,
              StringAlignment align=StringAlignmentNear,bool bold=false,bool symbol=false) {
        Font f(symbol?&symbols:&font,size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
        StringFormat format(StringFormatFlagsNoWrap);
        format.SetLineAlignment(StringAlignmentCenter); format.SetAlignment(align);
        format.SetTrimming(StringTrimmingEllipsisCharacter);
        SolidBrush brush{Color(color)};
        g.DrawString(value,-1,&f,b.rect(),&format,&brush);
    }
    void glyph(Box b,const wchar_t* symbol,float size=16,unsigned color=white) {
        text(b,symbol,size,color,StringAlignmentCenter,false,true);
    }
    void icon(Box b,int style,bool light,float length) {
        pointly::icon(canvas,style,light,b.x+b.w/2,b.y+b.h/2,length,options);
    }
    void line(float x1,float y1,float x2,float y2,unsigned c,float width=1) {
        Pen p(Color(c),width); g.DrawLine(&p,x1,y1,x2,y2);
    }
};
}
