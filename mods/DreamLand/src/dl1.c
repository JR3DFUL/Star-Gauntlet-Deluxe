/* dl1.c - see dl1.h. Include after (or together with) gb.c. Every number below is an address or value of the original program
   (USA/Europe, CRC32 40f25740); the meaning of each is written down in notes/dl1_map.md. */
#include "dl1.h"
#define W(a) (g->wram[(a)&0x1FFF])
#define HR(a) (g->hram[(a)&0x7F])

const Dl1Boss dl1_bosses[DL1_BOSSES]={
  {"Whispy Woods",0,0,0,4,{0,16,4,4},0x3586,6,6},{"Poppy Bros. Sr.",1,0,0,2,{0,0,4,3},0x356B,3,3},{"Lololo",1,0,1,8,{0,0,1,6},0x35F2,3,3},{"Lololo & Lalala",0,0,1,14,{0,0,4,5},0x35F2,6,6},
  {"Kabula",0,1,2,7,{17,0,4,3},0x35CE,8,40},{"Kracko Jr.",1,0,3,4,{0,16,2,5},0x35E0,3,3},{"Kracko",0,0,3,9,{0,0,4,5},0x35E9,6,6},{"King Dedede",0,0,4,5,{4,0,2,3},0x3616,10,10}};
static void dl_zero(void *p,u32 n){ volatile u8 *b=(volatile u8*)p; while(n--) *b++=0; }
static void dl_copy(void *d,const void *s,u32 n){ u64 *a=(u64*)d; const u64 *b=(const u64*)s; u32 i; for(i=0;i<n/8;i++) a[i]=b[i]; for(i=n&~7u;i<n;i++) ((u8*)d)[i]=((const u8*)s)[i]; }
static u32 dl_crc(const u8 *p,u32 n){ u32 c=~0u; while(n--){ int k; c^=*p++; for(k=0;k<8;k++) c=c>>1^(0xEDB88320u&(0u-(c&1))); } return ~c; }
static const u8 *props(const GB *g,int s){ u16 p=(u16)(g->wram[0x11E0+2*s]|g->wram[0x11E1+2*s]<<8); return g->rom+(p&0x3FFF); }   /* always in bank 0 */

/* the shot test of the original (5:45B0): is this object there, on the picture, not being inhaled, touchable? */
static int touchable(const GB *g,int s){ return g->wram[0x1160+s]&&(g->wram[0x11A0+s]&0x81)==0x80&&!(g->wram[0x1190+s]&4); }
static int boss_slot(const GB *g){ int s; for(s=1;s<13;s++) if(touchable(g,s)&&(props(g,s)[5]&8)) return s; return 0; }

static void call_keep(GB *g,int bank,u16 a,u32 max){ u8 r[8]; int i; for(i=0;i<8;i++) r[i]=g->r[i]; gb_call(g,bank,a,max); for(i=0;i<8;i++) g->r[i]=r[i]; }

/* the outside player's hits, done at the start of the original's own collision pass (bank 5 is in, D02C says so) */
static void outside_work(Dl1 *d,GB *g){
  int s;
  if(d->hits){ int n=d->hits; d->hits=0; s=d->hit_at?(d->hit_at<16&&touchable(g,d->hit_at)&&(props(g,d->hit_at)[5]&8)?d->hit_at:0):boss_slot(g); d->hit_at=0;      /* struck while the original lets nothing touch him: nothing, and it does not fall on the other one of two */
    if(s){ u8 r[8]; int i; for(i=0;i<8;i++) r[i]=g->r[i];
      if(d->boss) while(--n>0&&W(0xD39A+s)>1&&W(0xD093)){ W(0xD410)=0; W(0xD411)=0x0F; g->r[0]=0; g->r[1]=(u8)s; gb_call(g,-1,0x448A,60000); }
      else while(--n>0&&W(0xD39A+s)>1){ W(0xD39A+s)--; if(W(0xD093)>1) W(0xD093)--; }        /* more than one star's worth */
      W(0xD410)=0; W(0xD411)=0x0F; g->r[0]=0; g->r[1]=(u8)s; gb_call(g,-1,0x448A,60000);  /* = "shot D411 has hit object C"; slot 15 stands for the shot that is not there */
      for(i=0;i<8;i++) g->r[i]=r[i]; } }
  for(s=1;s<15;s++) if(d->take[s]){ int how=d->take[s]; u8 r[8]; int i; d->take[s]=0; if(!W(0xD160+s)) continue; for(i=0;i<8;i++) r[i]=g->r[i];
    if(s>=13&&how==2){ u8 k=W(0xD1B0+s); g->r[0]=0; g->r[1]=(u8)s; if(k&1) gb_call(g,-1,0x21CE,1000); else { u16 a=(k&8)?0x403C:(k&16)?0x4017:0x4026; g->r[2]=0x40; g->r[3]=0x08; g->r[4]=(u8)(a>>8); g->r[5]=(u8)a; gb_call(g,-1,0x21E6,4000); } }   /* 44F5: what a shot does when it has hit */
    else if(how==1){ g->r[0]=0; g->r[1]=(u8)s; gb_call(g,-1,0x21CE,1000); }
    else { const u8 *p=props(g,s); g->r[7]=(u8)(p[6]*2); gb_call(g,-1,0x3168,2000); g->r[0]=0; g->r[1]=(u8)s; g->r[2]=p[8]; g->r[3]=p[7]; if(p[8]) gb_call(g,-1,0x23AF,4000); else gb_call(g,-1,0x21CE,1000); }
    for(i=0;i<8;i++) g->r[i]=r[i]; }
}

