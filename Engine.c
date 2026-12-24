#include "Engine.h"
#include <string.h>
#include <assert.h>
#include <stdlib.h>

// Keep the creator credit in both Mac slices without drawing it on the water.
__attribute__((used, section("__TEXT,__credits")))
static const char seaWindowCredit[] = "海窗 · 作者 奇思麦";

static CGMutablePathRef pen[128];
static CGPathRef strokePaths[128][4];
static void addStroke(int c,CGPoint *p,int len){
    if(!pen[c])pen[c]=CGPathCreateMutable();
    CGPathMoveToPoint(pen[c],NULL,p[0].x,p[0].y);
    if(len==1)CGPathAddLineToPoint(pen[c],NULL,p[0].x+.0001,p[0].y);
    for(int i=1;i<len;++i)CGPathAddLineToPoint(pen[c],NULL,p[i].x,p[i].y);
}
static void prepare(void){
    if(strokePaths['o'][0])return;
    #include "shapes.inc"
    const double scales[]={1.10,1.52,2.06,2.78},widths[]={1.92,2.53,3.22,3.95};
    for(int c=1;c<128;c++)if(pen[c]){
        double ratio=strchr("()",c)?1.32:strchr("<>[]{}",c)?1.18:1.;
        double w=strchr(".:",c)?1.38:strchr("-_~",c)?.87:strchr("oO",c)?.90:c=='@'?.635:strchr("w#",c)?.84:1.;
        for(int i=0;i<4;i++){
            CGAffineTransform scale=CGAffineTransformMakeScale(scales[i]*ratio,scales[i]);
            CGPathRef center=CGPathCreateCopyByTransformingPath(pen[c],&scale);
            strokePaths[c][i]=CGPathCreateCopyByStrokingPath(center,NULL,widths[i]*w,kCGLineCapRound,kCGLineJoinRound,2);
            CGPathRelease(center);
        }
        CGPathRelease(pen[c]);pen[c]=NULL;
    }
}
void drawLetter(CGContextRef ctx,int c,int size,CGFloat x,CGFloat y,CGFloat zoom,uint32_t rgb){
    if(!strokePaths[c][size])prepare();
    CGContextSaveGState(ctx);
    CGContextTranslateCTM(ctx,x,y);
    if(zoom!=1)CGContextScaleCTM(ctx,zoom,zoom);
    CGContextSetRGBFillColor(ctx,((rgb>>16)&255)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,1);
    CGContextAddPath(ctx,strokePaths[c][size]);
    CGContextFillPath(ctx);
    CGContextRestoreGState(ctx);
}
static CGContextRef world;
static void glyph(double x,double y,int c,int size,unsigned color){
    drawLetter(world,c,size,x+.5,y+.5,1,color);
}
static int span=217;
#include "simulation.inc"

// Keep the middle of the scene in view and maintain local distances during
// a resize. The horse remains attached to its frond on the outer edge.
void setOceanAspect(double ratio){
    int next=cap((int)(217*ratio+.5),217,32768);
    if(next==span)return;
    int before=population(),delta=Q(next-span),shift=delta/2;
    span=next;
    int limit=population();
    // Keep trail samples in each school's local coordinates.
    for(int g=0;g<GROUPS;g++)if(pods[g].dir)pods[g].origin+=shift;
    if(pony.dir<0)pony.x+=delta;
    int dx=cap(crab.x+shift,Q(47),Q(span-48))-crab.x;
    crab.x+=dx;crab.tip.x+=dx;crab.origin.x+=dx;crab.prize.x+=dx;
    crab.home=cap(crab.home+dx,Q(47),Q(span-48));
    crab.refuge=cap(crab.refuge+dx,Q(48),Q(span-49));
    goal.x+=dx;
    for(int i=0;i<COUNT(air);i++)if(air[i].life>=0)air[i].x+=shift;
    for(int i=0;i<N;i++){
        if(active(i)){
            fish[i].x+=i==crab.target?dx:shift;
            int margin=halfw[fish[i].kind]+22;
            if(delta<0 && (fish[i].x < -Q(margin) || fish[i].x>Q(span+margin))){
                retire(i);
                if(i==BIG)hunter=(Hunter){.target=-1,.spout=-1};
            }
        }else if(i>=before && i<limit && !(crab.mode==CARRY && crab.held==i)){
            visitor(i,1);
        }
    }
    if(t==0){
        openShoals();
    }
}
void beginOcean(uint32_t seed,uint32_t progress){
    prepare();
    span=217;
    start_seeded(seed);restore_growth(progress);
}
void advanceOcean(int frames){while(frames-->0)tick();}
void drawOcean(CGContextRef ctx,CGRect rect){
    CGContextSaveGState(ctx);
    CGContextClipToRect(ctx,rect);
    CGContextTranslateCTM(ctx,rect.origin.x,CGRectGetMaxY(rect));
    CGContextScaleCTM(ctx,rect.size.height/217.,-rect.size.height/217.);
    CGContextSetShouldAntialias(ctx,true);
    world=ctx;
    compose();
    world=NULL;
    CGContextRestoreGState(ctx);
}
