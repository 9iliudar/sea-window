typedef struct {int x,y,life,size,drift;} Bubble;
static Bubble air[96];
static int airIndex;

static void release(Pt pt,int size,int d){
 air[airIndex]=(Bubble){pt.x,pt.y,0,size,d};
 airIndex=(airIndex+1)%COUNT(air);
}

static void fleck(int x,int y,int ch,U color,int brightness){
 int k=mul(cap(brightness,0,256),visibility(N,x,y,4));
 if(k>13)type(x,y,ch,0,fade(color,k));
}
static void water(void){
 // Suspended plankton and air pass straight through the viewing area.
 // Use fixed cells to keep existing specks in place while revealing new water.
 int cells=(span+216)/434;
 for(int cell=-cells;cell<=cells;cell++)for(int i=0;i<27;i++){
    U r=scramble(oceanSeed+671u+i*11u+cell*3917u);
    int n=(int)(r&1023);
    int h=Q(230)-(int)((t*(U)(33+(n%67))+r)%Q(240));
    int x=(int)((t*(U)(6+n%19)+(r>>5))%Q(238))-Q(10)+sn(4*(t&1023)+n)*4;
    x+=Q(span-217)/2+cell*Q(217);
    if(x < -Q(6) || x>Q(span+6))continue;
    fleck(x,h,i%8?'.':'+',i%3?0x22bfff:MINT,77+sn((t&1023)*7+i*13)/5);
 }
 for(int i=0;i<COUNT(air);i++){
    Bubble a=air[i];
    if(a.life<0||a.life>240)continue;
    int dt=a.life,y=a.y-(223+29*a.size)*dt-(dt*dt)/4;
    int x=a.x+min(18,dt)*a.drift*105+sn(dt*15+i*75)*3-sn(i*75)*3;
    fleck(x,y,a.size?'o':'.',a.size?SKY:ICE,210-dt/2);
 }
}
static void mouthContact(void){
 int i=hunter.target;
 if(!active(BIG)||!hunter.locked||!sameFish(i,hunter.id))return;
 Pt p=lip(fish[0]);Fish f=fish[i];
 if(ab(f.x-p.x)>Q(8) || ab(f.y-p.y)>Q(12))return;
 if(i==crab.target || !visible(i))return;
#ifdef HOST
 assert(fry(i) && f.pass==hunter.id && i!=crab.target);
#endif
 retire(i);scatter(f.x,f.y,i);
 hunter.target=-1;hunter.hit=20;hunter.rest=60+pick(40);
 release(p,1,f.dir);release(p,0,-f.dir);
}
static void food(void){
 if(eating<0)return;
 if(--foodLeft>0){
   goal.x=follow(goal.x,crab.x,630);
   goal.y+=Q(3);
   // A passing fish can intercept the star with its mouth.
   for(int i=0;i<N;i++)if(visible(i) && i!=crab.target && i!=hunter.target && visibility(i,fish[i].x,fish[i].y,5)>96){
      Pt m=lip(fish[i]);
      if(ab(m.x-goal.x)<Q(10) && ab(m.y-goal.y)<Q(9) && !swim[i].panic){
         goal=m;eating=i;foodLeft=0;break;
      }
   }
   if(foodLeft>0 && goal.y>=crab.y-Q(8)){
      foodLeft=0;goal=(Pt){crab.x,crab.y};supper();
   }
 }
 if(!foodLeft){release(goal,1,1);release(goal,0,-1);}
 if(foodLeft<-27)eating=-1;
}
static void tick(void){
 t++;
 for(int i=0;i<COUNT(air);i++)if(air[i].life>=0 && ++air[i].life>240)air[i].life=-1;
 visitors();
 if(active(BIG))moveBig();
 for(int i=1;i<N;i++)if(active(i))moveSmall(i);
 for(int i=0;i<N;i++)if(active(i)){
    Fish f=fish[i];
    if((f.dir>0?f.x-Q(span-1):-f.x)>Q(18+halfw[f.kind])){
       retire(i);
       if(!i)hunter=(Hunter){.target=-1,.spout=-1};
       continue;
    }
    if(visible(i)&&pick(365)==0)release(lip(f),pick(2),f.dir);
 }
 mouthContact();inhabit();food();horseTick();
 if(horseVisible() && --pony.puff<=0){
    Pt p={pony.x+pony.dir*Q(41),pony.y-Q(24)};
    release(p,1,pony.dir);pony.puff=53+seaRoll(121);
 }
 if(hunter.hit==15 || hunter.hit==9)release(lip(fish[0]),1,fish[0].dir);
 if(crab.mode==CARRY && crab.age==2)release(crab.tip,1,crab.arm);
 if(crab.joy==24 || crab.joy==17)release((Pt){crab.x,crab.y-Q(13)},crab.joy==17,-crab.arm);
}
void start_seeded(U seed){
 t=airIndex=foodLeft=0;eating=-1;
 for(int j=0;j<COUNT(air);j++)air[j].life=-1;
 openWater(seed);beginHorse(seed);
}
void start_engine(void){start_seeded(12345u);}
void restore_growth(U value){
 crab.meals=(int)(value&0xffffff);crab.skill=min(10,value>>24);
}
U growth(void){return ((U)crab.skill<<24)|(crab.meals&0xffffffu);}
unsigned feed(unsigned n){
 (void)n;
 if(foodLeft>0)return 0;
 eating=N;goal=(Pt){crab.x,-Q(7)};foodLeft=72;
 return 1;
}
static void reward(void){
 if(eating<0)return;
 if(foodLeft>0){
    type(goal.x,goal.y,'*',1,LEMON);
    type(goal.x-Q(3),goal.y-Q(9),'.',0,HONEY);
    type(goal.x+Q(2),goal.y-Q(15),'.',0,PEARL);
 }else if(eating!=N)heart(goal.x,goal.y-Q(15),-foodLeft);
}
static void compose(void){
 water();garden();
 for(int i=N-1;i>=0;i--)if(active(i))drawFish(i);
 drawHorse();drawCrab();reactions();reward();
}
