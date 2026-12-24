// Fish follow the current until something nearby changes their course.
// Neighbours detect a failed snatch or a sudden escape, even in another shoal.
static void startle(int i,int side,int duration){
 if(!fry(i))return;
 if(swim[i].panic<duration){swim[i].panic=duration;swim[i].side=side;}
}
static void scatter(int x,int y,int except){
 for(int i=LOW;i<N;i++)if(fry(i) && i!=except){
    int dx=ab(fish[i].x-x)>>8,dy=ab(fish[i].y-y)>>8;
    if(dx<69 && dy<42)startle(i,y>Q(120)||fish[i].y<y?-1:1,13+pick(15));
 }
}
// Each fish follows the local flow and matches the velocity of nearby
// schoolmates. A frightened fish can leave its station and catch up later.
static void schooling(int i,int *speed,int *y){
 Swim *a=swim+i;
 Fish *p=fish+i;
 int g=(i-SCHOOL)/MEMBERS;
 School *s=pods+g;
 Pt aim=station(s,i);
 int along=(aim.x-p->x)*p->dir;
 int vx=s->speed+cap(along/30,-146,162);
 int dy=0,dx=0,weight=0,space=0;
 for(int j=firstMember(g);j<firstMember(g)+MEMBERS;j++)if(i!=j && active(j) && !swim[j].panic){
    int x=ab(p->x-fish[j].x)/256,yGap=ab(p->y-fish[j].y)/256;
    if(x<94 && yGap<55){
       dx+=swim[j].dx-s->speed-s->boost[reaction(j)];dy+=swim[j].dy;weight++;
       // Let the tail fall back a little when a bend crowds the file.
       int sep=(p->x-fish[j].x)*p->dir;
       if(yGap<20 && x<55 && ab(places[i].behind-places[j].behind)>24){
          int push=mul((55-x)*6,smooth((20-yGap)*19));
          space+=sep>0?push:-push;
       }
    }
 }
 if(weight)vx+=dx/(5*weight);
 vx+=cap(space,-108,108);
 int target=aim.y;
 if(s->bank){
    int channel=Q(s->band?122:48)+Q(places[i].across)+(aim.y-s->depth-Q(places[i].across))/5;
    target=lerp(target,channel,s->bank);
 }
 if(weight)target+=dy*3/weight;
 // Split around the broad silhouette well before reaching its flanks.
 if(active(BIG) && i!=hunter.target){
    Fish b=fish[BIG];
    int d=ab(b.x-p->x)/256-halfw[b.kind];
    int gap=halfh[b.kind]+halfh[p->kind]+17;
    if(d<185 && ab(target-b.y)<Q(gap+44)){
       int side=b.y<Q(52)?1:b.y>Q(125)?-1:(target<b.y?-1:1);
       if(!a->side)a->side=side;
       if(!a->panic)side=a->side;
       // Fan along each flank instead of queuing on the same tangent.
       int arc=gap+cap(6+side*places[i].across/2,0,18);
       int edge=side>0?max(target,b.y+Q(arc)):min(target,b.y-Q(arc));
       target=lerp(target,edge,256-impulse(d,23,183));
       vx+=cap(104-d,0,100);
    }else if(!a->panic)a->side=0;
 }else if(!a->panic)a->side=0;
 *speed=cap(vx,155,600);
 *y=target;
}
// A dab of speed, then a glide. A fast visitor can cover several body
// lengths on one kick. Bottom feeders pause between much shorter sprints.
static int soloKick(int i){
 Swim *a=swim+i;
 int fast=i==SWIFT;
 int elapsed=a->age-a->kick.start;
 if(elapsed>a->kick.hold+16 && a->kick.power){
    a->kick=(Kick){.start=a->age+(fast?8+pick(18):92+pick(178))};
 }
 if(!fast && !a->kick.power && foodLeft>0 && !a->panic){
    int ahead=(goal.x-fish[i].x)*fish[i].dir;
    if(ahead>Q(30) && ahead<Q(104) && ab(goal.y-fish[i].y)<Q(41)
       && crab.target!=i && a->caution<62)
       a->kick=(Kick){a->age,8,515};
 }
 if(!a->kick.power && a->age>=a->kick.start){
    if(fast)a->kick=(Kick){a->age,14+pick(21),800+pick(605)};
    else if(crab.target==i || a->panic || !visible(i))a->kick.start+=16;
    else a->kick=(Kick){a->age,7+pick(9),353+pick(570)};
 }
 return thrust(a->kick,a->age);
}
// Look ahead before overtaking. Ease off if the gap is too narrow.
static void passAhead(int i,int *speed,int *y){
 Fish f=fish[i];
 int best=160,side=0,edge=0;
 for(int j=0;j<i;j++)if(active(j)){
    Fish b=fish[j];
    int distance=(b.x-f.x)*f.dir/256-halfw[b.kind]-halfw[f.kind];
    if(distance<0 || distance>=best)continue;
    int gap=halfh[b.kind]+halfh[f.kind]+10;
    if(ab(b.y-f.y)>Q(gap+4))continue;
    best=distance;
    side=f.y<b.y?-1:1;
    if(b.y<Q(16+gap))side=1;
    if(b.y>Q(160-gap))side=-1;
    edge=b.y+Q(gap)*side;
 }
 if(!side)return;
 int aim=side<0?min(*y,edge):max(*y,edge);
 *y=lerp(*y,aim,256-impulse(best,35,160));
 if(best<67 && ab(f.y-edge)>Q(15))*speed=min(*speed,790+best*15);
}
static void moveSmall(int i){
 Swim *a=swim+i;Fish *p=fish+i;
 int phase=a->phase+a->age*(i>=SCHOOL?7:5);
 int y=a->home+sn(phase)*a->amp+sn(a->age*13+a->phase*2)*3;
 int speed=a->speed+sn(phase*2)/9;
 int selected=hunter.target==i || (crab.target==i && crab.mode==SNAP);
 int panic=a->panic;
 int grouped=inSchool(i);
 if(grouped)schooling(i,&speed,&y);
 if(!grouped && !selected && active(BIG)){
   Fish b=fish[BIG];
   int d=ab(b.x-p->x)/256-halfw[b.kind];
   int gap=halfh[b.kind]+halfh[p->kind]+14;
   if(d<72 && ab(y-b.y)<Q(gap)){
      int side=a->side;
      if(!side)side=a->side=(p->y<b.y?-1:1);
      y=lerp(y,b.y+side*Q(gap),256-impulse(d,0,72));
      if(b.dir==p->dir)speed+=70;
   }else if(d>=72 && !panic)a->side=0;
 }
 // Keep individual letters readable when paths cross.
 if(!selected)for(int j=1;j<i;j++)if(active(j)){
    Fish b=fish[j];int gap=halfh[p->kind]+halfh[b.kind]+6;
    int sep=ab(p->x-b.x)/256;
    int d=sep-halfw[p->kind]-halfw[b.kind];
    int mate=grouped && inSchool(j) && (i-SCHOOL)/MEMBERS==(j-SCHOOL)/MEMBERS;
    int buffer=mate?16:grouped?48:32;
    if(d>buffer || ab(y-b.y)>Q(gap))continue;
    int side=p->y<b.y?-1:1;
    if(mate && ab(places[i].behind-places[j].behind)<32)
       side=places[i].across<places[j].across?-1:1;
    if(grouped && active(BIG) && ab(p->x-fish[BIG].x)<Q(halfw[fish[BIG].kind]+60)){
       int edge=fish[BIG].y;
       if(ab(b.y-edge)<Q(halfh[fish[BIG].kind]+gap+11))side=b.y<edge?-1:1;
    }
    if(b.y>Q(166-gap))side=-1;
    if(b.y<Q(13+gap))side=1;
    int clearance=b.y+side*Q(gap);
    if(grouped && d<16 && b.dir==p->dir && sep>20 && ab(y-b.y)<Q(gap-3)){
       int urgency=cap((16-d)*5,0,110);
       speed=cap(speed+((p->x-b.x)*p->dir>0?urgency:-urgency),155,610);
    }
    y=lerp(y,clearance,256-impulse(d,mate?-4:10,buffer));
 }
 // A still crab is less alarming. Curious fry dip closer, while
 // timid ones and fleeing schoolmates stay on their existing course.
 if(crab.mode==NAP && !panic && !selected && fry(i) && a->caution<80 && p->y>Q(116)){
    int approach=(crab.x-p->x)*p->dir/256;
    if(approach>8 && approach<112){
       int curiosity=pulse(approach,8,27,68,112);
       y=lerp(y,Q(157)+sn(phase)*4,curiosity*7/8);
       speed-=curiosity/4;
    }
 }
 if(!panic && foodLeft>0 && !selected && fry(i)){
    int d=(goal.x-p->x)*p->dir;
    if(d>0 && d<Q(68) && ab(goal.y-p->y)<Q(45))y=lerp(y,goal.y,135);
 }
 int burst=grouped?pods[(i-SCHOOL)/MEMBERS].boost[reaction(i)]:fry(i)?soloKick(i):0;
 if(!panic)speed+=burst;
 if(i==SWIFT && !selected)passAhead(i,&speed,&y);
 if(panic){
    speed+=max(burst,min(panic,17)*39);
    y+=a->side*min(panic,16)*Q(3);
    a->panic--;
 }
 if(a->alert)a->alert--;
 int want=cap(y,Q(13),Q(166))-p->y;
 int limit=panic?668:i==SWIFT?585:grouped && burst?405:320;
 int vy=cap(want/(panic?4:i==SWIFT?6:8),-limit,limit);
 a->dy=follow(a->dy,vy,panic?123:i==SWIFT?75:39);
 // A startled fish can still have escape velocity after panic ends.
 // Brake near the upper and lower limits rather than overshooting them.
 a->dy=cap(a->dy,-max(0,(p->y-Q(10))/3),max(0,(Q(173)-p->y)/3));
 int accel=i==SWIFT?257:panic?161:burst?129:49;
 a->dx=follow(a->dx,speed,speed>a->dx?accel:max(65,accel*2/3));
 p->x+=a->dx*p->dir;p->y+=a->dy;
 int pitch=cap(fry(i)?(a->dy*206/max(a->dx,264)):a->dy/4,-105,105);
 p->tilt=follow(p->tilt,pitch,panic?24:8);
 p->beat=(p->beat+19+min(75,a->dx/21)+(panic?22:0))&1023;
 a->age++;
}
static void moveBig(void){
 Fish *p=fish;Swim *a=swim;
 Pt mouth=lip(*p);
 if(hunter.hit)hunter.hit--;
 if(hunter.miss)hunter.miss--;
 if(hunter.rest)hunter.rest--;
 if(hunter.spout>=0)hunter.spout++;
 if(p->kind==6 && hunter.spout<0 && ab(p->x-Q(span/2))<Q(41) && pick(15)==0)hunter.spout=0;
 if(!sameFish(hunter.target,hunter.id))hunter.target=-1;
 if(p->kind!=6 && !hunter.rest && hunter.target<0 && mouth.x>0 && mouth.x<Q(span-1)){
   int best=145,who=-1;
   for(int i=LOW;i<N;i++)if(fry(i)&&visible(i)&&i!=crab.target&&!swim[i].panic){
      int ahead=(fish[i].x-mouth.x)*p->dir/256;
      int dy=ab(fish[i].y-mouth.y)/256;
      if(ahead<21 || ahead>100 || dy>55 || fish[i].y>Q(155))continue;
      int cost=ab(ahead-44)+dy*2+pick(16);
      if(cost<best){who=i;best=cost;}
   }
   if(who>=0){
     hunter.target=who;hunter.id=fish[who].pass;hunter.age=0;
     hunter.delay=8+pick(14);hunter.locked=0;
     swim[who].alert=hunter.delay+9;
   }
 }
 int aim=a->home+sn(a->phase+a->age*5)*a->amp;
 int speed=a->speed;
 if(hunter.target>=0){
    int i=hunter.target;
    Fish f=fish[i];hunter.age++;
    int gap=(f.x-mouth.x)*p->dir;
    int burst=hunter.age>hunter.delay || gap<Q(31);
    if(burst)hunter.locked++;
    if(!hunter.locked){
       aim=f.y;speed=min(speed,262);
    }else{
       aim=f.y;speed=913;
       if(gap<Q(34) && !swim[i].panic && pick(100)<(swim[i].caution+12)/11){
          startle(i,f.y>Q(99)?-1:1,29+pick(17));
          scatter(f.x,f.y,i);
       }
    }
    if(!visible(i) || gap<-Q(13) || hunter.locked>45 || hunter.age>65){
       hunter.target=-1;hunter.rest=52+pick(41);hunter.miss=23;
    }
 }
 int desired=cap(aim,Q(36),Q(128));
 int vertical=cap((desired-p->y)/9,-314,314);
 a->dy=follow(a->dy,vertical,35);
 a->dx=follow(a->dx,speed,81);
 p->x+=p->dir*a->dx;p->y+=a->dy;
 p->tilt=cap(a->dy/5,-50,50);p->beat=(p->beat+(p->kind==6?11:19)+a->dx/40)&1023;
 a->age++;
}
