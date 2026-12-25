// Use the same seeded reef features as garden(). Rebuild only on resize.
typedef struct {
 int coral,top,clinic,hole,sand,flow,heading,shrimp;
 int ledge[64],height[64],count;
} Habitat;
static Habitat bay;
static void addLedge(int x,int y){
 if(bay.count>=COUNT(bay.ledge))return;
 bay.ledge[bay.count]=x;
 bay.height[bay.count++]=y;
}
static void mapHabitat(void){
 bay.count=0;
 int wide=span>=365;
 bay.coral=wide?185:span-53;
 bay.top=wide?212-(4+oceanSeed%2)*12:164;
 bay.clinic=wide?span-86:span-49;
 bay.sand=span*53/100;
 bay.hole=span*68/100;
 if(!wide)addLedge(bay.coral,bay.top);
 for(int x=161,i=0;x<span-137;i++){
    Patch p=patchAt(x,i);
    if(p.kind==0){
       int h=212-(4+p.seed%2)*12;
       addLedge(x+24,h);
       if(!i)bay.top=h;
    }
    if(p.kind==1 && span-116-x>p.count*18+61)
       bay.clinic=x+p.count*18+4;
    if(p.kind==4){
       addLedge(x+36,152);
       if(span-116-x>94)addLedge(x+73,176);
    }
    x=p.next;
 }
 // Keep burrow entrances out of a coral crown and apart from one another.
 if(wide){
    bay.sand=cap(span*49/100,241,span-102);
    bay.hole=cap(span*73/100,bay.sand+65,span-65);
    if(ab(bay.clinic-bay.hole)<54 && bay.hole-bay.sand>155)bay.hole-=65;
 }
 if(!t){
    bay.heading=signPick();bay.flow=60+pick(170);bay.shrimp=0;
 }
}
static int greenCount(void){return span<365?2:span<660?3:span<1050?4:5;}
static int freeSlot(int i){
 return !active(i) && !(crab.mode==CARRY && crab.held==i) && --swim[i].wait<=0;
}
static void settle(int i,int k,int x,int y,int d){
 arrive(i,d,d>0?x:span-1-x,y,k,k==CHROMIS?5:3,0,0);
 Swim *a=swim+i;
 a->hide=256;a->rest=pick(53);a->anchor=Q(x);
 a->alarm=pick(32);
}
static void reefResidents(void){
 if(--bay.flow<=0){
    bay.flow=95+pick(181);
    if(pick(3)){
       bay.heading=-bay.heading;
       for(int i=REEF;i<SCHOOL;i++)swim[i].turn=2*(i-REEF)+pick(6);
    }
 }
 if(freeSlot(CLEANER)){
    settle(CLEANER,WRASSE,bay.clinic,155,bay.heading);
    swim[CLEANER].alarm=0;
 }
 if(freeSlot(DART))settle(DART,DARTFISH,bay.hole,185,bay.heading);
 if(span>=430 && freeSlot(GUARD))settle(GUARD,SHRIMPGOBY,bay.sand,198,1);
 for(int i=REEF;i<REEF+greenCount();i++)if(freeSlot(i))
    settle(i,CHROMIS,bay.coral+pick(21)-10,bay.top+14,bay.heading);
 if(!active(MATE) && freeSlot(PAIR)){
    int dir=signPick(),y=65+pick(53),v=213+pick(110);
    arrive(PAIR,dir,-50,y,BUTTERFLY,3,v,6);
    if(span>=430 && pick(100)<74){
       arrive(MATE,dir,-150,y-18,BUTTERFLY,3,v,6);
       swim[MATE].partner=fish[PAIR].pass;
       swim[MATE].interest=92+pick(26);
    }
 }
}
