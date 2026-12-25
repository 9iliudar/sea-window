// Real engine ticks and controlled encounters. No wall clock or GUI needed.
#include "Engine.c"
#include <stdio.h>

static void emptyReef(void){
    beginOcean(3182,0);
    setOceanAspect(4);
    for(int i=0;i<N;i++)swim[i].live=0;
    pony.rest=100;
    crab.x=Q(71);
}
static void safePlaces(void){
    emptyReef();
    settle(GUARD,SHRIMPGOBY,bay.sand+34,179,1);
    swim[GUARD].alarm=swim[GUARD].hide=0;
    bay.shrimp=256;
    guardBurrow(GUARD);assert(!swim[GUARD].action);
    crab.x=Q(bay.sand-73);
    guardBurrow(GUARD);assert(swim[GUARD].action && visible(GUARD));
    for(int i=0;i<6;i++)guardBurrow(GUARD);
    assert(!bay.shrimp && visible(GUARD));
    for(int i=0;i<32;i++)guardBurrow(GUARD);
    assert(!visible(GUARD));
    settle(REEF,CHROMIS,bay.coral,106,1);
    swim[REEF].alarm=swim[REEF].hide=0;
    arrive(BIG,1,bay.coral-60,97,JACK,2,330,0);
    for(int j=0;j<45;j++)chromis(REEF);
    assert(swim[REEF].hide==256 && !fry(REEF) && !prey(REEF));
    hunter.target=REEF;hunter.id=fish[REEF].pass;hunter.locked=1;
    moveBig();assert(hunter.target<0);
    retire(BIG);
    for(int j=0;j<140;j++)chromis(REEF);
    assert(visible(REEF) && fish[REEF].y<Q(bay.top));
    settle(DART,DARTFISH,bay.hole,140,-1);
    crab.x=Q(bay.hole-20);
    for(int j=0;j<45;j++)guardBurrow(DART);
    assert(!visible(DART) && !prey(DART));
}
static void noFreeLunch(void){
    emptyReef();
    for(int i=BIG;i<=CALF;i++){
        arrive(i,1,150,91,i?YOUNG_WHALE:HUMPBACK,2,270,0);
        assert(feed(0));goal=lip(fish[i]);goal.y-=Q(3);food();
        assert(foodLeft>0 && eating==N);
        foodLeft=0;retire(i);
    }
    arrive(BIG,1,bay.clinic-91,103,GROUPER,0,270,0);
    settle(CLEANER,WRASSE,bay.clinic,103,-1);
    swim[CLEANER].hide=0;
    hunter.station=120;moveBig();
    assert(hunter.cleaning && hunter.target<0);
    arrive(LOW,-1,span-bay.clinic-20,104,FUSILIER,2,286,0);
    moveBig();assert(hunter.cleaning && hunter.target<0);
    retire(CLEANER);moveBig();assert(!hunter.cleaning && !hunter.station);
}
static unsigned observe(unsigned seed,int frames,unsigned *events){
    beginOcean(seed,0);
    setOceanAspect(6);
    unsigned seen=0,hash=12345;
    for(int j=0;j<frames;j++){
        tick();
        assert(!hunter.cleaning || (hunter.target<0 && active(CLEANER) && active(BIG)));
        Sighting list[MAX_SIGHTINGS];
        int count=sightings(list);
        for(int i=0;i<count;i++)assert(list[i].name && list[i].behavior && list[i].count>0 && list[i].guideID>=6 && list[i].guideID<=16);
        for(int i=0;i<N;i++)if(visible(i)){
            Fish p=fish[i];
            seen|=1u<<p.kind;
            hash=scramble(hash+(U)p.x+7u*p.y+11u*p.kind);
        }
        if(hunter.cleaning && ab(lip(fish[CLEANER]).x-lip(fish[BIG]).x)<Q(10))events[0]++;
        if(active(BIG) && hunter.cover && !swim[BIG].dx)events[1]++;
        if(active(BIG) && fish[BIG].kind==JACK && hunter.locked)events[2]++;
        if(active(REEF) && swim[REEF].hide==256)events[3]++;
        if(visible(GUARD) && swim[GUARD].action)events[4]++;
        if(visible(DART) && swim[DART].action)events[5]++;
        if(visible(PAIR) && visible(MATE) && fish[PAIR].tilt>90)events[6]++;
        if(active(SWIFT) && fish[SWIFT].y<0)events[7]++;
        if(pony.sip)events[8]++;
        if(visible(CALF) && visible(BIG) && fish[CALF].y<Q(34))events[9]++;
        if(visible(BIG) && hunter.hit)events[10]++;
    }
    events[11]|=seen;
    return hash;
}
int main(void){
    safePlaces();noFreeLunch();
    unsigned events[12]={0};
    unsigned trace=observe(1103,3500,events);
    assert(trace==observe(1103,3500,events));
    assert(trace!=observe(1104,3500,events));
    for(int k=0;k<4;k++)observe(800+k,19500,events);
    for(int i=0;i<12;i++){printf(" %u",events[i]);assert(events[i]);}
    assert(events[11]==(1u<<(FLYING+1))-1);
    for(int j=0;j<11000;j++){
        if(j%23==0)setOceanAspect(1+(j*13%39)*.5);
        if(j%162==0)feed(0);
        if(j%317==0)request_ambush();
        tick();
        assert(crab.x>=Q(47) && crab.x<=Q(span-48));
        assert(!hunter.cleaning || active(BIG));
    }
    puts("\nPASS species, independent encounters, hidden prey, food, seed reproducibility, resize");
}
