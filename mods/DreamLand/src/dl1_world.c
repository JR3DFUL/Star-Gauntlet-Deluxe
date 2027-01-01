/* dl1_world.c - the original Kirby on ground that comes from outside (see dl1.h, "WORLD"). Included by dl1.c.
   How: the original runs with a fixed camera (its own switch, FF90 bit 4, as in its boss rooms) in a room of 16x16 blocks around him. The room is only a
   window: before every move of his the few blocks the original is about to test (07CD, 0819) are filled in from the callback, and the window is shifted so
   that he stays near the picture's middle. All places in RAM are shifted together, so nothing jumps in the world.
   Slopes: the original has none. The window's height may be shifted by single pixels, so the surface under him is always put on a block edge: he walks on what is
   flat ground for the original, and the world's height is added here. */
#define WB 48                    /* room pixel of the picture's upper left corner: D051 = D052 = 4 */
#define KCX (d->orgx+WB+W(0xD05C))
#define KFEET (d->orgy+WB+W(0xD05D))
#define WTOL 7                   /* pixels he steps up or down without jumping or falling */

static const Dl1Ground *ground(Dl1 *d,s32 bx,s32 by){
  int i=(int)((bx*7+by*13)&63); Dl1GCache *c=&d->gc[i];
  if(!c->ok||c->bx!=bx||c->by!=by){ dl_zero(&c->g,sizeof c->g); c->bx=bx; c->by=by; c->ok=1; if(d->solid) d->solid(d->suser,bx,by,&c->g); }
  return &c->g;
}
static int lerp16(int l,int r,s32 x,s32 bx){ int f=(int)(x-bx*16); if(f<0) f=0; if(f>15) f=15; return l==r?l:l+((r-l)*(2*f+1)+16)/32; }
/* what the original's test of one point would find there: 0 air, 1 from above only, 2 solid, 6 water */
static int ground_at(Dl1 *d,s32 x,s32 y){ const Dl1Ground *q=ground(d,x>>4,y>>4); int h=15-(int)(y&15);
  if((q->solid||q->oneway)&&h<lerp16(q->top_l,q->top_r,x,x>>4)&&h>=lerp16(q->bot_l,q->bot_r,x,x>>4)) return q->oneway?1:2; return q->water?6:0; }

static void put16(GB *g,u16 a,int add){ int v=(W(a)|W(a+1)<<8)+add; W(a)=(u8)v; W(a+1)=(u8)(v>>8); }
/* moves the window by dx,dy world pixels; all others keep their world places. kirby=0: he keeps his place in the window, i.e. he is moved in the world. */
static void shift(Dl1 *d,GB *g,int dx,int dy,int kirby){ int s; if(!dx&&!dy) return; d->orgx+=dx; d->orgy+=dy;
  for(s=kirby?0:1;s<16;s++){ W(0xD140+s)-=(u8)dx; W(0xD150+s)-=(u8)dy; if(W(0xD190+s)&1){ put16(g,(u16)(0xD0A1+3*s),-dx); put16(g,(u16)(0xD0D1+3*s),-dy); } else { W(0xD0A1+3*s)-=(u8)dx; W(0xD0D1+3*s)-=(u8)dy; } }
  if(kirby){ W(0xD05C)-=(u8)dx; W(0xD05D)-=(u8)dy; } }
/* puts a collision number into the window's block that holds this window pixel */
static void cell(GB *g,int px,int py,int n){ int x=px>>4,y=py>>4; if(x>=0&&x<16&&y>=0&&y<16) W(0xC100+y*16+x)=(u8)n; }

