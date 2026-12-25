#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <stdint.h>
void beginOcean(uint32_t seed,uint32_t progress);
void setOceanAspect(double ratio);
void advanceOcean(int frames);
void drawOcean(CGContextRef context, CGRect rect);
void drawLetter(CGContextRef ctx,int letter,int size,CGFloat x,CGFloat y,CGFloat zoom,uint32_t rgb);
unsigned growth(void);
int call_horse(void);
int request_ambush(void);
int display_mood(void);
unsigned feed(unsigned);

// One entry per species in the current view. Strings are immutable UTF-8.
typedef struct {const char *name,*behavior;int count;} Sighting;
enum { MAX_SIGHTINGS=11 };
int sightings(Sighting out[MAX_SIGHTINGS]);
