// Exercise the production simulation without starting the menu bar app.
#include "Engine.c"
#include <stdio.h>

static void quiet(void){
    beginOcean(361,0);
    setOceanAspect(3);
    for(int i=0;i<N;i++)swim[i].live=0;
    pony.rest=100;
    crab.x=crab.home=Q(310);
    crab.dx=0;
}
static void stars(void){
    for(int side=-1;side<=1;side+=2){
        quiet();
        assert(feed(side<0?1:600) && !feed(0));
        assert((goal.x-crab.x)*side>0);
        for(int k=0;k<80;k++){inhabit();food();}
        assert(crab.meals==1 && growth()==1 && crab.mode!=BECKON);
    }
    quiet();
    assert(feed(600));
    inhabit();
    arrive(LOW,1,goal.x/256-15,90,3,1,256,0);
    goal.y=Q(87);
    food();
    assert(crab.mode==ROBBED && eating==LOW && crab.meals==0);
    retire(LOW);
    for(int k=0;k<40;k++){inhabit();food();}
    assert(crab.mode!=ROBBED && growth()==0);
}
static void shell(void){
    quiet();
    crab.x=Q(firstPool()+72);
    idleActivity();
    assert(crab.mode==PROBE && crab.arm==-1);
    for(int i=0;i<TAP;i++)inhabit();
    assert(ab(clawAt(-1).x-Q(firstPool()+17))<Q(1));
    assert(shellOpen(firstPool(),oceanSeed)==256);
    for(int i=0;i<7;i++)inhabit();
    assert(shellOpen(firstPool(),oceanSeed)==0 && crab.dx>0);
    setOceanAspect(1);
    assert(crab.mode!=PROBE && !firstPool());
}
static void instinct(void){
    quiet();
    crab.scoops=3;explore(DIG,1);
    crab.age=9;
    assert(clawAt(1).y>crab.y && clawAt(-1).y<crab.y);
    crab.age+=21;
    assert(clawAt(-1).y>crab.y && clawAt(1).y<crab.y);
    assert(request_ambush() && crab.mode==NAP);
    state(ROAM);crab.clean=1;crab.mealAge=36;
    idleActivity();assert(crab.mode==GROOM);
    arrive(BIG,1,312,120,0,1,300,0);
    inhabit();assert(crab.mode==HIDE);
    for(int k=0;k<52;k++)inhabit();
    assert(crab.duck && crab.mode==HIDE);
    retire(BIG);
    int peeked=0;
    for(int k=0;k<36;k++){inhabit();peeked|=crab.peek!=0;}
    assert(peeked && crab.mode!=HIDE && !crab.duck && growth()==0);
}
int main(void){
    stars();shell();instinct();
    int seen[ROBBED+1]={0};
    for(int width=1;width<=6;width++){
        beginOcean(282+width,0);
        setOceanAspect(width);
        for(int i=0;i<9000;i++){
            if(i%391==0)feed(0);
            int old=crab.meals;
            tick();
            assert(crab.meals>=old && crab.meals<=old+1);
            assert(crab.x>=Q(47) && crab.x<=Q(span-48));
            assert(crab.arm==1 || crab.arm==-1);
            assert(display_mood()>=0 && display_mood()<=17);
            seen[crab.mode]++;
        }
    }
    for(int i=0;i<COUNT(seen);i++)assert(seen[i]);
    puts("PASS star catch, theft, oyster, foraging, grooming, predator, resize and 54000 mixed ticks");
}