/* is there a slope in this column at his feet? Then walls and floors forgive WTOL pixels even in the air (both must use the same rule, or he gets into the ground) */
static int slopy(Dl1 *d,s32 col,s32 feet){ s32 by; for(by=(feet-9)>>4;by<=(feet+8)>>4;by++){ const Dl1Ground *q=ground(d,col,by); if((q->solid||q->oneway)&&q->top_l!=q->top_r) return 1; } return 0; }
/* before a move to the side (1:4000 right, 1:417C left): is the next column a wall for his body? The original tests the rows of feet-16 and feet-1. */
static void world_walls(Dl1 *d,GB *g,int dir){
  s32 cx=KCX,feet=KFEET,c0=(cx-5)>>4,c1=(cx+4)>>4,col=dir>0?c1+1:c0-1,by; int n=0,px,py,tol=((d->stand&&!(HR(0xFF8C)&4)&&!(HR(0xFF8E)&0xC0))||slopy(d,col,feet)||slopy(d,c0,feet)||slopy(d,c1,feet))?WTOL:0;
  for(by=(feet-16)>>4;by<=(feet-1)>>4;by++){ const Dl1Ground *q=ground(d,col,by); int t=dir>0?q->top_l:q->top_r,b=dir>0?q->bot_l:q->bot_r; s32 y=by*16+16;
    if(q->water&&!n) n=6; if(!q->solid||q->oneway||t<=b) continue; if(y-t<feet-tol&&y-b>feet-16+(q->bot_l!=q->bot_r?WTOL:0)) n=2; }
  px=(int)(col*16+8-d->orgx); py=WB+W(0xD05D); cell(g,px,py-16,n); cell(g,px,py-1,n);
}
/* the highest surface he can stand on in one column at x, not above lim(its slope); 0x7FFFFFFF = none */
static s32 surface(Dl1 *d,s32 col,s32 x,s32 feet,int soft,int *kind){ s32 by,best=0x7FFFFFFF;
  for(by=(feet-16)>>4;by<=(feet+24)>>4;by++){ const Dl1Ground *q=ground(d,col,by); int t,tol; s32 y; if(!q->solid&&!q->oneway) continue; t=lerp16(q->top_l,q->top_r,x,col); if(t<=lerp16(q->bot_l,q->bot_r,x,col)&&t==0) continue;
    if(q->oneway&&d->drop&&by*16<d->dropy+16) continue; tol=soft?WTOL:0; y=by*16+16-t; if(y<feet-tol||y>=best) continue; best=y; *kind=q->oneway==2?1:2; }
  return best; }
/* before the up and down moves (09DE): shifts the window and puts the floor or the ceiling on a block edge of it */
static void world_vertical(Dl1 *d,GB *g){
  s32 cx,feet,c0,c1,F=0x7FFFFFFF; int i,r,sf=0,rising=HR(0xFF8C)&4,gr=d->stand&&!rising&&!(HR(0xFF8E)&0xC0),have=0,nd,x,y;
  if(W(0xD05C)<68) shift(d,g,-16,0,1); else if(W(0xD05C)>=84+4) shift(d,g,16,0,1);
  while(W(0xD05C)<60) shift(d,g,-16,0,1); while(W(0xD05C)>=96) shift(d,g,16,0,1);
  cx=KCX; feet=KFEET; c0=(cx-5)>>4; c1=(cx+4)>>4; if(d->drop&&(feet>=d->dropy+17||rising)) d->drop=0;
  if(!gr) d->stand=0;                                                                 /* FF8D bit 6 alone is not enough: it stays on when he flies up from the ground */
  if(rising){ s32 head=feet-16,C=-0x7FFFFFFF; for(;c0<=c1;c0++){ s32 by; for(by=(head-24)>>4;by<=head>>4;by++){ const Dl1Ground *q=ground(d,c0,by); s32 b; if(!q->solid||q->oneway) continue; b=by*16+16-lerp16(q->bot_l,q->bot_r,cx,c0); if(b<=head+(q->bot_l!=q->bot_r?WTOL:0)&&b>C) C=b; } }
    if(C>-0x7FFFFFFF){ F=C+16; have=1; if(F>feet){ shift(d,g,0,(int)(F-feet),0); feet=F; } } }
  else { s32 cc=cx>>4,Fe=0x7FFFFFFF; int kc=2,ke=2,soft=gr||slopy(d,c0,feet)||slopy(d,c1,feet); sf=soft; F=surface(d,cc,cx,feet,soft,&kc); if(c0!=cc) Fe=surface(d,c0,cx,feet,soft,&ke); if(c1!=cc) Fe=surface(d,c1,cx,feet,soft,&ke);
    if(Fe!=0x7FFFFFFF&&(F==0x7FFFFFFF||Fe<=F-8))F=Fe; have=F!=0x7FFFFFFF;
    if(have&&(F<feet||(gr&&F<=feet+WTOL))){ if(F!=feet) shift(d,g,0,(int)(F-feet),0); feet=F; } else if(gr&&(d->put||(cx==d->lastx&&++d->idle>=8))){ HR(0xFF90)|=8; d->idle=0; } if(have||cx!=d->lastx) d->idle=0; d->lastx=cx; d->put=0; }      /* put into the air, or the ground is gone from under a Kirby who does not move: the original looks again (its own switch for that) */
  r=have?(int)((feet-F)&15):(int)(feet&15); nd=72+((r-8)&15); shift(d,g,0,W(0xD05D)-nd,1);
  for(i=0;i<256;i++) W(0xC100+i)=0;
  c0=(cx-5)>>4; c1=(cx+4)>>4; for(;c0<=c1;c0++){ x=(int)(c0*16+8-d->orgx); for(y=nd+WB-40;y<nd+WB+32;y+=8) if(ground(d,c0,(d->orgy+(y&~15)+8)>>4)->water) cell(g,x,y,6);
    if(have&&rising) cell(g,x,(int)(F-16-d->orgy)-1,2); if(have&&!rising){ int k=2; s32 f=surface(d,c0,cx,feet,sf,&k); if(f>=F-WTOL&&f<=F+(sf?WTOL:0)) cell(g,x,(int)(F-d->orgy),k); } }   /* each column its own number: beside a platform there may be water */
}

