// Offline artwork generator. Render isolated specimens using the same C code
// and glyph paths as the live scene. No user preferences or screenshots.
#import <Cocoa/Cocoa.h>
#include "Engine.c"

static void plate(int n){
    beginOcean(103,9);
    for(int k=0;k<N;k++)swim[k].live=0;
    crab.x=Q(500);pony.rest=20;
    int x=108,y=108,w=120;
    if(n<6){w=116;}
    else if(n<16)w=(int[]){174,148,88,73,107,227,65,83,78,88}[n-6];
    else if(n==16)w=187;
    else if(n==17){y=196;w=70;}
    else if(n==18){w=50;}
    else if(n==19){y=205;w=56;}
    else if(n==20){y=196;w=77;}
    else if(n==21||n==22){w=114;y=183;}
    else if(n<28){w=177;y=170;}
    else if(n==28){w=53;y=205;}
    else w=32;
    CGContextSaveGState(world);
    CGContextTranslateCTM(world,300,195);
    CGContextScaleCTM(world,600./w,-600./w);
    CGContextTranslateCTM(world,-x,-y);
    if(n<6){
       chooseCrab(n);crab.x=Q(x);crab.y=Q(y+7);
       drawCrab();
    }else if(n<16){
       int kind=(int[]){GROUPER,JACK,WRASSE,FUSILIER,BUTTERFLY,HUMPBACK,CHROMIS,DARTFISH,SHRIMPGOBY,FLYING}[n-6];
       int slot=kind==WRASSE?CLEANER:kind==SHRIMPGOBY?GUARD:BIG;
       arrive(slot,1,x,y,kind,kind==GROUPER?0:2,0,0);
       drawFish(slot);
    }else if(n==16){
       pony=(Horse){.x=Q(102),.y=Q(y),.dir=1,.blink=47};
       drawHorse();
    }else if(n==17){
       bay.sand=x;bay.shrimp=256;swim[GUARD].live=1;burrows();
    }else if(n==18){
       chooseCrab(BOXER);claws(1,(Pt){Q(x),Q(y+2)},looks[BOXER],0,0);
    }else if(n==19)starfish(x,0);
    else if(n==20)oyster(x,399);
    else if(n==21||n==22)coral(x,5,1,n==22,0);
    else if(n<28)stalk(x,6,0,-80,n-23);
    else if(n==28)shoot(x,2,0,0);
    else if(n==29)type(Q(x),Q(y),'+',0,ICE);
    else leafGlyph(Q(x-2),Q(y));
    CGContextRestoreGState(world);
}
int main(void){@autoreleasepool{
    for(int n=0;n<31;n++)@autoreleasepool{
        NSBitmapImageRep *b=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:600 pixelsHigh:390 bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
        NSGraphicsContext *gc=[NSGraphicsContext graphicsContextWithBitmapImageRep:b];
        world=gc.CGContext;
        plate(n);
        NSData *data=[b representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        if(![data writeToFile:[NSString stringWithFormat:@"guide/marks/%d.png",n] atomically:YES])return 1;
    }
    return 0;
}}
