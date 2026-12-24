// Keep the large display type legible. Apparent distance changes by
// varying letter count, weight and brightness as well as travel speed.
static const U palette[][5]={
 {ROSE,FLAME,HONEY,LEMON,PEARL},
 {AZURE,SKY,POOL,MINT,LEMON},
 {BLUE,SKY,POOL,ICE,WHITE},
 {FLAME,GOLD,LEMON,PEARL,WHITE},
 {VIOLET,PINK,ROSE,PEARL,ICE},
 {0x008bb7,0x22efd4,0x62ff99,0xeaff84,PEARL},
 {0x6659ff,0xbb62ff,0xff83ed,PINK,ICE}
};
#include "softhues.h"
static void ink(int i,int dx,int dy,int ch,int size,U c){
 Fish f=fish[i];int x=f.x+dx*f.dir,y=f.y+mul(dx,f.tilt)+dy;
 int light=visibility(i,x,y,4+size*2);
 if(i!=BIG && i!=crab.target && i!=hunter.target)light=mul(light,horseShade(x,y));
 if(i==hunter.target && ab(y-lip(fish[0]).y)<Q(22)){
   int gap=(x-lip(fish[0]).x)*fish[0].dir;
   light=cap((gap+Q(6))/6,0,256);
 }
 if(i==crab.target && (crab.mode==AIM || crab.mode==SNAP))light=max(light,245);
 if(f.kind==3)light=mul(light,inSchool(i)?250:220);
 label(x,y,ch,size,fade(c,light),f.dir);
}
// A broad, smiling whale made of brackets, tildes and punctuation.
static void whale(int i,int beat,int hungry){
 int kick=sn(beat)*11;
 for(int s=-1;s<=1;s+=2){
   ink(i,-Q(90),kick+s*Q(21),s<0?92:'/',2,AZURE);
   ink(i,-Q(76),kick+s*Q(15),'~',1,SKY);

   ink(i,-Q(43),kick/4+s*Q(13),s<0?'/':92,2,SKY);
   ink(i,-Q(30),kick/6+s*Q(23),s<0?'/':92,1,POOL);
 }
 ink(i,-Q(79),kick,'>',2,SKY);
 ink(i,-Q(61),kick/2,'<',2,ICE);
 for(int j=0;j<5;j++){
   ink(i,Q(-14+18*j),-Q(30)+Q((j-2)*(j-2)),j==0?'~':'_',2,j%2?POOL:SKY);
   ink(i,Q(-13+18*j), Q(29)-Q((j-2)*(j-2)),j==0?'~':'=',1,j%2?ICE:MINT);
 }
 for(int j=0;j<3;j++)ink(i,Q(-25+17*j),-Q(7)+sn(beat+j*70)*2,'~',1,j==1?SKY:BLUE);
 ink(i,-Q(4),Q(10)+sn(beat+330)*3,'v',2,POOL);
 ink(i,Q(15),Q(12)+sn(beat+250)*3,'/',1,SKY);
 ink(i,Q(71),-Q(20),92,1,SKY);
 ink(i,Q(57),-Q(4),t%103<5?'^':'O',2,PEARL);
 ink(i,Q(65),Q(11),hungry?'o':'u',1,PINK);
 ink(i,Q(83),Q(1),')',3,POOL);
 ink(i,Q(72),Q(21),'/',1,POOL);
 // Three little sprays of letters arc up from the blowhole.
 for(int j=0;j<16;j++){
    int a=hunter.spout-j*3;
    if(a<0 || a>45)continue;
    int x=Q(31)+a*((j&1?1:-1)*(100+(j%5)*28)-105);
    int y=-Q(36)-a*(837+35*(j%3))+a*a*17;
    ink(i,x,y,j%3?'.':'o',0,fade(j%2?ICE:POOL,min(256,(45-a)*25)));
 }
}
static void drawFish(int i){
 const Fish p=fish[i];int k=p.kind,beat=p.beat;
 if(p.x < -Q(3+halfw[k]) || p.x>Q(span+2+halfw[k]) || ab(p.y-Q(108))>Q(117+halfh[k]))return;
 const U *c=palette[p.palette];
 int hungry=eating==i && foodLeft>=-2 && foodLeft<=6;
 if(k==6){whale(i,beat,hungry);return;}
 if(k<=1){
   int wide=i==BIG && hunter.target>=0 && hunter.locked;
   int bite=i==BIG && hunter.hit>6;
   static const int mid[2][7]={{-56,-35,-18,-3,12,34,59},{-51,-33,-16,0,16,33,51}};
   const char *line=k?"><[=]o>":"><(((@>";
   static const int col[2][7]={{1,1,2,3,1,4,2},{0,1,2,3,2,4,2}};
   int tail=sn(beat)*4;
   for(int j=0;j<7;j++){
      int wobble=!j?tail:j==1?tail/3:j<5?sn(beat+j*73)/2:0;
      U tint=c[col[k][j]];
      if(j>=2&&j<5)tint=mix(tint,c[4],max(0,sn((t&1023)*8-j*96)-182)*2);
      if(wide && j==6){
         int gap=Q(7)+impulse(hunter.locked,0,6)*6;
         ink(i,Q(nose[k]),-gap,47,2,LEMON);
         ink(i,Q(nose[k]), gap,92,2,HONEY);
         continue;
      }
      if(bite && j==5){ink(i,Q(34),0,'^',2,PEARL);continue;}
      if(bite && j==6){ink(i,Q(nose[k]),0,'=',2,LEMON);continue;}
      int open=hungry&&j==6;
      ink(i,Q(mid[k][j]),wobble,open?'o':line[j],3-k-open,tint);
   }
   for(int s=-1;s<=1;s+=2){
      int fy=Q(k?18:24)+sn(beat+133*s)/2;
      ink(i,-Q(4),s*fy,s<0?'^':'v',k?1:2,c[s<0?3:2]);
      for(int j=-1;j<=1;j+=2){
         int dx=Q(-4+j*(k?21:23));
         ink(i,dx,s*(fy-Q(2))+sn(beat+j*192)/2,'~',k?0:1,c[1]);
      }
      ink(i,Q(k?-59:-68)+sn(beat+256),s*Q(k?14:17)+tail,s<0?92:'/',k?0:1,c[k?1:0]);
   }
 }else if(k==5){
   for(int j=0;j<6;j++){
     int x=(2*j-5)*15;
     int y=j==0?sn(beat)*3:j==1?sn(beat):0;
     int code="><{{o>"[j];
     if(!(p.pass%2))code="><((o>"[j];
     ink(i,x*128,y,hungry&&j==5?'o':code,2,c[(int[]){0,1,2,3,4,1}[j]]);
   }
   ink(i,-Q(2),-Q(15)+sn(beat)/2,'^',0,c[2]);
   ink(i,-Q(2), Q(15)+sn(beat)/2,'v',0,c[1]);
 }else{
   const char *line=k==2?(p.pass%2?"><))o>":"><((o>"):"><o>";
   int n=k==2?6:4;
   int pitch=k==2?11:k==3?10:12;

   for(int j=0;j<n;j++){
     int x=(j==n-1 && k!=3)?nose[k]:(j*2-n+1)*pitch/2;
     int flick=(j==0?sn(beat)*2:j==1?sn(beat)/2:0);
     int tone=j==n-2?4:(j==0?1:j==1?2:j==n-1?2:3);
     ink(i,Q(x),flick,hungry&&j==n-1?'o':line[j],k==3?0:1,inSchool(i)?schoolTone(i,tone):c[tone]);
   }
 }
}