/* the items: records in the enemy lists (bank D3F0: 7, in the Extra Game 0F), and their properties, by which they are checked */
static const u16 kItem[2][DL1_POWERS]={{0x4935,0x4645,0x45FC,0x5337},{0x4928,0x4645,0x45FC,0x5326}},kItemProp[DL1_POWERS]={0x3447,0x343B,0x3435,0x3441};
/* at the start of the collision pass: the item is made where Kirby is; he touches it in the next pass, when it has been on the picture once */
static void give_work(Dl1 *d,GB *g){ u8 r[8]; int i,s; for(i=0;i<8;i++) r[i]=g->r[i];
  if(d->item){ s=d->item; d->item=0; if(d->world&&W(0xD160+s)==1&&(W(0xD190+s)&0x40)){ g->r[0]=0; g->r[1]=(u8)s; gb_call(g,-1,0x43EF,60000); } }   /* on outside ground the touching pass is off: its result for this one object */
  if(d->give){ int p=d->give-1; u16 a=kItem[W(0xD039)?1:0][p]; const u8 *q=g->rom+(W(0xD3F0)&15)*0x4000+(a&0x3FFF);
    if(d->outside||!W(0xD086)||(HR(0xFF94)&0x24)||(q[4]|q[5]<<8)!=kItemProp[p]||++d->give_wait>30) d->give=0;
    else { g->r[4]=(u8)(a>>8); g->r[5]=(u8)a; gb_call(g,-1,0x37B9,8000);
      if(!(g->r[6]&0x10)){ s=g->r[1]&15; d->item=s; d->give=0; W(0xD3AA+s)=0xFF; W(0xD200+2*s)=W(0xD201+2*s)=0; } } }     /* FF = the original does not note it as taken for ever; 0 = it is not from a room's list */
  for(i=0;i<8;i++) g->r[i]=r[i]; }

static const u16 kWatch[]={0x2CD4,0x2F15,0x1D3F,0x1E96,0x1EB4,0x23AF,0x4423,0x4585,0x435A,0x432C,0x4336,0x43BF,0x0483,0x0510,0x0599,0x0648,
  /* world */ 0x01F2,0x4000,0x417C,0x09DE,0x0DD1,0x0ECE,0x0EE0,0x2E20,0x47E4,0x025C,0x0566,0x0618,0x4492,0x058B,0x0649,0x0668,0x0591};
static int kind_of(const Dl1 *d,const Dl1Latch *l,int s);
static int boot(Dl1 *d,const u8 *rom,u32 size,int extra);
#include "dl1_world.c"
static void on_pc(GB *g,u16 pc,void *user){
  Dl1 *d=(Dl1*)user; int i;
  switch(pc){
  case 0x2CD4: /* object E is about to add its sprites at C000+D095 */
    if(d->cur.nown<17){ i=d->cur.nown++; d->cur.own_slot[i]=g->r[3]; d->cur.own_at[i]=W(0xD095); } return;
  case 0x2F15: /* the drawing of all objects begins; what is in the list already are the lines of Kirby's breath (5:4A58) */
    d->cur.nown=0; d->cur.orgx=d->orgx; d->cur.orgy=d->orgy; if(W(0xD095)){ d->cur.nown=1; d->cur.own_slot[0]=16; d->cur.own_at[0]=0; } return;
  case 0x1D3F: /* the sprites go out */
    d->latched=1; d->shown=d->cur; dl_copy(d->shown.w,g->wram+0x1000,0x420); dl_copy(d->shown.h,g->hram,0x80);
    if(!d->world){ const u8 *w=d->shown.w; d->shown.orgx=-((w[0x51]-1)*16+(w[0x53]&15)); d->shown.orgy=DL1_ARENA_Y-((w[0x52]-1)*16+(w[0x55]&15)); } return;      /* the picture is always x 0, y 256 */
  case 0x0648: if(d->fight>=DL1_F_WON&&g==&d->gb) d->over=1; return;                  /* fades out to load something else */
  }
  if(g!=&d->gb) return;                              /* the scratch machine only shows, it must not count */
  if(d->world&&world_pc(d,g,pc)) return;
  switch(pc){
  case 0x1E96: if(d->nsfx<4) d->sfx[d->nsfx++]=g->r[7]; return;
  case 0x1EB4: if(d->nmusic<4) d->music[d->nmusic++]=g->r[7]; return;
  case 0x23AF: i=g->r[1]&15; d->serial[i]++; d->newobj[i]=1; d->rec[i]=(u16)(g->r[2]<<8|g->r[3]); if(d->rec[i]==0x41CC){ d->ev|=DL1_E_BOSS_DEAD; } return;
  case 0x4423: if(g->bank1==5) d->ev|=DL1_E_KIRBY_HURT; return;
  case 0x4585: if(g->bank1==5) d->ev|=DL1_E_BOSS_HURT; return;
  case 0x435A: if(g->bank1==1) d->ev|=DL1_E_JUMP; return;
  case 0x432C: if(g->bank1==5){ outside_work(d,g); give_work(d,g); if(d->world) world_work(d,g); } return;
  case 0x4336: if(g->bank1==5&&d->outside) g->pc=0x4378; return;                        /* no touching the Kirby who is not there */
  case 0x43BF: if(g->bank1==6&&d->fight>=DL1_F_WON) d->dance=1; return;                                       /* the ending: the original moves Kirby itself */
  case 0x0483: /* "is Kirby at a door?" - while booting: yes, at the one that leads into the boss' room */
    if(d->door==20){ const Dl1Boss *b=&dl1_bosses[d->boss]; W(0xDF00)=b->room; for(i=0;i<4;i++) W(0xDF01+i)=b->at[i]; g->r[4]=0xDF; g->r[5]=0; g->pc=0x04ED; d->door=21; return; }
    if(d->door==1){ const u8 *p=g->rom+0x3B3D; while(*p!=0xFF&&!(p[0]==0&&p[1]==3&&p[4]==4)) p+=9; g->r[4]=(u8)((p-g->rom+4)>>8); g->r[5]=(u8)(p-g->rom+4); g->pc=0x04ED; d->door=2; } return;
  case 0x0510: if(d->door==2) d->door=3; return;
  case 0x0599: /* D,E = the block of the new room at the picture's corner: the lowest screen instead of the top one */
    if(d->door==3){ g->r[2]=0; g->r[3]=16; d->door=4; } return;
  }
}

