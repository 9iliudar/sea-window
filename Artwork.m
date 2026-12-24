#import <Cocoa/Cocoa.h>
#import "Engine.h"
static void artwork(CGContextRef c) {
    CGContextTranslateCTM(c,0,1024);CGContextScaleCTM(c,8,-8);
    CGPathRef shape=CGPathCreateWithRoundedRect(CGRectMake(11,11,106,106),24,24,NULL);
    CGContextSaveGState(c);
    CGContextAddPath(c,shape);
    CGContextSetShadowWithColor(c,CGSizeMake(0,-1),2,NSColor.blackColor.CGColor);
    CGContextSetRGBFillColor(c,0,0,0,1);CGContextFillPath(c);
    CGContextRestoreGState(c);
    CGContextAddPath(c,shape);CGContextClip(c);CGPathRelease(shape);
    CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();
    CGFloat rgb[]={.015,.18,.22,1,.006,.052,.097,1,0,.01,.03,1};
    CGGradientRef gradient=CGGradientCreateWithColorComponents(cs,rgb,NULL,3);
    CGContextDrawLinearGradient(c,gradient,CGPointMake(50,11),CGPointMake(50,117),0);
    CGGradientRelease(gradient);CGColorSpaceRelease(cs);
    #define letter(ch,x,y,z,c0) drawLetter(c,ch,1,x,y,z,c0)
    for(int d=-1;d<=1;d+=2){
        letter(d<0?'/':92,64+d*12,94,.79,0xffbd23);
        letter(d<0?'/':92,64+d*25,91,.83,0xff7731);
        letter(d<0?92:'/',64+d*28,76,.85,0xffaf1e);
        letter(d<0?'(':')',64+d*18,78,1.64,0xff8f23);
        letter('V',64+d*34,63,1.4,0xff522a);
        letter('o',64+d*7.4,70,1.1,0xfff6c5);
    }
    letter('w',64,81,1.14,0xff9e47);
    letter('>',44,38,.96,0x00a4fa);
    letter('<',57,38,.96,0x00f3fa);
    letter('o',70,38,1,0xbafffb);
    letter('>',83,38,.96,0x20efc6);
    letter('o',96,31,.38,0x5fffd8);
    letter('.',90,24,.62,0x5fffd8);
    letter('+',30,43,.48,0x199ca2);
}
int main(void){@autoreleasepool{
    NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:1024 pixelsHigh:1024 bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    artwork([NSGraphicsContext graphicsContextWithBitmapImageRep:rep].CGContext);
    return [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:@"build/mark.png" atomically:YES]?0:1;
}}
