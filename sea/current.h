// Q8 coordinates in the prism. Fish swim through an open window.
// Slots are reused only after a fish exits or has been eaten. pass is its identity.
typedef struct { int x,y,dir,tilt,beat,kind,palette,pass; } Fish;
// Distances use Q8 pixels. Kicks ease into a longer coast at 25 ticks/s.
typedef struct { int start,hold,power; } Kick;
typedef struct {
 Kick kick;
 int live,wait,home,speed,dx,dy,phase,amp,panic,side,caution,age,alert;
} Swim;
enum { BIG=0, CALF=1, UPPER=2, LOW=4, SCHOOL=7, MEMBERS=10, GROUPS=14, EXTRA=SCHOOL+GROUPS*MEMBERS, N=175, SWIFT=N-1 };
static Fish fish[N];
static Swim swim[N];
static const int halfw[]={75,62,37,22,25,46,100};
static const int halfh[]={29,22,10,7,8,18,39};
static const int nose[]={59,51,28,15,18,38,83};
static Pt lip(Fish f){int n=nose[f.kind];return (Pt){f.x+Q(n)*f.dir,f.y+n*f.tilt};}
static U scramble(U n){
 n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);
}
static U stream,oceanSeed;
static int pick(int n){stream+=0x9e3779b9u;return (int)(scramble(stream)%(U)n);}
static int signPick(void){return pick(2)?1:-1;}
static int impulse(int u,int a,int b){return smooth((u-a)*256/(b-a));}
static int pulse(int u,int a,int b,int c,int d){return impulse(u,a,b)-impulse(u,c,d);}
static int thrust(Kick k,int age){
 int u=age-k.start;
 if(u<=0 || u>=k.hold+16)return 0;
 return mul(k.power,pulse(u,0,6,k.hold,k.hold+16));
}
static int follow(int at,int goal,int step){return at+cap(goal-at,-step,step);}
static int active(int i){return i>=0 && i<N && swim[i].live;}
static int sameFish(int i,int id){return active(i) && fish[i].pass==id;}
static int fry(int i){return active(i) && (fish[i].kind==3 || fish[i].kind==4);}
static int visible(int i){return active(i) && fish[i].x>Q(8) && fish[i].x<Q(span-9);}
static int distanceX(const Fish *f,int x,int y){
 int dx=(x-f->x)>>8,dy=(y-f->y-f->dir*dx*f->tilt)>>8;
 int w=halfw[f->kind],h=halfh[f->kind];
 return max(ab(dx)-w,ab(dy)-(ab(dx)>w*2/3?h*2/3:h));
}
static int visibility(int depth,int x,int y,int radius){
 int l=256;
 for(int i=0;i<depth;i++)if(active(i)){
   int d=distanceX(fish+i,x,y)-radius;
   if(d<6)l=min(l,smooth((d+3)*28));
 }
 return l;
}
static int eating,foodLeft;
static Pt goal;
typedef struct {int target,id,age,delay,locked,rest,hit,miss,spout,dives;} Hunter;
static Hunter hunter;
enum { ROAM, AIM, SNAP, CARRY, MISSED, HIDE, PLAY, NAP, WAVE };
typedef struct {
 int x,y,dx,home,eyes,rest,think,scared,refuge,look;
 int mode,age,arm,reach,target,id,held,mealAge,meals,skill,joy,blink;
 int napWait,patience,peek,surprise,waveWait;
 Pt tip,origin;
 Fish prize;
} Resident;
static Resident crab;
static int serialID,whalesAgo;
static void arrive(int i,int dir,int offset,int y,int kind,int color,int speed,int amp){
 int phase=pick(1024);
 swim[i]=(Swim){.live=1,.home=Q(y),.speed=speed,.phase=phase,.amp=amp,.caution=pick(100)};
 swim[i].kick.start=30+(phase%109);
 int startY=cap(Q(y)+sn(phase)*amp,Q(13),Q(166));
 fish[i]=(Fish){dir>0?Q(offset):Q(span-1-offset),startY,dir,0,phase,kind,color,++serialID};
}
static void retire(int i){
#ifdef HOST
 assert(active(i));
#endif
 swim[i].live=0;
 if(i==SWIFT){swim[i].wait=105+pick(235);return;}
 swim[i].wait=i==BIG?21+pick(124):i>=LOW?40+pick(146):20+pick(134);
}
#include "shoals.h"
// One passing sprinter. Prefer a clear corridor near the incoming edge.
static void swiftVisitor(void){
 if(active(SWIFT) || (crab.mode==CARRY && crab.held==SWIFT))return;
 if(swim[SWIFT].wait>0){swim[SWIFT].wait--;return;}
 int dir=signPick(),entry=dir>0?0:span-1,best=-1,depth=44;
 for(int k=0;k<6;k++){
    int y=26+k*18+pick(10),room=96;
    for(int j=0;j<SWIFT;j++)if(active(j)){
       int ahead=dir*(fish[j].x/256-entry);
       if(ahead < -70 || ahead>275)continue;
       int gap=ab(y-fish[j].y/256)-halfh[fish[j].kind];
       room=min(room,max(0,gap)+max(0,ahead)/11);
    }
    int score=room+pick(11);
    if(score>best){best=score;depth=y;}
 }
 arrive(SWIFT,dir,-35,depth,4,(int[]){1,3,5}[pick(3)],640+pick(191),7+pick(7));
 swim[SWIFT].kick=(Kick){0,18+pick(18),1020+pick(390)};
}
static void visitors(void){
 swiftVisitor();
 for(int i=EXTRA;i<population();i++){
    if(active(i) || (crab.mode==CARRY && crab.held==i))continue;
    if(swim[i].wait>0)swim[i].wait--;
    else visitor(i,0);
 }
 schoolTick();
 for(int i=0;i<SCHOOL;i++){
   if(active(i) || i==CALF || (crab.mode==CARRY && crab.held==i))continue;
   if(swim[i].wait>0){swim[i].wait--;continue;}
   int dir=signPick();
   if(i==BIG){
     int whale=whalesAgo>=1 && pick(100)<min(60,12+whalesAgo*6);
     int kind=whale?6:pick(2),speed=whale?257+pick(105):246+pick(135);
     int y=whale?73+pick(34):47+pick(82);
     arrive(i,dir,-112,y,kind,(int[]){0,1,4,6}[pick(4)],speed,7+pick(9));
     hunter=(Hunter){.target=-1,.spout=-1};
     if(whale && !active(CALF) && pick(4))arrive(CALF,dir,-213,143,5,2,speed,7);
     whalesAgo=whale?0:whalesAgo+1;
   }else if(i<LOW){
     arrive(i,dir,-64,24+pick(72),pick(2)?2:5,pick(7),227+pick(175),9+pick(14));
   }else{
     arrive(i,dir,-37,133+pick(33),3+pick(2),pick(7),201+pick(177),6+pick(13));
   }
 }
}
static void openWater(U seed){
 stream=oceanSeed=seed;serialID=0;whalesAgo=1;
 for(int i=0;i<N;i++){swim[i]=(Swim){0};fish[i]=(Fish){0};}
 hunter=(Hunter){.target=-1,.spout=-1};
 crab=(Resident){.x=Q(92+pick(35)),.y=Q(193),.home=Q(108),.target=-1,.arm=1,.blink=56+pick(140),.mealAge=160};
 swim[SWIFT].wait=34+(seed%49);
 swim[BIG].wait=50+pick(146);
 arrive(2,signPick(),55+pick(95),27+pick(20),2,pick(7),300,9);
 swim[3].wait=28+pick(109);
 arrive(LOW,signPick(),17+pick(39),146+pick(18),3,pick(7),200+pick(106),7);
 swim[LOW+1].wait=33+pick(95);swim[LOW+2].wait=138+pick(119);
 openShoals();
}