static void frame(Dl1 *d,u8 b){ gb_frame(&d->gb,b); }
static int boot(Dl1 *d,const u8 *rom,u32 size,int extra){
  GB *g=&d->gb; int i;
  dl_zero(d,sizeof *d); if(size!=262144||dl_crc(rom,size)!=0x40F25740u) return 0;
  for(i=0;i<(int)(sizeof kWatch/2);i++) d->watch[kWatch[i]>>3]|=(u8)(1<<(kWatch[i]&7));
  gb_init(g,rom,size); g->watch=d->watch; g->watch_fn=on_pc; g->watch_user=d;
  /* title: START until the original leaves it for the stage (D03B..: bank 6 loads stage 0, then the main loop at 01F2 runs) */
  for(i=0;i<1500;i++){ if(extra) W(0xD03A)=1; frame(d,(i&8)?0:GB_START);      /* D03A: the title's note of the secret buttons; the start of the game (01D5) takes it over into D039 */
    if(g->pc>=0x01F2&&g->pc<0x0205&&(g->lcdc&0x80)&&W(0xD086)==6) break; }
  return i<1500; }
static int in_loop(const GB *g){ return (g->lcdc&0x80)&&g->pc>=0x01F2&&g->pc<0x0205; }
static int lies(const GB *g,u16 prop){ int s; for(s=1;s<13;s++) if(g->wram[0x1160+s]&&(u16)(g->wram[0x11E0+2*s]|g->wram[0x11E1+2*s]<<8)==prop) return s; return 0; }
static int start(Dl1 *d){ GB *g=&d->gb; int i; gb_audio(g,0,GB_ABUF); dl_copy(&d->ready,g,sizeof(GB)); for(i=0;i<16;i++) d->rec0[i]=d->rec[i]; d->cur0=d->cur; d->ok=1; return dl1_retry(d); }
static int whispy(Dl1 *d,const u8 *rom,u32 size,int extra);
int dl1_start_boss(Dl1 *d,const u8 *rom,u32 size,int boss,int extra){
  GB *g=&d->gb; int i,s; const Dl1Boss *b; if(boss<=0||boss>=DL1_BOSSES) return whispy(d,rom,size,extra);
  if(!boot(d,rom,size,extra)) return 0; d->boss=boss; b=&dl1_bosses[boss]; for(i=0;i<30;i++) frame(d,0);
  if(b->stage){                                      /* the main program's own way to a stage (01DB: bank 6, 40E4), with the number of another one */
    for(i=0;i<400000&&g->pc!=0x01F2;i++) gb_step(g); if(g->pc!=0x01F2) return 0; W(0xD03B)=b->stage; g->pc=0x01DB;
    for(i=0;i<2400;i++){ frame(d,0); if(i>90&&in_loop(g)) break; } if(i==2400) return 0; }
  if(boss==DL1_DEDEDE) W(0xD043+5)=0;                /* his door is open: the original opens it when the four others are beaten again */
  d->door=20; for(i=0;i<600&&d->door!=21;i++) frame(d,GB_UP); if(d->door!=21) return 0;
  for(i=0;i<400;i++){ frame(d,0); if(W(0xD03E)==b->room&&in_loop(g)) break; } if(i==400) return 0; d->door=0;
  if(b->flying) for(i=0;;i++){                       /* Kabula: up to the leaf (properties 3441) that lets him fly and shoot, take it, and on until she comes */
    int x=W(0xD05C),y=W(0xD05D),k=GB_RIGHT,up; if(i==1500) return 0; if(lies(g,b->prop)) break;
    s=lies(g,0x3441); up=70; if(s){ int lx=W(0xD140+s)-8; up=W(0xD150+s)-16; if(x>lx-3&&x<lx+3) k=0; else if(x>=lx+3) k=GB_LEFT; }
    if(y>up&&i%6<3) k|=GB_UP; W(0xD3F5)=0x5A; W(0xD086)=W(0xD087); frame(d,(u8)k); if(i==1499) return 0; }
  W(0xD086)=W(0xD087); W(0xD3F5)=0; d->fight=0; return start(d); }
