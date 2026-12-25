#include "Engine.h"
#include <string.h>
#include <assert.h>
#include <stdlib.h>

#ifdef __APPLE__
#include "Strokes.h"
// Keep the creator credit in both Mac slices without drawing it on the water.
__attribute__((used, section("__TEXT,__credits")))
static const char seaWindowCredit[] = "海窗 · 作者 奇思麦";

static CGMutablePathRef pen[128];
static CGPathRef strokePaths[128][4];
static void addStroke(int c,const StrokePoint *p,int len){
    if(!pen[c])pen[c]=CGPathCreateMutable();
    CGPathMoveToPoint(pen[c],NULL,p[0].x,p[0].y);
    if(len==1)CGPathAddLineToPoint(pen[c],NULL,p[0].x+.0001,p[0].y);
    for(int i=1;i<len;++i)CGPathAddLineToPoint(pen[c],NULL,p[i].x,p[i].y);
}
static void prepare(void){
    if(strokePaths['o'][0])return;
    for(size_t i=0;i<sizeof(strokes)/sizeof(*strokes);i++)
        addStroke(strokes[i].letter,strokes[i].points,strokes[i].count);
    for(int c=1;c<128;c++)if(pen[c]){
        for(int i=0;i<4;i++){
            StrokeStyle style=strokeStyle(c,i);
            CGAffineTransform scale=CGAffineTransformMakeScale(style.x,style.y);
            CGPathRef center=CGPathCreateCopyByTransformingPath(pen[c],&scale);
            strokePaths[c][i]=CGPathCreateCopyByStrokingPath(center,NULL,style.width,kCGLineCapRound,kCGLineJoinRound,2);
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
static void macGlyph(void *ctx,double x,double y,int c,int size,uint32_t color){
    drawLetter(ctx,c,size,x,y,1,color);
}
#endif

static OceanGlyph *paintGlyph;
static void *world;
static void glyph(double x,double y,int c,int size,unsigned color){
    paintGlyph(world,x+.5,y+.5,c,size,color);
}
static int span=217;
#include "simulation.inc"

// Keep the middle of the scene in view and maintain local distances during
// a resize. The horse remains attached to its frond on the outer edge.
void setOceanAspect(double ratio){
    int next=cap((int)(217*ratio+.5),217,32768);
    if(next==span)return;
    int before=population(),delta=Q(next-span),shift=delta/2;
    Habitat previous=bay;
    span=next;
    mapHabitat();
    if(hunter.station)leaveClinic();
    hunter.cover=hunter.ledge=hunter.returning=0;
    swim[CLEANER].anchor=Q(bay.clinic);
    int limit=population();
    // Keep trail samples in each school's local coordinates.
    for(int g=0;g<GROUPS;g++)if(pods[g].dir)pods[g].origin+=shift;
    if(pony.dir<0){pony.x+=delta;if(pony.preyX)pony.preyX+=delta;}
    int dx=cap(crab.x+shift,Q(47),Q(span-48))-crab.x;
    crab.x+=dx;crab.tip.x+=dx;crab.origin.x+=dx;crab.prize.x+=dx;
    crab.home=cap(crab.home+dx,Q(47),Q(span-48));
    crab.refuge=cap(crab.refuge+dx,Q(48),Q(span-49));
    goal.x=cap(goal.x+dx,Q(9),Q(span-10));
    // An oyster belongs to the coastline, which can change on resize.
    if(crab.mode==PROBE)state(ROAM);
    for(int i=0;i<COUNT(air);i++)if(air[i].life>=0)air[i].x+=shift;
    for(int i=0;i<N;i++){
        if(active(i)){
            int offset=i==crab.target?dx:shift;
            // Move a resident with its refuge, even if the channel is widened
            // by a full display. An animal being chased keeps its trajectory.
            if(i!=crab.target && i!=hunter.target){
                if(i>=REEF && i<SCHOOL)offset=Q(bay.coral-previous.coral);
                if(i==CLEANER)offset=Q(bay.clinic-previous.clinic);
                if(i==DART)offset=Q(bay.hole-previous.hole);
                if(i==GUARD)offset=Q(bay.sand-previous.sand);
            }
            fish[i].x+=offset;
            if(fish[i].kind==BUTTERFLY)swim[i].action=0;
            int margin=halfw[fish[i].kind]+22;
            if(delta<0 && (fish[i].x < -Q(margin) || fish[i].x>Q(span+margin))){
                retire(i);
                if(i==BIG)hunter=(Hunter){.target=-1};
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
#ifdef __APPLE__
    prepare();
#endif
    span=217;
    start_seeded(seed);restore_growth(progress);
}
void advanceOcean(int frames){while(frames-->0)tick();}
void paintOcean(OceanGlyph *paint,void *context){
    paintGlyph=paint;
    world=context;
    compose();
    world=NULL;
    paintGlyph=NULL;
}
#ifdef __APPLE__
void drawOcean(CGContextRef ctx,CGRect rect){
    CGContextSaveGState(ctx);
    CGContextClipToRect(ctx,rect);
    CGContextTranslateCTM(ctx,rect.origin.x,CGRectGetMaxY(rect));
    CGContextScaleCTM(ctx,rect.size.height/217.,-rect.size.height/217.);
    CGContextSetShouldAntialias(ctx,true);
    paintOcean(macGlyph,ctx);
    CGContextRestoreGState(ctx);
}
#endif

int sightings(Sighting out[MAX_SIGHTINGS]){
    static const char *names[]={
        "东星斑","蓝鳍鲹","清洁鱼","黄尾乌尾鮗",NULL,"人字蝶鱼",
        "座头鲸",NULL,"蓝绿雀鲷","雷达鱼","虾虎鱼","飞鱼"
    };
    Sighting list[COUNT(names)]={0};
    for(int i=0;i<N;i++)if(visible(i)){
        int kind=fish[i].kind;
        int key=kind==YOUNG_WHALE?HUMPBACK:kind==LARGE_FUSILIER?FUSILIER:kind;
        Sighting *item=list+key;
        item->name=names[key];
        item->count++;
        Swim a=swim[i];
        switch(key){
        case GROUPER: case JACK:
            item->behavior=hunter.cleaning?"张嘴接受清洁":hunter.station?"接近清洁站":
                hunter.returning?"退回礁旁":hunter.locked?"突袭":hunter.target>=0?"盯住猎物":
                hunter.cover && a.dx<95?"礁旁伏击":"巡游";break;
        case WRASSE:item->behavior=hunter.cleaning?"清理嘴边和鳃盖":"清洁站附近";break;
        case FUSILIER:
            if(!item->behavior || inSchool(i))item->behavior=inSchool(i)?"结群穿行":"游弋";
            break;
        case BUTTERFLY:
            if(a.action && fish[i].tilt>90)item->behavior="低头啄食";
            else if(!item->behavior)item->behavior="沿礁觅食";
            break;
        case HUMPBACK:
            item->behavior=visible(CALF) && visible(BIG)?"母幼同行":
                kind==YOUNG_WHALE?"幼鲸":"过境";break;
        case CHROMIS:
            if(!item->behavior || a.alarm)item->behavior=a.alarm?"钻入珊瑚":"珊瑚上方悬游";
            break;
        case DARTFISH:item->behavior=a.alarm?"回洞避险":a.action?"啄食":"迎流悬停";break;
        case SHRIMPGOBY:item->behavior=a.action?"甩尾报警":a.alarm?"缩回沙洞":"为枪虾放哨";break;
        case FLYING:item->behavior=a.action?"跃出水面":"近表层疾游";break;
        }
    }
    int n=0;
    for(int k=0;k<COUNT(list);k++)if(list[k].count)out[n++]=list[k];
    if(horseVisible())out[n++]=(Sighting){"库达海马",pony.sip?"吸食浮游生物":pony.anchor?"卷尾攀附":"缓游",1};
    assert(n<=MAX_SIGHTINGS);
    return n;
}
