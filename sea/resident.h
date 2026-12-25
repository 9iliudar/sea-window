// The same crab lives here for the whole session. No spawning logic can
// reset it. Springing a claw costs time even if the target slips away.
static void state(int mode){
 if(mode!=DIG)life.scrap=0;
 if(life.routine){life.routine=FREE;life.wait=36+life.age%42;}
 crab.mode=mode;crab.age=0;
 if(mode!=AIM && mode!=SNAP)crab.target=-1;
}
static int sizeBonus(void){return min(3,crab.meals/3);}
static Pt shoulder(int side){return (Pt){crab.x+side*Q(19),crab.y+Q(1)};}
// Body motion and the end of each claw share these phases. Each scoop
// alternates sides, going down slowly and flicking sediment out quickly.
static int diggingSide(int scoop){return (scoop&1)?-crab.arm:crab.arm;}
static int scoopTime(int side){
 int n=crab.age/21;
 return n<crab.scoops && side==diggingSide(n)?crab.age%21:-1;
}
static int washTime(int side){
 int u=crab.age-(side==crab.arm?0:26);
 return u>=0 && u<=30?u:-1;
}
static int recoil(void){return pulse(crab.age,TAP+1,TAP+7,TAP+10,TAP+19);}
static Pt fieldGesture(int side,Pt p);
static Pt gesture(int side,Pt p){
 int a=crab.age,k=0,x=p.x,y=p.y;
 if(crab.mode==DIG){
    if(lookID==GHOST && life.scrap==2 && a<21 && side==crab.arm){
       int bite=impulse(a,10,20);
       return (Pt){lerp(life.morsel.x,crab.x+side*Q(8),bite),lerp(life.morsel.y,crab.y,bite)};
    }
    int u=scoopTime(side);
    if(u<0)return p;
    k=pulse(u,0,8,13,21);
    x=crab.x+side*(Q(33)+impulse(u,8,15)*12);
    y=Q(204)-impulse(u,9,15)*24;
 }else if(crab.mode==GROOM){
    int u=washTime(side);
    if(u<0)return p;
    k=pulse(u,0,9,21,30);
    x=crab.x+side*(Q(14)+sn(u*99)*2);
    y=crab.y-Q(15)+sn(u*117)*3;
 }else if(crab.mode==PROBE){
    if(side==crab.arm){
       k=pulse(a,0,TAP-2,TAP,TAP+6);
       x=Q(crab.shell-17*side);y=Q(188);
    }
    p.y-=recoil()*15;
 }else if(crab.mode==BECKON){
    int lift=impulse(goal.y/256,68,147);
    if(side==crab.arm){
       k=lift;
       int tuck=impulse(-foodLeft,0,12);
       int reach=cap((goal.x-crab.x)*side,Q(23),Q(47));
       x=crab.x+side*lerp(reach,Q(19),tuck);
       y=lerp(Q(161),crab.y-Q(6),tuck);
    }else p.y-=lift*6;
 }else if(crab.mode==ROBBED && side==crab.arm){
    k=pulse(a,0,6,21,33);
    x=crab.x+side*(Q(40)+sn(a*96)*4);
    y=crab.y-Q(31)+sn(a*121)*4;
 }else if(crab.mode==HIDE){
    k=crab.duck;x=crab.x+side*Q(24);y=crab.y-Q(6);
 }
 return (Pt){lerp(p.x,x,k),lerp(p.y,y,k)};
}
static Pt idleClaw(int side){
 int glow=crab.joy>0?pulse(crab.joy,0,7,17,24):0;
 int x=Q(36+sizeBonus())-crab.scared*17;
 int y=Q(11)+crab.scared*7+glow*8+sn((t&1023)*15+side*111)*2;
 if(crab.mode==NAP){
    int sink=impulse(crab.age,0,9);
    x-=sink*6;y-=sink*12;
 }else if(crab.mode==WAVE && side==crab.arm){
    int k=pulse(crab.age,0,8,26,35);
    x+=mul(k,sn(crab.age*89)*7);y+=k*18;
 }
 if(crab.mode==PLAY)y+=side>0?pulse(crab.age,18,29,33,44)*8:pulse(crab.age,54,65,69,80)*8;
 return fieldGesture(side,gesture(side,(Pt){crab.x+x*side,crab.y-y}));
}
static Pt clawAt(int side){
 if(side==crab.arm && (crab.mode==SNAP||crab.mode==CARRY||crab.mode==MISSED))return crab.tip;
 Pt p=idleClaw(side);
 if(side==crab.arm && crab.mode==AIM)p.y-=impulse(crab.age,0,8)*6;
 return p;
}
static int canReach(int side,int x,int y,int pad){
 Pt q=shoulder(side);
 int dx=(x-q.x)/256,dy=(q.y-y)/256;
 int r=47+sizeBonus()+pad;
 return dy>=17 && dy<=r && dx*side>=-4 && dx*side<=36+pad && dx*dx+dy*dy<=r*r;
}
static int threatAt(int x){
 if(!active(BIG) || hunter.cleaning)return 0;
 Fish b=fish[BIG];
 int belly=b.y/256+halfh[b.kind];
 int dx=ab(b.x-x)/256-halfw[b.kind];
 if(hunter.cover && !swim[BIG].dx && dx>0)return 0;
 int look=(x-b.x)*b.dir>0?14:0;
 return belly>92 && dx<36+look && dx+(135-belly)<75+look;
}
static void supper(void){
 crab.meals++;crab.mealAge=0;crab.joy=26;
 crab.rest=62+pick(65);crab.clean=pick(100)<63;
}
static int prey(int i){
 return fry(i) && visible(i) && hunter.target!=i && !swim[i].panic &&
        fish[i].y>Q(133) && fish[i].y<Q(172) &&
        visibility(i,fish[i].x,fish[i].y,5)>110;
}
static int getTarget(void){
 if(!huntsFish())return -1;
 int best=148,who=-1;
 for(int i=LOW;i<N;i++)if(prey(i)){
   Fish p=fish[i];
   int d=ab(p.x-crab.x)/256;
   if(d>107)continue;
   int cost=ab(d-37)+max(0,156-p.y/256)*2+swim[i].dx/27;
   if(canReach(p.x<crab.x?-1:1,p.x,p.y,0))cost-=58;
   if(cost<best){best=cost;who=i;}
 }
 return who;
}
static void walk(int goalX,int speed){
 int wanted=cap((goalX-crab.x)/5,-speed,speed);
 crab.dx=follow(crab.dx,wanted,lookID==GHOST?166:73);
 crab.stride=(crab.stride+min(125,ab(crab.dx)/3))&1023;
 crab.x=cap(crab.x+crab.dx,Q(47),Q(span-48));
 crab.y=Q(193)+crab.scared*6+(ab(crab.dx)>44?sn(crab.stride*2):sn((t&1023)*10)/2);
}
static void scare(void){
 // A held fish is alive until the meal reaches the mouth. If startled
 // early the crab drops that same fish, which can scatter its neighbours.
 if(crab.mode==CARRY && crab.age<24){
    int i=crab.held;
#ifdef HOST
    assert(!active(i) && fish[i].pass==crab.prize.pass);
#endif
    fish[i].x=crab.tip.x;fish[i].y=crab.tip.y-Q(8);
    swim[i].live=1;swim[i].dy=-Q(2);
    startle(i,-1,29+pick(16));scatter(fish[i].x,fish[i].y,i);
 }else if(crab.mode==CARRY)supper();
 if(crab.mode==SNAP && sameFish(crab.target,crab.id))startle(crab.target,-1,24);
 int side=fish[BIG].x>crab.x?-1:1;
 if(ab(fish[BIG].x-crab.x)<Q(30))side=-fish[BIG].dir;
 if((side<0 && crab.x<Q(65)) || (side>0 && crab.x>Q(span-66)))side=-fish[BIG].dir;
 crab.refuge=burrower()?life.burrow:cap(crab.x+side*Q(lookID==BOXER?47:120),Q(48),Q(span-49));
 crab.rest=16+pick(24);
 crab.watch=side;
 state(HIDE);
}
static void miss(void){
 if(sameFish(crab.target,crab.id)){
   Fish f=fish[crab.target];
   startle(crab.target,-1,24+pick(14));scatter(f.x,f.y,crab.target);
 }
 crab.rest=29+pick(35);crab.origin=crab.tip;
 state(MISSED);
}
static void snap(void){
 int i=crab.target;
 if(!sameFish(i,crab.id) || !fry(i) || i==hunter.target){miss();return;}
 Fish f=fish[i];
 // The endpoint follows the actual fish within the arm's reach, then
 // commits. A sudden swerve can defeat even an experienced crab.
 Pt q=shoulder(crab.arm);
 int k=impulse(crab.age,0,crab.reach);
 int dx=cap(crab.arm*(f.x-q.x),-Q(3),Q(36));
 int dy=cap(q.y-f.y-Q(4),Q(14),Q(46+sizeBonus()));
 int r=Q(47+sizeBonus());
 while((dx/64)*(dx/64)+(dy/64)*(dy/64)>(r/64)*(r/64))dy-=256;
 Pt aim={q.x+crab.arm*dx,q.y-dy};
 crab.tip.x=lerp(crab.origin.x,aim.x,k);
 crab.tip.y=lerp(crab.origin.y,aim.y,k);
 if(crab.age==crab.reach/2 && pick(100)<swim[i].caution/(crab.surprise?15:8))startle(i,-1,23+pick(11));
 if(crab.age<crab.reach)return;
 int ex=ab(f.x-crab.tip.x)/256,ey=ab(f.y-crab.tip.y)/256;
 int odds=cap(79+crab.skill+(crab.surprise?13:0)+min(9,crab.mealAge/120)-swim[i].dx/21-ab(swim[i].dy)/18-ex*4-max(0,ey-5)*6,22,88);
 if(!prey(i)||ex>9||ey>9||!canReach(crab.arm,f.x,f.y,1)||pick(100)>=odds){miss();return;}
#ifdef HOST
 assert(active(i) && i!=hunter.target && fish[i].pass==crab.id);
 assert(ab(f.x-crab.tip.x)<Q(10) && ab(f.y-crab.tip.y)<Q(10));
#endif
 crab.held=i;crab.prize=f;crab.origin=crab.tip;
 retire(i);scatter(f.x,f.y,i);
 crab.skill=min(10,crab.skill+1);state(CARRY);
}
// A quiet moment is a chance to investigate the ground. Keep decisions
// separate from drawing, and give real prey, danger and feeding priority.
static int busyAtHome(void){
 return crab.mode==DIG || crab.mode==GROOM || crab.mode==PROBE || crab.mode==ROBBED;
}
static void explore(int mode,int side){
 state(mode);crab.arm=side;crab.lastIdle=mode;
 crab.idleWait=105+pick(127);crab.think=12;
}
static void idleActivity(void){
 if(crab.mode!=ROAM || crab.joy)return;
 if(crab.clean && crab.mealAge>31 && crab.mealAge<126){
    crab.clean=0;
    explore(GROOM,crab.arm);
    return;
 }
 if(huntsFish() && !crab.shellWait){
    U seed=0;
    int x=nearestShell(&seed),delta=x-crab.x/256;
    if(x && ab(delta)>=69 && ab(delta)<=76 && shellOpen(x,seed)>200){
       crab.shell=x;crab.shellWait=425+pick(450);
       explore(PROBE,delta>0?1:-1);return;
    }
 }
 if(crab.idleWait || !huntsFish())return;
 if(crab.think<=1 || ab(crab.home-crab.x)<Q(4) || !pick(91)){
    if(crab.lastIdle!=DIG && crab.mealAge>59 && pick(100)<68){
       crab.scoops=2+pick(3);explore(DIG,signPick());
    }else if(crab.lastIdle!=PLAY && pick(100)<46)explore(PLAY,signPick());
    else if(crab.lastIdle!=GROOM && pick(100)<45)explore(GROOM,signPick());
    else crab.idleWait=29+pick(42);
 }
}
static void atHome(void){
 int a=crab.age,side=crab.arm;
 int end=0,focus=side,goalX=crab.x,speed=0;
 if(crab.mode==DIG){
    end=crab.scoops*21+6;
    focus=diggingSide(a/21);
 }else if(crab.mode==GROOM){
    end=58;focus=a<26?side:-side;
 }else if(crab.mode==PROBE){
    end=61;
    if(a>TAP && a<TAP+13){goalX-=side*Q(24);speed=Q(2);}
 }else if(crab.mode==ROBBED){
    end=36;
    if(sameFish(crab.thief,crab.thiefID))focus=fish[crab.thief].x>crab.x?1:-1;
    if(a<16){goalX+=focus*Q(13);speed=345;}
 }
 walk(goalX,speed);
 crab.eyes=follow(crab.eyes,focus*Q(2),82);
 if(crab.mode==DIG)crab.y+=pulse(a%21,0,7,10,17)*3;
 if(crab.mode==GROOM)crab.y-=pulse(a,0,10,46,57)*2;
 if(crab.mode==PROBE)crab.y-=recoil()*6;
 if(lookID==GHOST && crab.mode==DIG && life.scrap){
    Pt at=clawAt(side);
    if(life.scrap==1 && ab(at.x-life.morsel.x)<Q(9) && ab(at.y-life.morsel.y)<Q(7))life.scrap=2;
    if(life.scrap==2 && a>=21){life.scrap=0;supper();}
 }
 if(a>=end)state(ROAM);
}
static void watchStar(void){
 if(crab.mode!=BECKON){
    state(BECKON);
    crab.arm=goal.x>=crab.x?1:-1;
 }
 // A predator may have forced the crab past the falling star.
 if((goal.x-crab.x)*crab.arm<0)crab.arm=-crab.arm;
 if(lookID==FIDDLER)crab.arm=-1;
 int target=goal.x-crab.arm*Q(33);
 walk(target,lookID==FIDDLER?622:399);
 crab.eyes=follow(crab.eyes,crab.arm*Q(2),71);
 crab.y-=impulse(goal.y/256,80,144)*4;
}
// The crab can wait motionless instead of giving chase. A passing fry
// decides whether to investigate. A catch still depends on tip contact.
int request_ambush(void){
 if(!huntsFish() || threatAt(crab.x) || foodLeft>0 || crab.joy ||
    (crab.mode!=ROAM && crab.mode!=AIM && crab.mode!=PLAY && !busyAtHome()))return 0;
 state(NAP);crab.eyes=0;crab.dx=0;crab.peek=0;
 crab.patience=77+pick(73);
 return 1;
}
static void spring(int i,int side,int surprise){
 crab.target=i;crab.id=fish[i].pass;crab.arm=side;
 crab.origin=crab.tip=clawAt(side);
 crab.reach=surprise?4+pick(3):8+pick(4)-crab.skill/5;
 crab.surprise=surprise?20:0;
 state(SNAP);swim[i].alert=crab.reach;
}
static void pretend(void){
 walk(crab.x,0);
 crab.y+=impulse(crab.age,0,8)*3+sn((t&1023)*18);
 if(crab.age>=crab.patience){
    state(ROAM);crab.think=0;crab.peek=0;
    crab.napWait=91+pick(106);
    return;
 }
 int who=-1,best=110;crab.peek=0;
 for(int i=LOW;i<N;i++)if(prey(i)){
    Fish f=fish[i];int side=f.x>crab.x?1:-1;
    int gap=ab(f.x-crab.x)/256;
    if(gap<80 && crab.age>=8 && side*f.dir<0)crab.peek=side;
    if(crab.age<16 || !canReach(side,f.x,f.y,0))continue;
    int projected=f.x+swim[i].dx*f.dir*5;
    if(!canReach(side,projected,f.y+swim[i].dy*3,1))continue;
    int value=ab(32-gap)+ab(157-f.y/256);
    if(value<best){best=value;who=i;}
 }
 if(who>=0){
    crab.napWait=173+pick(195);
    spring(who,fish[who].x>crab.x?1:-1,1);
 }
}
static int canWave(void){
 int gap=ab(pony.x-crab.x)/256;
 return horseVisible() && !pony.retreat && pony.y>Q(75) && gap>30 && gap<98;
}
#include "crab_habits.h"
int display_mood(void){
 if(life.routine)return 17+life.routine;
 if(crab.mode==HIDE && lookID==BOXER)return 25;
 if(crab.mode==HIDE && burrower() && !crab.peek)return 26;
 if(crab.mode==HIDE)return crab.peek?17:6;
 if(crab.mode==NAP)return crab.peek?2:1;
 if(crab.mode==CARRY)return 4;
 if(crab.mode==MISSED)return 5;
 if(crab.mode==SNAP)return 3;
 if(crab.mode==DIG)return 9;
 if(crab.mode==GROOM)return 10;
 if(crab.mode==PROBE)return crab.age<=TAP?11:12;
 if(crab.mode==BECKON)return 13;
 if(crab.mode==ROBBED)return 14;
 if(crab.mode==AIM)return 15;
 if(crab.mode==PLAY)return 16;
 if(pony.nod>0)return 8;
 if(crab.mode==WAVE)return 7;
 return 0;
}
static void inhabit(void){
 crab.age++;crab.mealAge=min(2000,crab.mealAge+1);
 if(crab.rest)crab.rest--;
 if(crab.surprise)crab.surprise--;
 if(crab.napWait)crab.napWait--;
 if(crab.waveWait)crab.waveWait--;
 if(crab.idleWait)crab.idleWait--;
 if(crab.shellWait)crab.shellWait--;
 if(crab.joy)crab.joy--;
 if(--crab.blink<0)crab.blink=85+pick(142);
 int warn=threatAt(crab.x);
 if(warn && crab.mode!=HIDE)scare();
 if(crab.mode==HIDE){
   if(warn)crab.rest=10+pick(12);
   int look=active(BIG)?fish[BIG].x-crab.x:0;
   crab.eyes=cap(look/36,-384,384);
   // Freeze low once clear of the rush. Peek towards the predator,
   // then emerge only when its tail has passed.
   int shelter=crab.age>12 && (ab(crab.refuge-crab.x)<Q(14) ||
       crab.x<=Q(48) || crab.x>=Q(span-49) || crab.age>34);
   if(burrower())shelter=ab(crab.refuge-crab.x)<Q(6);
   int escape=lookID==GHOST?1480:lookID==BOXER?225:lookID==FIDDLER?890:619;
   walk(crab.refuge,shelter?0:escape);
   if(burrower() && !shelter)crab.rest=max(crab.rest,8);
   crab.scared=follow(crab.scared,warn?256:0,23);
   crab.duck=follow(crab.duck,shelter && (warn || crab.rest>7)?256:0,31);
   crab.y+=crab.duck*5;
   int peek=!warn || (crab.age>30 && (crab.age+crab.watch*9)%57<20);
   crab.peek=shelter && peek?(look>0?1:-1):0;
   if(!crab.rest && !crab.scared && !crab.duck){state(ROAM);crab.think=0;crab.peek=0;}
   return;
 }
 if(foodLeft>0 && crab.mode!=SNAP && crab.mode!=CARRY && crab.mode!=MISSED){
    watchStar();return;
 }
 if(crab.mode==BECKON){
    walk(crab.x,0);
    if(foodLeft<=-12)state(ROAM);
    return;
 }
 if(crab.mode==ROAM && speciesTick())return;
 if(huntsFish() && crab.mode==DIG && crab.age>20 && !crab.rest && crab.age%21==0){
    // A curious fry can turn a foraging pause into an ambush.
    int i=getTarget();
    if(i>=0 && ab(fish[i].x-crab.x)<Q(67)){
       int side=fish[i].x>crab.x?1:-1;
       if(canReach(side,fish[i].x,fish[i].y,0)){spring(i,side,0);return;}
       if(!crab.napWait && fish[i].dir*side<0 && request_ambush())return;
    }
 }
 if(busyAtHome()){atHome();return;}
 if(crab.mode==NAP){pretend();return;}
 if(crab.mode==WAVE){
    walk(crab.x,0);
    if(crab.age==14 && canWave()){pony.nod=31;pony.puff=12;}
    if(crab.age>35 || !canWave())state(ROAM);
    else return;
 }
 if(crab.mode==SNAP || crab.mode==CARRY || crab.mode==MISSED){
    walk(crab.x,0);
    if(crab.mode==SNAP){snap();return;}
    if(crab.mode==CARRY){
       int slide=impulse(crab.age,9,30);
       crab.tip.x=lerp(crab.origin.x,crab.x+crab.arm*Q(16),slide);
       crab.tip.y=lerp(crab.origin.y,crab.y-Q(13),slide)-sn(min(30,crab.age)*17)*7;
       if(crab.age>=33){supper();state(ROAM);crab.think=32;}
    }else{
       Pt dst=idleClaw(crab.arm);
       int k=impulse(crab.age,2,15);
       crab.tip.x=lerp(crab.origin.x,dst.x,k)-crab.arm*pulse(crab.age,4,12,17,22)*13;
       if(crab.age>5)dst.y-=pulse(crab.age,6,13,18,22)*11;crab.tip.y=lerp(crab.origin.y,dst.y,k);
       if(crab.age>22)state(ROAM);
    }
    return;
 }
 if(crab.mode==AIM){
    int i=crab.target;
    if(!sameFish(i,crab.id) || !prey(i))state(ROAM);
    else if(crab.age>75 || ((fish[i].x-crab.x)*fish[i].dir>Q(62) && swim[i].dx>395)){
       crab.rest=15+pick(19);state(ROAM);
    }
 }
 if(crab.mode==AIM && !canReach(crab.arm,fish[crab.target].x,fish[crab.target].y,0)){
    int fresh=getTarget();
    if(fresh>=0 && fresh!=crab.target && canReach(fish[fresh].x<crab.x?-1:1,fish[fresh].x,fish[fresh].y,0))
       state(ROAM);
 }
 if(crab.mode!=AIM && crab.rest==0){
    int i=getTarget();
    if(i>=0){
       int approach=(crab.x-fish[i].x)*fish[i].dir;
       if(!crab.napWait && approach>Q(60) && approach<Q(107) &&
          !crab.joy && pick(100)<76 && request_ambush())return;
       state(AIM);crab.target=i;crab.id=fish[i].pass;
       crab.arm=fish[i].x<crab.x?-1:1;
    }
 }
 if(crab.mode==AIM){
    int i=crab.target;Fish f=fish[i];
    int vx=f.dir*swim[i].dx;
    int predicted=f.x+vx*7;
    if((predicted-crab.x)*crab.arm<-Q(7))crab.arm=-crab.arm;
    crab.eyes=crab.arm*Q(2);
    walk(predicted-crab.arm*Q(35),(lookID==SWIMMER?530:345)+crab.skill*5);
    if(crab.age>=3 && canReach(crab.arm,f.x,f.y,0) &&
       canReach(crab.arm,predicted,f.y+swim[i].dy*5,1)){
       spring(i,crab.arm,0);
    }
    return;
 }
 if(crab.mode==PLAY && crab.age>=84)state(ROAM);
 if(crab.mode==ROAM && lookID!=FIDDLER && !crab.joy && !crab.waveWait && canWave()){
    crab.arm=pony.x>crab.x?1:-1;crab.eyes=crab.arm*Q(2);
    crab.waveWait=200+pick(220);state(WAVE);return;
 }
 idleActivity();
 if(busyAtHome())return;
 if(crab.mode==ROAM && --crab.think<=0){
    crab.think=52+pick(127);crab.home=Q(72+pick(span-142));
    if(huntsFish() && !crab.napWait && !crab.rest && crab.mealAge>55 && pick(4)==0 && request_ambush())return;
    if(burrower()){
       int range=lookID==GHOST?115:69;
       crab.home=cap(life.burrow+Q(pick(range*2+1)-range),Q(47),Q(span-48));
    }
    if(huntsFish() && !crab.shellWait){
       U seed;int shell=nearestShell(&seed);
       if(shell && ab(crab.x-Q(shell))<Q(280) && pick(3)){
          int side=crab.x<Q(shell)?1:-1;
          if(shell-side*70<47 || shell-side*70>span-48)side=-side;
          crab.home=cap(Q(shell-side*70),Q(47),Q(span-48));
       }
    }
 }
 crab.eyes=follow(crab.eyes,cap(crab.dx,-256,256),45);
 walk(crab.mode==PLAY?crab.x:crab.home,lookID==BOXER?113:lookID==GHOST?320:187);
}