/* things from outside that he may inhale: quiet objects of the original's with no picture and no script; all tests are its own */
static void offer_flags(Dl1 *d,GB *g,int f){ int i; for(i=0;i<DL1_MAXOFFER;i++) if(d->of[i].slot&&d->of[i].state==0) W(0xD190+d->of[i].slot)=(u8)f; }
static void world_offers(Dl1 *d,GB *g){
  int i,s,k; for(i=0;i<DL1_MAXOFFER;i++){ Dl1Offer *o=&d->of[i]; s32 lx,ly; if(!o->used) continue; s=o->slot;
    if(o->state==1){ if(!W(0xD160+s)){ o->state=2; o->slot=0; o->told=0; } continue; }
    if(o->state==2) continue;
    lx=o->px-d->orgx; ly=o->py-d->orgy; k=lx>WB+4&&lx<WB+156&&ly>WB+4&&ly<WB+124;
    if(!k){ if(s) W(0xD160+s)=0; o->slot=0; continue; }
    if(!s){ for(s=1;s<9&&W(0xD160+s);s++) {} if(s==9) continue; o->slot=(u8)s; d->rec[s]=0; d->serial[s]++;
      W(0xD160+s)=1; W(0xD1E0+2*s)=0x8C; W(0xD1E1+2*s)=0x34; W(0xD39A+s)=1; W(0xD1B0+s)=0; W(0xD1C0+2*s)=0xB8; W(0xD1C1+2*s)=0x58;
      { static const u16 z[]={0xD100,0xD120,0xD25A,0xD2FA,0xD23A,0xD2DA,0xD35A}; for(k=0;k<7;k++) W(z[k]+2*s)=W(z[k]+2*s+1)=0; } }
    W(0xD170+s)=W(0xD180+s)=0x7F; W(0xD190+s)=5; W(0xD1A0+s)=0x80;
    W(0xD0A0+3*s)=0; W(0xD0A1+3*s)=(u8)(lx+8); W(0xD0A2+3*s)=(u8)((lx+8)>>8); W(0xD0D0+3*s)=0; W(0xD0D1+3*s)=(u8)(ly+16); W(0xD0D2+3*s)=(u8)((ly+16)>>8);
    W(0xD140+s)=(u8)(lx-WB+8); W(0xD150+s)=(u8)(ly-WB+16); }
}
static void world_after_inhale(Dl1 *d,GB *g){ int i; for(i=0;i<DL1_MAXOFFER;i++){ Dl1Offer *o=&d->of[i]; if(o->used&&o->slot&&!o->state&&(W(0xD1A0+o->slot)&1)){ o->state=1; W(0xD190+o->slot)=1; } } offer_flags(d,g,5); }

/* at the start of the original's collision pass, bank 5 in */
static void world_work(Dl1 *d,GB *g){ int i; u8 r[8]; for(i=0;i<8;i++) r[i]=g->r[i];
  if(d->hurt){ int c=12,last=d->hurt>999; u8 k=W(0xD140+c); if(last){ d->hurt=W(0xD086); W(0xD3F5)=0; } if(!W(0xD3F5)&&!W(0xD3E1)&&!W(0xD3E2)&&W(0xD086)){ W(0xD140+c)=(u8)(W(0xD140)+(d->hurt_right?16:-16)); W(0xD40B)=(u8)d->hurt; W(0xD40F)=0; g->r[0]=0; g->r[1]=(u8)c; gb_call(g,-1,0x4423,60000); W(0xD140+c)=k; } if(last) W(0xD086)=0; d->hurt=0; }
  for(i=0;i<8;i++) g->r[i]=r[i]; world_offers(d,g); }

