#pragma once
#include <stdint.h>
void beginOcean(uint32_t seed,uint32_t progress);
void setOceanAspect(double ratio);
void advanceOcean(int frames);
typedef void OceanGlyph(void *context,double x,double y,int letter,int size,uint32_t rgb);
void paintOcean(OceanGlyph *paint,void *context);
#ifdef __APPLE__
#include <CoreGraphics/CoreGraphics.h>
void drawOcean(CGContextRef context, CGRect rect);
void drawLetter(CGContextRef ctx,int letter,int size,CGFloat x,CGFloat y,CGFloat zoom,uint32_t rgb);
#endif
unsigned growth(void);
int call_horse(void);
int request_ambush(void);
int display_mood(void);
unsigned feed(unsigned);