int dl1_start_fight(Dl1 *d,const u8 *rom,u32 size){ return whispy(d,rom,size,0); }
static int whispy(Dl1 *d,const u8 *rom,u32 size,int extra){
  GB *g=&d->gb; int i; if(!boot(d,rom,size,extra)) return 0;
  /* the stage runs: lead the original's door routine (it runs when UP is pressed) to the last door */
  d->door=1; for(i=0;i<600&&d->door<3;i++) frame(d,GB_UP); if(d->door<3) return 0;
  for(i=0;i<300;i++){ frame(d,0); if(W(0xD03E)==4&&(g->lcdc&0x80)&&g->pc>=0x01F2&&g->pc<0x0205) break; }
  if(i==300||d->door!=4) return 0; d->door=0;
  return start(d);
}
int dl1_retry(Dl1 *d){
  int i; if(!d->ok) return 0; dl_copy(&d->gb,&d->ready,sizeof(GB));
  d->leave=0; d->fight=d->world?DL1_F_RUN:DL1_F_INTRO; d->over=0; d->drop=0; d->stand=1; d->hurt=0; dl_zero(d->of,sizeof d->of); d->dance=0; d->fresh=1; d->cur=d->cur0; d->moved=0; d->hits=0; d->give=d->item=0; d->last_power=-1; d->last_blast[0]=d->last_blast[1]=d->last_shout=0; d->ev=0; d->nsfx=d->nmusic=0; for(i=0;i<16;i++){ d->take[i]=0; d->newobj[i]=0; d->rec[i]=d->rec0[i]; d->serial[i]++; }
  d->last_health=6; d->last_boss=0; d->bar_max=d->bar_last=d->bar_still=d->won_for=d->hit_at=0; return 1;
}
int dl1_audio(Dl1 *d,s16 *out,int max){ return gb_audio(&d->gb,out,max); }