/* returns 1 if the hook is done */
#define DL1_DOOR_STEPS 20      /* so long the original fades (measured) */
static int world_pc(Dl1 *d,GB *g,u16 pc){
  switch(pc){
  case 0x01F2: HR(0xFF90)|=0x10; HR(0xFF91)&=0x3F; return 0;
  case 0x4000: if(g->bank1==1) world_walls(d,g,1); return 0;
  case 0x417C: if(g->bank1==1) world_walls(d,g,-1); return 0;
  case 0x09DE: world_vertical(d,g); return 0;
  case 0x0ECE: d->stand=1; return 0;                                                  /* its down move ends on the ground / in the air */
  case 0x0EE0: d->stand=0; return 0;
  case 0x0DD1: d->drop=1; d->stand=0; d->dropy=KFEET; return 0;                                   /* he drops through a platform */
  case 0x4492: if(g->bank1==1) d->asks=!(HR(0xFF8E)&0x13); return 0;                  /* what follows there: UP, and then these bits, before it looks for a door (0483) */
  case 0x0566: if(d->leave&&d->whole) return 1; goto in;                              /* his picture at the door, 0566 to 0584 */
  case 0x058B: if(d->leave){ d->hold=0; g->pc=0x058E; } return 1;
  case 0x0649: if(d->leave){ g->pc=0x0655; } return 1;                                /* its loop while the picture fades (0655 to 066C), without the fade: Deluxe has its own */
  case 0x0668: if(d->leave) g->pc=++d->hold<DL1_DOOR_STEPS?0x0655:0x066E; return 1;
  case 0x0591: in: if(d->leave){ W(0xD082)=W(0xD083)=0; HR(0xFF8C)=HR(0xFF93)=0; HR(0xFF8D)=0x40; HR(0xFF92)&=0x20; g->pc=0x05E0; } return 1;      /* the door action: from here on the original loads the new room; what it does with him there (0584, 05CE, 05E0 ..) it does here too, without the room */
  case 0x0618: if(d->leave){ int i; for(i=0;i<DL1_MAXOFFER;i++){ if(d->of[i].slot) W(0xD160+d->of[i].slot)=0; dl_zero(&d->of[i],sizeof(Dl1Offer)); } HR(0xFF94)&=(u8)~0x88;      /* what was on its way into his mouth stays behind */ d->stand=d->put=1; d->leave=0; g->pc=0x0201; } return 1;
  case 0x0483: g->r[7]=0xFF; g->pc=0x050F; return 1;                                  /* no doors */
  case 0x2E20: { int s=g->r[1]; s32 x,y; if(W(0xD1A0+s)&1) return 1; x=(s32)(s16)(W(0xD0A1+3*s)|W(0xD0A2+3*s)<<8)-8+d->orgx; y=(s32)(s16)(W(0xD0D1+3*s)|W(0xD0D2+3*s)<<8)-(s>=13?16:8)+d->orgy;
      g->r[7]=(u8)ground_at(d,x,y); g->pc=0x2E29; return 1; }                         /* the ground test of shots and other objects, at the exact pixel */
  case 0x47E4: if(g->bank1==5) offer_flags(d,g,1); return 0;
  case 0x025C: world_after_inhale(d,g); return 0;
  case 0x4336: if(g->bank1==5) g->pc=0x4378; return 1;                                /* touching is the caller's business */
  }
  return 0;
}
/* on to the point behind the wait for VBlank in the original's loop (01F7): the last picture is out, the next one not yet drawn */
static void world_before(Dl1 *d);
static int loop_head(GB *g){ u64 end=g->cycles+300000; while(g->pc!=0x0201){ if(g->cycles>=end) return 0; gb_step(g); } return 1; }
static void start_floor(void *u,s32 x,s32 y,Dl1Ground *q){ if(y>=0){ q->solid=1; q->top_l=q->top_r=16; } }
void dl1_world(Dl1 *d,Dl1Solid f,void *user){ d->solid=f; d->suser=user; }
/* he is moved by x to the right, y down (pixels), and keeps what he does. Far: the whole room has moved, and everything of his goes along */
void dl1_world_shift(Dl1 *d,s32 x,s32 y){ GB *g=&d->gb; int r=(int)(x&15); if(!d->world||d->fight!=DL1_F_RUN) return; if(x>23||x<-23) d->orgx+=x-r; else r=(int)x;
  if(y>23||y<-23) d->orgy+=y; else shift(d,g,0,(int)y,0); if(r){ shift(d,g,r,0,0); shift(d,g,-r,0,1); } }
