#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <CoreFoundation/CoreFoundation.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct PointerState *PointerRef;
PointerRef PointCreate(void);
void PointResetDisplay(PointerRef state);
void PointSetImage(PointerRef state,CGImageRef bitmap,double size,double hotX,double hotY,
                   double opacity,double rotation,bool mirror,bool press,bool ring);
void PointSetImageIcon(CGImageRef bitmap);
void PointFree(PointerRef state);
void PointShow(PointerRef state, bool on, double time);
void PointClick(PointerRef state, double time);
void PointClickAt(PointerRef state,double time,CGPoint xy);
void PointOptions(PointerRef state,int style,double size,bool stick,bool light,bool flashes);
bool PointStep(PointerRef state,double time,CGPoint cursor,CGSize screen,bool pressed);
bool PointActive(PointerRef state);
CGRect PointBounds(PointerRef state);
void PointDraw(PointerRef state,CGContextRef context,CGPoint origin);
void PointIcon(CGContextRef context,int style,bool light,CGPoint center,double height);
CFDataRef PointSoundCreate(int effect) CF_RETURNS_RETAINED;
#ifdef __cplusplus
}
#endif
