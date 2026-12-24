// One hue family per school, with a moving glint along the flank.
static U schoolTone(int i,int tone){
 static const U scales[][5]={
   {0x3587eb,0x249cfb,0x39e9ff,0x87faff,0xddffff},
   {0xff514d,0xff7941,0xffbb53,0xffdc8a,0xfff3c9},
   {0x00a998,0x12c9b1,0x39f5bb,0x7afdc1,0xe4ffcd},
   {0x9875ff,0xac85ff,0xf098ff,0xffb6e6,0xffe1fe},
   {0x148ac1,0x16bce7,0x31e6d4,0x6cfbe2,0xf3ffa2}
 };
 School *s=&pods[(i-SCHOOL)/MEMBERS];
 int delay=places[i].behind;
 int flash=cap((sn(s->phase+(t&1023)*6-delay*2)-130)*2,0,230);
 U c=scales[s->shade][tone];
 c=mix(c,scales[s->shade][4],flash/3);
 return fade(c,cap(255-delay/7+sn(places[i].jitter)/18,196,256));
}