/* 0:0510 after its sound: FF8E bit 7 (flying) or 3 (mouth full) -> 385B / 380A and up to 19 rounds of its own small loop, in which he hangs where he is */
int dl1_world_door(Dl1 *d){ GB *g=&d->gb; if(!d->world||d->fight!=DL1_F_RUN||!W(0xD086)) return 0; if(d->leave) return 1; if(!loop_head(g)) return 0; d->leave=1; g->pc=d->whole?0x0510:0x0515; return 1; }      /* 0510: with its sound */
void dl1_world_put(Dl1 *d,s32 x,s32 y){ GB *g=&d->gb; int i; if(!d->world) return;
  for(i=0;i<90&&d->leave;i++){ world_before(d); gb_frame(g,0); }
  if(d->over||d->fight!=DL1_F_RUN) dl1_retry(d); else loop_head(g);
  for(i=0;i<DL1_MAXOFFER;i++){ if(d->of[i].slot) W(0xD160+d->of[i].slot)=0; dl_zero(&d->of[i],sizeof(Dl1Offer)); }
  for(i=1;i<16;i++) W(0xD160+i)=0; HR(0xFF94)&=(u8)~0x88; if(HR(0xFF8E)&0x10) HR(0xFF8E)&=(u8)~0x14; W(0xD3F6)=W(0xD3F7)=0;
  W(0xD074)=W(0xD075)=W(0xD078)=W(0xD079)=0; W(0xD054)=W(0xD056)=0; HR(0xFF8C)&=(u8)~0x0F; d->drop=0; d->stand=1; d->put=1; d->idle=0; d->hurt=0; d->moved=0;
  W(0xD05C)=(u8)(72+(((x>>8)-8)&15)); W(0xD05D)=80; W(0xD140)=W(0xD0A1)=(u8)(W(0xD05C)+8); W(0xD150)=W(0xD0D1)=88;      /* the window's x is always a whole number of blocks */
  d->orgx=(x>>8)-WB-W(0xD05C); d->orgy=(y>>8)-WB-80; for(i=0;i<256;i++) W(0xC100+i)=0; }
int dl1_world_hurt(Dl1 *d,int power,int from_right){ GB *g=&d->gb; if(!d->world||power<1||d->hurt||W(0xD3F5)||W(0xD3E1)||W(0xD3E2)||!W(0xD086)) return 0; d->hurt=power>255?255:power; d->hurt_right=from_right; return 1; }
void dl1_world_health(Dl1 *d,int n){ GB *g=&d->gb; if(n<1){ if(d->world&&W(0xD086)) d->hurt=1000; return; } if(n>W(0xD087)) n=W(0xD087); W(0xD086)=(u8)n; }      /* 0: the last blow, taken in the next step */
int dl1_world_offer(Dl1 *d,int id,s32 x,s32 y,s32 hw,s32 hh){ int i,f=-1; Dl1Offer *o; GB *g=&d->gb; s32 kx,ky,px,py; if(!d->world) return -1;
  for(i=0;i<DL1_MAXOFFER;i++){ if(d->of[i].used&&d->of[i].id==id) break; if(!d->of[i].used&&f<0) f=i; }
  if(i==DL1_MAXOFFER){ if(f<0) return -1; i=f; dl_zero(&d->of[i],sizeof(Dl1Offer)); d->of[i].used=1; d->of[i].id=id; }
  o=&d->of[i]; o->seen=1; if(o->state) return o->state;
  x>>=8; y>>=8; hw=(hw>>8)-6; hh=(hh>>8)-6; if(hw<0) hw=0; if(hh<0) hh=0; kx=KCX; ky=KFEET-8; px=kx<x-hw?x-hw:kx>x+hw?x+hw:kx; py=ky<y-hh?y-hh:ky>y+hh?y+hh:ky;
  if(hw==0) px=x; if(hh==0) py=y; o->px=px; o->py=py; o->ox=x-px; o->oy=y-py; return 0; }