/* ------------------------------------------------ the View */
#define LW(a) (l->w[(a)-0xD000])
#define LH(a) (l->h[(a)-0xFF80])
static int kind_of(const Dl1 *d,const Dl1Latch *l,int s){
  u16 p=(u16)(LW(0xD1E0+2*s)|LW(0xD1E1+2*s)<<8),r=d->rec[s];
  if(s==0) return DL1_K_KIRBY;
  if(r==0x45A2||r==0x41C6||r==0x41CC||(d->gb.rom[(p&0x3FFF)+5]==9)) return DL1_K_BOSS;
  if(p==0x359D) return DL1_K_APPLE;
  if(p==0x3596) return DL1_K_GUST;
  if(r==0x50FA||p==0x346B) return DL1_K_SPARKLE;
  if(r==0x4777||r==0x4770||r==0x477E) return DL1_K_COPY;
  { int i; for(i=0;i<DL1_POWERS;i++) if(p==kItemProp[i]) return DL1_K_ITEM; }
  if(s>=13&&(r==0x4184||r==0x4196||r==0x419C||r==0x418A)){ u8 k=LW(0xD1B0+s); if((k&4)&&(r==0x4184||r==0x419C)) return DL1_K_SHOUT; if(p==0x35B7&&(r==0x4184||r==0x419C)) return DL1_K_BLAST; if((k&16)&&p!=0x35B7) return DL1_K_BOMB; if(r==0x4196&&p!=0x35B7) return DL1_K_FIRE; }
  if(r==0x4184&&p!=0x35B7) return DL1_K_STAR;
  if((r==0x419C||r==0x418A||r==0x4196)&&p!=0x35B7) return DL1_K_AIR;
  return DL1_K_FX;
}
static void put_group(Dl1 *d,const Dl1Latch *l,const GB *n,Dl1View *v,int s,int from,int to){
  Dl1Group *q; int i,t,x,y,ax,ay,h=(n->lcdc&4)?2:1; u32 hs=2166136261u; const u8 *o;
  if(v->ngroup>=DL1_MAXGROUP) return; q=&v->group[v->ngroup]; q->ncell=0;
  if(s==16){ q->x=v->kx; q->y=v->ky; }
  else if(LW(0xD190+s)&1){ q->x=(s32)(LW(0xD0A0+3*s)|LW(0xD0A1+3*s)<<8|(s32)(s8)LW(0xD0A2+3*s)*65536)+(l->orgx-8)*256; q->y=(s32)(LW(0xD0D0+3*s)|LW(0xD0D1+3*s)<<8|(s32)(s8)LW(0xD0D2+3*s)*65536)+(l->orgy-16)*256; }
  else { q->x=v->cam_x+(LW(0xD140+s)-8)*256; q->y=v->cam_y+(LW(0xD150+s)-16)*256; if(s==0){ q->x+=LW(0xD054); q->y+=LW(0xD056); } }
  ax=(q->x>>8)-(v->cam_x>>8); ay=(q->y>>8)-(v->cam_y>>8);
  q->minx=q->miny=127; q->maxx=q->maxy=-128;
  for(i=from;i<to&&i<40;i++) for(t=0;t<h;t++){
    Dl1Cell *c; u8 raw[64]; int tile,row=t; o=&n->oam[i*4]; if(o[0]==0||o[0]>=160||q->ncell>=DL1_MAXCELL) continue;
    c=&q->cell[q->ncell]; tile=h==2?(o[2]&0xFE)|((o[3]&0x40)?1-t:t):o[2]; gb_tile(n,(u32)tile*16,raw);
    c->dx=(s16)(o[1]-8-ax); c->dy=(s16)(o[0]-16+8*row-ay); c->pal=o[3]>>4&1; c->behind=o[3]>>7; c->oam=(u8)i; c->tile=(u8)tile;
    for(y=0;y<8;y++) for(x=0;x<8;x++){ u8 p=raw[((o[3]&0x40)?7-y:y)*8+((o[3]&0x20)?7-x:x)]; c->px[y*8+x]=p; if(p){ int X=c->dx+x,Y=c->dy+y; if(X<q->minx)q->minx=(s16)X; if(Y<q->miny)q->miny=(s16)Y; if(X>=q->maxx)q->maxx=(s16)(X+1); if(Y>=q->maxy)q->maxy=(s16)(Y+1); } }
    hs=(hs^(u8)c->dx)*16777619u; hs=(hs^(u8)c->dy)*16777619u; for(x=0;x<64;x++) hs=(hs^c->px[x])*16777619u;
    q->ncell++; }
  if(!q->ncell) return;
  if(s==16){ q->slot=16; q->kind=DL1_K_FX; q->serial=0; q->pic=0; q->hash=hs; q->pal=q->cell[0].pal; q->vx=q->vy=0; q->facing=LH(0xFF92)>>5&1; v->ngroup++; return; }
  q->slot=(u8)s; q->kind=(u8)kind_of(d,l,s); q->serial=d->serial[s]; q->hash=hs; q->pal=q->cell[0].pal; q->pic=(u16)(LW(0xD1C0+2*s)|LW(0xD1C1+2*s)<<8);
  q->vx=(s16)(LW(0xD100+2*s)|LW(0xD101+2*s)<<8); q->vy=(s16)(LW(0xD120+2*s)|LW(0xD121+2*s)<<8);
  if(s==0){ q->vx=v->kvx; q->vy=v->kvy; } q->facing=s==0?LH(0xFF92)>>5&1:q->vx<0;
  v->ngroup++;
}
/* Kirby's state as the original's own selector (139B) chose it: which entry of its animation tables (157D right, 15B7 left) runs */
static int kirby_anim(const Dl1 *d,const Dl1Latch *l){
  const u8 *t=d->gb.rom+((LH(0xFF92)&0x20)?0x15B7:0x157D),*o=d->gb.rom+((LH(0xFF92)&0x20)?0x157D:0x15B7); int i;
  for(i=0;i<29;i++) if(t[2*i]==LW(0xD083)&&t[2*i+1]==LW(0xD082)) return i;
  for(i=0;i<29;i++) if(o[2*i]==LW(0xD083)&&o[2*i+1]==LW(0xD082)) return i;
  return 255;
}
static int kirby_state(const Dl1Latch *l,int an){
  u8 a=LH(0xFF8D),e=LH(0xFF8E),k=LH(0xFF92),x=LH(0xFF94);
  if(LW(0xD086)==0) return DL1_KS_DEAD;
  if((x&0x20)&&(LW(0xD3BF)&9)) return DL1_KS_SHOUT;
  if(x&8) return DL1_KS_HURT;
  if((LH(0xFF95)&0x28)==0x28) return DL1_KS_FIRE;
  if((e&0x80)&&(e&4)) return DL1_KS_EXHALE;
  if(e&0x80) return DL1_KS_FLY;
  if(e&0x10) return (e&8)?DL1_KS_SWALLOW:DL1_KS_INHALE;
  if(an==0x15) return DL1_KS_SPIT; if(an==0x16||an==0x17||an==0x18) return DL1_KS_SWALLOW;
  if(e&8) return (a&0x40)?DL1_KS_FULL:DL1_KS_FULLAIR;
  if(k&0x10) return DL1_KS_DUCK;
  if(!(a&0x40)) return (LW(0xD078)&0x80)?DL1_KS_JUMP:DL1_KS_FALL;
  return (LW(0xD074)|LW(0xD075))?DL1_KS_WALK:DL1_KS_STAND;
}
/* w = D000.., h = FF80..: FF95 bit 5 curry, bit 6 leaf; D3BE bit 1 Mike, bit 2 bomb (they count while his mouth is full: FF8E bit 3; the original leaves the notes when he loses them otherwise).
   While he shouts the Mike's note is gone already: then its object (slots 13, 14, D1B0 bit 2) tells it */
static int power_of(const u8 *w,const u8 *h){ int s; if(h[0x15]&0x20) return DL1_P_CURRY; for(s=13;s<15;s++) if(w[0x160+s]==1&&(w[0x1B0+s]&4)) return DL1_P_MIKE;
  if(h[0x0E]&8){ if(w[0x3BE]&2) return DL1_P_MIKE; if(w[0x3BE]&4) return DL1_P_BOMB; } return (h[0x15]&0x40)?DL1_P_MINT:DL1_P_NONE; }
