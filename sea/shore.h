// Rendering and the crab use the same seeded layout, even before the first
// draw, while hidden, and immediately after a window resize. Units: pixels.
typedef struct { int kind, count, next, shell; U seed; } Patch;
static Patch patchAt(int x,int index){
 static const int sequence[]={0,1,2,3,4,5,6,2,0,5,4,1,3,6,4,3,2,1,0,5};
 U r=scramble(oceanSeed+index*197u);
 int left=span-116-x,k=sequence[index%COUNT(sequence)];
 Patch p={.kind=k,.seed=r,.next=span};
 if(left<64){p.kind=-1;return p;}
 if(k==1 || k==5){
    p.count=min(left/18,k==1?9:5);
    int room=left-p.count*18;
    if(k==1 && room>158 && room<=377)p.shell=span-143;
    else p.next=x+p.count*18+(k==1?(index==1?289:183)+(r>>6)%43:112+(r>>6)%79);
 }else if(k==2){
    p.shell=x+34;p.next=x+116+(r>>3)%52;
 }else if(k==0)p.next=x+109+(r>>4)%47;
 else if(k==3)p.next=x+85+(r>>19)%25;
 else if(k==4)p.next=x+153+(r>>12)%59;
 else p.next=x+124+(r>>8)%61;
 return p;
}
// A small tide pool between the first weed bed and the red coral.
static int firstPool(void){return span>=365?129:span>270?80:0;}
static int nearestShell(U *seed){
 *seed=oceanSeed;
 int nearest=firstPool(),dist=ab(nearest-crab.x/256);
 for(int x=161,i=0;x<span-137;i++){
    Patch p=patchAt(x,i);
    int gap=ab(p.shell-crab.x/256);
    if(p.shell && gap<dist){nearest=p.shell;dist=gap;*seed=p.seed;}
    x=p.next;
 }
 return nearest;
}
enum { TAP=18 };
static int shellOpen(int x,U seed){
 int u=(t%761+seed%761)%761;
 int open=256-pulse(u,0,29,95,164);
 if(active(BIG))open=min(open,smooth((ab(fish[BIG].x-Q(x))/256-halfw[fish[BIG].kind]-8)*4));
 if(crab.mode==PROBE && crab.shell==x)
    return min(open,256-impulse(crab.age,TAP,TAP+4)+impulse(crab.age,TAP+21,TAP+43));
 return min(open,smooth((ab(crab.x-Q(x))/256-49)*9));
}