int dl1_world_pulls(const Dl1 *d,Dl1Pull *p,int max){ int i,k=0; for(i=0;i<DL1_MAXOFFER&&k<max;i++){ const Dl1Offer *o=&d->of[i]; if(!o->used||!o->state) continue; if(o->state==2&&o->told!=1) continue;
    p[k].id=o->id; p[k].state=o->state; p[k].x=o->sx+o->ox*256; p[k].y=o->sy+o->oy*256; k++; } return k; }
int dl1_world_shots(const Dl1 *d,Dl1Hazard *h,int max){ const Dl1Latch *l=&d->shown; int s,k=0; if(!d->world) return 0;
  for(s=13;s<15&&k<max;s++){ const u8 *p; int kd; if(l->w[0x160+s]!=1||!(l->w[0x1A0+s]&0x80)||(l->w[0x1B0+s]&4)) continue; kd=kind_of(d,l,s); if(kd!=DL1_K_STAR&&kd!=DL1_K_AIR&&kd!=DL1_K_FIRE&&kd!=DL1_K_BOMB&&kd!=DL1_K_BLAST) continue;
    p=d->gb.rom+((l->w[0x1E0+2*s]|l->w[0x1E1+2*s]<<8)&0x3FFF); h[k].kind=(u8)kd; h[k].slot=(u8)s; h[k].damage=p[3]; h[k].inhalable=0; h[k].hw=p[1]*256; h[k].hh=p[2]*256;
    h[k].x=(l->orgx-8)*256+(l->w[0xA0+3*s]|l->w[0xA1+3*s]<<8)+(s32)(s8)l->w[0xA2+3*s]*65536; h[k].y=(l->orgy-16)*256+(l->w[0xD0+3*s]|l->w[0xD1+3*s]<<8)+(s32)(s8)l->w[0xD2+3*s]*65536; k++; }
  return k; }
/* each dl1_step: before and after the frame */
static void world_before(Dl1 *d){ int i; d->asks=0; for(i=0;i<64;i++) d->gc[i].ok=0; (void)d; }
static void world_after(Dl1 *d){ GB *g=&d->gb; int i; for(i=0;i<DL1_MAXOFFER;i++){ Dl1Offer *o=&d->of[i]; int s=o->slot; if(!o->used) continue;
    if(o->state==1&&s&&W(0xD160+s)){ o->sx=(d->orgx-8)*256+(s32)(s16)(W(0xD0A1+3*s)|W(0xD0A2+3*s)<<8)*256+W(0xD0A0+3*s); o->sy=(d->orgy-16)*256+(s32)(s16)(W(0xD0D1+3*s)|W(0xD0D2+3*s)<<8)*256+W(0xD0D0+3*s); }
    if(o->state==1&&s&&!W(0xD160+s)){ o->state=2; o->slot=0; o->told=0; }
    if(o->state==2&&o->told<9) o->told++;
    if(!o->seen&&o->state!=1){ if(s) W(0xD160+s)=0; o->used=0; o->slot=0; } o->seen=0; } }
int dl1_start_world(Dl1 *d,const u8 *rom,u32 size){
  GB *g=&d->gb; int i; if(!boot(d,rom,size,0)) return 0;
  for(i=0;i<30;i++) gb_frame(g,0);                                                    /* the stage's first screen: no enemy on it */
  if(!loop_head(g)) return 0;
  for(i=1;i<16;i++) W(0xD160+i)=0;
  W(0xD051)=W(0xD052)=4; W(0xD3ED)=W(0xD3EE)=4; W(0xD053)=W(0xD055)=0; W(0xD03F)=W(0xD040)=16; for(i=0;i<256;i++){ W(0xC100+i)=0; W(0xCA00+i)=(u8)i; }
  HR(0xFF90)|=0x10; HR(0xFF91)&=0x3F; W(0xD05C)=76; W(0xD05D)=80;
  g->r[7]=0xFF; gb_call(g,-1,0x1EB4,20000); W(0xD03C)=0xFF;                            /* no music: only his own sounds */
  d->world=1; d->stand=1; d->orgx=-WB-80; d->orgy=-WB-80; W(0xD05C)=80; d->solid=start_floor; for(i=0;i<120;i++){ world_before(d); gb_frame(g,0); } if(!loop_head(g)) return 0; d->solid=0; d->ev=0; gb_audio(g,0,GB_ABUF); dl_copy(&d->ready,g,sizeof(GB)); for(i=0;i<16;i++) d->rec0[i]=d->rec[i]; d->cur0=d->cur; d->ok=1; return dl1_retry(d); }