static int power_left_of(const u8 *w,const u8 *h){ return (h[0x15]&0x60)&&!(h[0x11]&1)?w[0x3DF]|w[0x3E0]<<8:0; }
static void build(Dl1 *d,const GB *n,Dl1View *v){
  const Dl1Latch *l=&d->shown; int i,x,y; u8 same[256];
  v->lcd_on=n->lcdc>>7; for(i=0;i<4;i++){ v->bgp[i]=n->bgp>>(2*i)&3; v->obp[0][i]=n->obp0>>(2*i)&3; v->obp[1][i]=n->obp1>>(2*i)&3; }
  v->shake_x=v->shake_y=0;
  v->cam_x=(l->orgx+(LW(0xD051)-1)*16+(LW(0xD053)&15))*256; v->cam_y=(l->orgy+(LW(0xD052)-1)*16+(LW(0xD055)&15))*256;
  /* tiles */
  v->any_cell_changed=0; if(!d->world) for(i=0;i<256;i++){ u32 a=(n->lcdc&0x10)?(u32)i*16:0x1000u+(u32)((s8)i*16),h=2166136261u; for(x=0;x<16;x++) h=(h^n->vram[(a+x)&0x1FFF])*16777619u;
    same[i]=!d->fresh&&h==d->tilehash[i]; v->tile_changed[i]=!same[i]; d->tilehash[i]=h; gb_tile(n,a,v->tile[i]); }
  /* the room from the original's block map (C100) and block table (C600), then what is really on the picture's map */
  v->bg_dx=d->world?0:n->scx&7; v->bg_dy=d->world?0:n->scy&7;
  if(!d->world){ int w=LW(0xD03F),hh=LW(0xD040),cx=v->cam_x>>11,cy=v->cam_y>>11; v->any_cell_changed=0;
    for(y=0;y<DL1_ROOM_CH;y++) for(x=0;x<DL1_ROOM_CW;x++){ u8 t=0,s=0,ch; int bx=x-(l->orgx>>3),by=y-(l->orgy>>3); if(bx>=0&&by>=0&&(bx>>1)<w&&(by>>1)<hh){ u8 m=n->wram[0x100+(by>>1)*w+(bx>>1)]; t=n->wram[0x600+m*4+(by&1)*2+(bx&1)]; s=n->wram[0xA00+m]; }
      if(v->lcd_on&&x>=cx&&x<cx+21&&y>=cy&&y<cy+17) t=n->vram[((n->lcdc&8)?0x1C00:0x1800)+(((n->scy>>3)+y-cy)&31)*32+(((n->scx>>3)+x-cx)&31)];
      ch=d->fresh||t!=d->cell[y][x]||!same[t]; v->cell_changed[y][x]=ch; v->any_cell_changed|=ch; v->cell[y][x]=t; v->solid[y][x]=s; d->cell[y][x]=t; }
    for(i=0;i<2;i++) for(x=0;x<DL1_SIDE_C;x++){ int bx=(i?DL1_ROOM_CW+x:x-DL1_SIDE_C)-(l->orgx>>3); v->side_there[i][x]=bx>=0&&(bx>>1)<w; for(y=0;y<DL1_ROOM_CH;y++){ int by=y-(l->orgy>>3); v->side[i][y][x]=v->side_there[i][x]&&by>=0&&(by>>1)<hh?n->wram[0x600+n->wram[0x100+(by>>1)*w+(bx>>1)]*4+(by&1)*2+(bx&1)]:0; } } }
  /* Kirby */
  v->kanim=(u8)kirby_anim(d,l); v->kstate=(u8)kirby_state(l,v->kanim); if(d->dance){ v->kstate=DL1_KS_DANCE; v->kanim=255; } else if(v->kstate==DL1_KS_DEAD) v->kanim=255; v->kfacing=LH(0xFF92)>>5&1; v->kinvincible=LW(0xD3F5); v->konground=LH(0xFF8D)>>6&1;
  v->kx=v->cam_x+(LW(0xD140)-8)*256+LW(0xD054); v->ky=v->cam_y+(LW(0xD150)-16)*256+LW(0xD056);
  v->kvx=d->moved?v->kx-d->lkx:0; v->kvy=d->moved?v->ky-d->lky:0; d->lkx=v->kx; d->lky=v->ky; d->moved=1;
  { int c=0,hw=3,hh=3; if(LH(0xFF8E)&0x98){ c=-4; hw=hh=5; } else if(LH(0xFF92)&0x10){ c=6; hw=2; hh=1; } v->kbox_x=v->kx; v->kbox_y=v->ky+c*256; v->kbox_hw=hw*256; v->kbox_hh=hh*256; }
  /* panel */
  v->health=LW(0xD086); v->health_max=LW(0xD087); v->lives=LW(0xD089); v->boss_health=LW(0xD093); v->boss_health_max=(u8)(d->bar_max?d->bar_max:6); v->boss_reeling=0; for(i=1;i<13;i++) if(LW(0xD160+i)==1&&(d->rec[i]==0x41C6||(d->boss&&(LW(0xD1B0+i)&0x80)&&d->gb.rom[((LW(0xD1E0+2*i)|LW(0xD1E1+2*i)<<8)&0x3FFF)+5]==9))) v->boss_reeling=1; v->boss_bar=LH(0xFF8F)>>7&1; v->score=(LW(0xD08B)|LW(0xD08C)<<8|(u32)LW(0xD08D)<<16)*10;
  /* sprites: the objects drew one after the other; the first ones are in front */
  v->taken=d->outside&&!d->world&&(LH(0xFF94)>>5&1); v->kshown=0; for(i=0;i<l->nown;i++) if(l->own_slot[i]==0&&(i+1<l->nown?l->own_at[i+1]>>2:40)>l->own_at[i]>>2) v->kshown=1;
  v->ngroup=0; for(i=l->nown-1;i>=0;i--){ int a=l->own_at[i]>>2,b=i+1<l->nown?l->own_at[i+1]>>2:40; if(b<a) b=40; if(d->outside&&l->own_slot[i]==0) continue; put_group(d,l,n,v,l->own_slot[i],a,b); }
  d->fresh=0;
}
int dl1_step(Dl1 *d,u8 buttons,Dl1View *v){
  GB *g=&d->gb; int i;
  d->nsfx=d->nmusic=0; d->latched=0; d->evout=0;
  if(d->world){ buttons&=(u8)~(GB_START|GB_SELECT); world_before(d); }
  if(d->outside){ s32 sx=d->ox>>8,sy=(d->oy>>8)-DL1_ARENA_Y; if(d->world){ sx-=(W(0xD051)-1)*16+(W(0xD053)&15); sy+=DL1_ARENA_Y-((W(0xD052)-1)*16+(W(0xD055)&15)); } buttons=0; if(d->world||!(g->hram[0x14]&0x20)){
    if(sx<8) sx=8; if(sx>152) sx=152; if(sy<8) sy=8; if(sy>112) sy=112;
    W(0xD05C)=(u8)sx; W(0xD05D)=(u8)(sy); W(0xD074)=W(0xD075)=W(0xD078)=W(0xD079)=0; } W(0xD086)=W(0xD087); }
  /* a beaten mid boss opens the way, and the original slides the picture on until Kirby is in its middle. The arena ends here: the original's own lock against sliding (FF90 bit 4, asked at 0x1062 and 0x110B) stays on */
  if(!d->world&&d->boss&&dl1_bosses[d->boss].mid&&d->fight==DL1_F_WON) g->hram[0x10]|=0x10;
  gb_frame(g,buttons); d->frame++; d->latched=0;
  if(g->vblank_seen){ u64 end; dl_copy(&d->next,g,sizeof(GB)); end=d->next.cycles+24000; while(d->next.pc!=0x1D56&&d->next.cycles<end) gb_step(&d->next); build(d,&d->next,v); }
  else { v->lcd_on=0; v->any_cell_changed=0; }
  v->cost=d->outside&&!d->world&&W(0xD086)<W(0xD087)?W(0xD087)-W(0xD086):0;
  /* events, state of the fight */
  if(d->latched||!v->lcd_on){ const Dl1Latch *l=&d->shown; u8 gr=LH(0xFF8D)>>6&1,mo=LH(0xFF8E)>>3&1,in=LH(0xFF8E)>>4&1;
    for(i=0;i<16;i++) if(d->newobj[i]) switch(kind_of(d,l,i)){ case DL1_K_APPLE: d->ev|=DL1_E_APPLE; break; case DL1_K_GUST: d->ev|=DL1_E_GUST; break; case DL1_K_STAR: d->ev|=DL1_E_STAR; break; case DL1_K_AIR: d->ev|=DL1_E_AIR; break; case DL1_K_FIRE: d->ev|=DL1_E_FIRE; break; case DL1_K_BOMB: d->ev|=DL1_E_BOMB; break; }
    for(i=0;i<2;i++){ u8 b=LW(0xD16D+i)==1&&kind_of(d,l,13+i)==DL1_K_BLAST; if(b&&!d->last_blast[i]) d->ev|=DL1_E_BLAST; d->last_blast[i]=b; }
    { u8 b=(LH(0xFF94)&0x20)&&(LW(0xD3BF)&9); if(b&&!d->last_shout) d->ev|=DL1_E_SHOUT; d->last_shout=b; i=power_of(l->w,l->h); if(i!=d->last_power&&i>=0) d->ev|=DL1_E_POWER; d->last_power=i; }
    if(gr&&!d->last_ground) d->ev|=DL1_E_LAND; if(mo&&!d->last_mouth) d->ev|=DL1_E_SWALLOWED; if(in&&!d->last_inh) d->ev|=DL1_E_INHALE; d->last_ground=gr; d->last_mouth=mo; d->last_inh=in;
    if(d->ev&DL1_E_BOSS_DEAD) d->fight=DL1_F_WON;
    if(d->fight==DL1_F_INTRO&&!d->boss&&LW(0xD3CD)==1&&boss_slot(g)) d->fight=DL1_F_RUN;
    if(!d->world){ int bar=LW(0xD093); if(bar!=d->bar_last){ d->bar_last=bar; d->bar_still=0; } else d->bar_still++; if(bar>d->bar_max&&d->fight<DL1_F_RUN) d->bar_max=bar;
      if(d->boss&&d->fight==DL1_F_INTRO&&bar&&d->bar_still>14&&boss_slot(g)) d->fight=DL1_F_RUN;
      if(d->boss&&d->fight==DL1_F_RUN&&!bar){ d->fight=DL1_F_WON; d->ev|=DL1_E_BOSS_DEAD; } }
    if(d->fight<DL1_F_WON&&W(0xD086)==0&&(d->world||W(0xD03E)==dl1_bosses[d->boss].room)){ d->fight=DL1_F_LOST; d->ev|=DL1_E_KIRBY_DEAD; }
    d->evout=d->ev; d->ev=0; for(i=0;i<16;i++) d->newobj[i]=0; }
  {if(d->over){ if(d->fight==DL1_F_WON) d->fight=DL1_F_WON_OVER; if(d->fight==DL1_F_LOST) d->fight=DL1_F_LOST_OVER; } }
  if(d->fight==DL1_F_WON&&d->boss&&++d->won_for>(dl1_bosses[d->boss].mid?150:1500)) d->fight=DL1_F_WON_OVER;      /* after a mid boss the original simply goes on */
  if(d->world) world_after(d);
  v->frame=d->frame; v->events=d->evout; v->fight=d->fight; v->nsfx=d->nsfx; v->nmusic=d->nmusic; for(i=0;i<4;i++){ v->sfx[i]=d->sfx[i]; v->music[i]=d->music[i]; }
  v->power=power_of(d->shown.w,d->shown.h); v->power_left=power_left_of(d->shown.w,d->shown.h);
  return d->fight;
}
int dl1_give(Dl1 *d,int power){ GB *g=&d->gb; int s; if(power<0||power>=DL1_POWERS||!d->ok||d->outside||d->give||d->item||!W(0xD086)||(HR(0xFF94)&0x24)||!(g->lcdc&0x80)) return 0;
  if(d->fight!=DL1_F_RUN||(!d->world&&dl1_bosses[d->boss].flying&&power==DL1_P_CURRY)) return 0;
  for(s=1;s<13&&W(0xD160+s);s++) {} if(s==13) return 0; d->give=power+1; d->give_wait=0; return 1; }
