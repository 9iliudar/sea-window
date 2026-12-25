// Each specialist looks for a different opportunity. Only the two swimming
// and shore predators enter the live-fish hunt. A meal requires contact.
static void takeBreak(void){
 life.routine=FREE;life.wait=58+pick(139);
 crab.think=0;
}
static int opportunity(int manual){
 int side=signPick();
 if(crab.x<Q(139))side=1;
 if(crab.x>Q(span-140))side=-1;
 if(span<280)side=crab.x<Q(span/2)?1:-1;
 int offset=54+pick(62);
 int mode=FREE,length=0;
 life.period=17+pick(10);life.handled=life.scrap=0;
 switch(lookID){
 case RED_CLAW:
    mode=LEAF;
    life.morsel=(Pt){cap(crab.x+side*Q(offset),Q(20),Q(span-21)),Q(86+pick(51))};
    length=198;break;
 case FIDDLER:
    if(manual || (ab(crab.x-life.burrow)<Q(43) && pick(100)<42)){
       mode=SIGNAL;side=1;length=life.period*(2+pick(3));
    }else{mode=SIFT;side=-1;length=life.period*(2+pick(3));}
    break;
 case SWIMMER:
    if(!manual && getTarget()>=0)return 0;
    mode=PADDLE;length=53+pick(72);
    life.destination=cap(crab.x+side*Q(offset*2),Q(47),Q(span-48));
    break;
 case GHOST:
    mode=DASH;length=72+pick(34);
    life.destination=cap(life.burrow+side*Q(67+pick(86)),Q(47),Q(span-48));
    if(ab(life.destination-crab.x)<Q(43))life.destination=life.burrow;
    // Washed-up scraps sometimes draw the crab away from its burrow.
    if(!crab.rest && pick(100)<67){
       life.scrap=1;
       side=life.destination<Q(span/2)?1:-1;
       life.morsel=(Pt){life.destination+side*Q(33),Q(204)};
    }
    break;
 case BOXER:
    mode=SWEEP;length=56+pick(39);
    life.morsel=(Pt){cap(crab.x+side*Q(45+pick(28)),Q(12),Q(span-13)),Q(154+pick(27))};
    break;
 case CLASSIC:{
    U seed;int shell=nearestShell(&seed),dx=shell-crab.x/256;
    if(crab.shellWait || !shell || ab(dx)>215 || ab(dx)<53 || shellOpen(shell,seed)<205)return 0;
    side=dx>0?1:-1;
    int aim=Q(shell-side*71);
    if(aim<Q(47) || aim>Q(span-48))return 0;
    life.destination=aim;crab.shell=shell;
    mode=CRUSH;length=192;break;
 }
 }
 life.routine=mode;life.side=side;life.age=0;life.duration=length;
 return mode!=FREE;
}
int promptHabit(void){
 if(huntsFish())return request_ambush();
 if(threatAt(crab.x) || foodLeft>0 || crab.joy || crab.mode!=ROAM)return 0;
 if(life.routine && !(lookID==FIDDLER && life.routine==SIFT))return 0;
 return opportunity(1);
}
static Pt fieldGesture(int side,Pt p){
 if(lookID==BOXER && crab.mode==HIDE){
    int tilt=sn((crab.age&1023)*55+side*237);
    int toward=crab.watch==-side;
    return (Pt){crab.x+side*(Q(toward?36:29)+tilt*6),crab.y-Q(toward?26:19)-tilt*7};
 }
 if(crab.mode!=ROAM || !life.routine)return p;
 int a=life.age,k=0,x=p.x,y=p.y;
 int period=max(1,life.period),beat=(a%period)*256/period;
 if(life.routine==SIFT && side<0){
    int scoop=pulse(beat,0,45,75,150),tuck=pulse(beat,84,155,181,250);
    x=crab.x-Q(34)+tuck*25;y=crab.y-Q(7)+scoop*19+tuck*7;k=256;
 }else if(life.routine==SIGNAL && side>0){
    k=pulse(beat,0,88,125,242);
    x=crab.x+Q(26)+sn(beat*4)*7;y=crab.y-Q(37);
 }else if(life.routine==LEAF && life.side==side){
    if(life.handled){
       int tuck=impulse(a-life.handled,0,21);
       return (Pt){lerp(life.morsel.x,crab.x+side*Q(8),tuck),lerp(life.morsel.y,crab.y,tuck)};
    }
    k=impulse(life.morsel.y/256,157,194);
    x=crab.x+side*Q(32);y=Q(201);
 }else if(life.routine==SWEEP){
    int sway=sn((a*24)+side*121);
    k=256;x=crab.x+side*(Q(35)+sway*6);y=crab.y-Q(18)+sway*10;
    if(life.handled && side==life.side){
       int tuck=pulse(a-life.handled,0,14,19,31);
       x=lerp(x,crab.x+side*Q(11),tuck);y=lerp(y,crab.y+Q(5),tuck);
    }
 }else if(life.routine==PADDLE){
    k=pulse(a,0,10,life.duration-12,life.duration);x=crab.x+side*Q(32);y=crab.y-Q(3);
 }
 return (Pt){lerp(p.x,x,k),lerp(p.y,y,k)};
}
static int speciesTick(void){
 if(!life.routine){
    if(life.wait){life.wait--;return 0;}
    if(crab.joy || (crab.rest && lookID!=GHOST) || pick(9))return 0;
    if(!opportunity(0)){life.wait=25+pick(35);return 0;}
 }
 int a=++life.age,d=life.duration,s=life.side;
 if(a>=d){takeBreak();return 0;}
 crab.eyes=follow(crab.eyes,s*Q(2),76);
 switch(life.routine){
 case LEAF:case SWEEP:{
    int leaf=life.routine==LEAF;
    if(life.handled){
       walk(crab.x,0);
       if(a-life.handled>=(leaf?23:17)){supper();takeBreak();}
       break;
    }
    life.morsel.y=min(Q(202),life.morsel.y+(leaf?337:93));
    life.morsel.x+=leaf?sn(a*18)*2:s*-94;
    int target=cap(life.morsel.x-s*Q(leaf?32:39),Q(47),Q(span-48));
    walk(target,leaf?302:123);
    Pt tip=clawAt(s);
    if(ab(tip.x-life.morsel.x)<Q(9) && ab(tip.y-life.morsel.y)<Q(9)){
       life.handled=a;life.duration=a+33;
    }
    break;
 }
 case SIFT:case SIGNAL:
    walk(crab.x,0);
    if(life.routine==SIFT && a%life.period==life.period*2/3 && !life.handled && !crab.rest && pick(100)<52){
       supper();life.handled=a;
    }
    break;
 case PADDLE:{
    if(a>18 && getTarget()>=0)d=life.duration=min(d,a+13);
    int lift=pulse(a,0,13,d-16,d);
    walk(life.destination,173+mul(lift,625));
    crab.y-=lift*22+mul(lift,sn(a*33)*4);
    if(ab(life.destination-crab.x)<Q(12))life.duration=min(d,a+16);
    break;
 }
 case DASH:{
    int stop=ab(crab.x-life.destination)<Q(6) && ab(crab.dx)<270;
    if(stop && !life.handled){life.handled=a;life.duration=a+life.period+1;}
    int speed=min(1440,ab(life.destination-crab.x)/8);
    walk(life.destination,speed);
    if(life.handled && a-life.handled==10 && !crab.rest && (life.scrap || !pick(3))){
       takeBreak();crab.scoops=2+pick(3);explore(DIG,s);
    }
    break;
 }
 case CRUSH:
    if(getTarget()>=0){takeBreak();return 0;}
    walk(life.destination,294);
    if(ab(life.destination-crab.x)<Q(3)){
       U seed;int shell=nearestShell(&seed);
       if(shell==crab.shell && shellOpen(shell,seed)>191){
          crab.shellWait=290+pick(285);explore(PROBE,s);
       }else takeBreak();
    }
    break;
 }
 return 1;
}