int dl1_power(const Dl1 *d){ return power_of(d->gb.wram+0x1000,d->gb.hram); }
int dl1_power_left(const Dl1 *d){ return power_left_of(d->gb.wram+0x1000,d->gb.hram); }
void dl1_place(const Dl1 *d,s32 *x,s32 *y){ const GB *g=&d->gb; *x=W(0xD05C)*256; *y=(W(0xD05D)+DL1_ARENA_Y)*256; }
void dl1_outside(Dl1 *d,int on,s32 x,s32 y){ d->outside=on; d->ox=x; d->oy=y; }
int dl1_hit_boss(Dl1 *d,int power){ if(power<1||d->fight!=DL1_F_RUN||!boss_slot(&d->gb)) return 0; d->hits=power; return 1; }
int dl1_hit_slot(Dl1 *d,int slot,int power){ if(!dl1_hit_boss(d,power)) return 0; d->hit_at=slot; return 1; }
int dl1_take(Dl1 *d,int slot,int how){ if(slot<1||slot>14||!d->gb.wram[0x1160+slot]) return 0; d->take[slot]=(u8)(how?2:1); return 1; }
int dl1_hazards(const Dl1 *d,Dl1Hazard *h,int max){
  const Dl1Latch *l=&d->shown; const GB *g=&d->gb; int s,k=0; 
  for(s=1;s<13&&k<max;s++){ const u8 *p; int kind; if(!LW(0xD160+s)||(LW(0xD1A0+s)&0x81)!=0x80||(LW(0xD190+s)&0x44)) continue; p=g->rom+((LW(0xD1E0+2*s)|LW(0xD1E1+2*s)<<8)&0x3FFF); if(!p[3]) continue;
    kind=kind_of(d,l,s); h[k].kind=(u8)kind; h[k].bursts=(p[5]&9)==1&&p[4]==1; h[k].hittable=(p[5]&0x11)==1; h[k].slot=(u8)s; h[k].damage=p[3]; h[k].inhalable=p[5]>>1&1; h[k].hw=p[1]*256; h[k].hh=p[2]*256;
    if(LW(0xD190+s)&1){ h[k].x=(s32)(LW(0xD0A0+3*s)|LW(0xD0A1+3*s)<<8|(s32)(s8)LW(0xD0A2+3*s)*65536)+(l->orgx-8)*256; h[k].y=(s32)(LW(0xD0D0+3*s)|LW(0xD0D1+3*s)<<8|(s32)(s8)LW(0xD0D2+3*s)*65536)+(l->orgy-16)*256; }
    else { h[k].x=(l->orgx+(LW(0xD051)-1)*16+(LW(0xD053)&15)+LW(0xD140+s)-8)*256; h[k].y=(l->orgy+(LW(0xD052)-1)*16+(LW(0xD055)&15)+LW(0xD150+s)-16)*256; }
    k++; }
  return k;
}
