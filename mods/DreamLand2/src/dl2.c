/* dl2.c - see dl2.h. Include after (or together with) gb.c. Every number below is an address or value of the original program
   (USA/Europe, CRC32 8DC07C35), found by reading the player's own ROM; what each means is written down in notes/dl2_map.md. */
#include "dl2.h"
#define W(a) (g->wram[(a)&0x1FFF])
#define S(a) (g->sram[(a)&0x1FFF])
#define HR(a) (g->hram[(a)&0x7F])

const Dl2Boss dl2_bosses[DL2_BOSSES]={
  {"Whispy Woods",0,0,0,0,9,0x00,0x50E8,{0x0C},60,6},
  {"Nruff & Nelly",0,0,0,1,9,0x0C,0x50ED,{0x32},60,6},
  {"Sweet Stuff",0,1,1,2,9,0x19,0x50F2,{0xCC},60,6},
  {"Ice Dragon",0,0,0,3,9,0x29,0x50F7,{0xD4},60,6},
  {"Mr. Shine & Mr. Bright",0,0,0,4,9,0x3D,0x50FC,{0xD1,0xD2},80,8},
  {"Kracko",0,0,0,5,9,0x5C,0x5101,{0xCA},115,12},
  {"King Dedede",0,0,0,6,9,0x81,0x4E1B,{0xD6},120,12},
  {"Dark Matter",0,1,2,6,9,0xA8,0x50E4,{0xD8},240,24},
  {"Efreeti",1,0,1,0,1,0x06,0x48A2,{0x26},30,3},
  {"Jumper Shoot",1,0,0,1,2,0x15,0x4944,{0x26},30,3},
  {"Master Green",1,0,0,2,1,0x1F,0x49BC,{0x26},30,3},
  {"Blocky",1,0,0,3,0,0x2D,0x4A72,{0x26},30,3},
  {"Mr. Frosty",1,0,0,3,2,0x35,0x4AB0,{0x26},30,3},
  {"Waiu",1,0,0,4,1,0x44,0x4B63,{0x26},30,3},
  {"Captain Stitch",1,0,0,4,3,0x50,0x4BCC,{0x26},30,3}};

static void dl_zero(void *p,u32 n){ volatile u8 *b=(volatile u8*)p; while(n--) *b++=0; }
static void dl_copy(void *d,const void *s,u32 n){ u64 *a=(u64*)d; const u64 *b=(const u64*)s; u32 i; for(i=0;i<n/8;i++) a[i]=b[i]; for(i=n&~7u;i<n;i++) ((u8*)d)[i]=((const u8*)s)[i]; }
static u32 dl_crc(const u8 *p,u32 n){ u32 c=~0u; while(n--){ int k; c^=*p++; for(k=0;k<8;k++) c=c>>1^(0xEDB88320u&(0u-(c&1))); } return ~c; }
/* pages A0..B2 <-> slots */
static int slot_of_page(int p){ p-=0xA0; if(p<0||p>18) return -1; return p==0?0:p>=8?p-7:p+11; }
static int page_of_slot(int s){ return 0xA0+(s==0?0:s<12?s+7:s-11); }
static int is_boss(const Dl2 *d,u8 id){ int i; for(i=0;i<4;i++) if(id&&dl2_bosses[d->boss].obj[i]==id) return 1; return 0; }
static int boss_page(const Dl2 *d,const GB *g,int from){ int p; for(p=from;p<0xB3;p++) if(S(p<<8)!=0xFF&&is_boss(d,S(p<<8))&&S((p<<8)+0x4C)) return p; return 0; }

/* how often the original has to beat somebody in this fight: the two of Shine & Bright, the two forms of Kracko and of Dark Matter */
static int forms(int b){ return b==DL2_SHINE||b==DL2_KRACKO||b==DL2_DARK?2:1; }
/* one of the original's hit routines is entered for the object page g->r[2] */
static const u16 kWatch[]={0x0496,0x04AE,0x051C,0x0177,0x07F7,0x0BBA,0x2588,0x2753,0x2820,0x2829,0x2836,0x27D7,0x1200,0x4299,0x4232,0x73A8,0x6153};
static int world_pc(Dl2 *d,GB *g,u16 pc);
static void on_pc(GB *g,u16 pc,void *user){
  Dl2 *d=(Dl2*)user; int i,s;
  if(pc==0x0177){ if(W(0xDA0F)){ d->shown=d->pend; d->latched=1; } return; }                 /* VBlank: the finished picture's sprites and scroll go out */
  if(g!=&d->gb) return;                              /* the scratch machine only shows */
  if(d->world&&world_pc(d,g,pc)) return;
  switch(pc){
  case 0x0496: d->cur.nown=0; for(i=0;i<DL2_SLOTS;i++) d->cur.a[i][0x6F]=0; return;            /* a new list of sprites begins; [6F]: 1 = he can be touched (his page was asked in 2588) */
  case 0x051C: s=slot_of_page(HR(0xFF9A)); if(d->cur.nown<48){ i=d->cur.nown++; d->cur.own_slot[i]=(u8)(s<0?DL2_SLOTS:s); d->cur.own_at[i]=W(0xDA09); } return;
  case 0x04AE: for(s=0;s<DL2_SLOTS;s++){ u8 t=d->cur.a[s][0x6F],t1=d->cur.a[s][0x6E]; dl_copy(d->cur.a[s],g->sram+((page_of_slot(s)<<8)&0x1FFF),0x6E); d->cur.a[s][0x6F]=t; d->cur.a[s][0x6E]=t1; }
    dl_copy(d->cur.w,g->wram+0x1A00,0x200); dl_copy(d->cur.h,g->hram,0x80); d->pend=d->cur; return;
  case 0x07F7: s=slot_of_page(g->r[4]); if(s>=0){ d->serial[s]++; d->newobj[s]=1; } return;
  case 0x2588: /* is Kirby or one of his shots at object D? */
    s=slot_of_page(HR(0xFF9A)); if(s<1) return; { u16 r=(u16)(W(0xDD29)|W(0xDD2A)<<8); d->cur.a[s][0x6F]=1; d->cur.a[s][0x6E]=gb_peek(g,(u16)(r+1)); d->cur.a[s][0x70]=gb_peek(g,r);
      if(d->outside||d->hits||d->take[s]){ int boss=is_boss(d,S(HR(0xFF9A)<<8)),n=0;
        if(boss&&d->hits&&(!d->hit_at||d->hit_at==s)&&!(S((HR(0xFF9A)<<8)+0x60)&0x90)){ n=d->hits; d->hits=0; d->hit_at=0; }
        else if(d->take[s]==2&&(!boss||!d->life[s])){ n=255; d->take[s]=0; }
        else if(d->take[s]==1){ d->take[s]=0; d->eaten=(u8)HR(0xFF9A); g->pc=0x2611; return; }      /* as when the original's own breath has it: its own script for that, and off into the mouth */
        if(n){ g->r[0]=(u8)(n>255?255:n); W(0xDD2B)=S(0xA004)<S((HR(0xFF9A)<<8)+4)?0:0xFF; g->pc=0x2696; } } } return;
  case 0x73A8: if(d->outside&&g->bank1==8) g->pc=0x73CA; return;                               /* nor does the edge of the picture kill him */
  case 0x6153: if(d->outside&&g->bank1==0x1D){ d->grab=6; g->pc=0x6177; } return;             /* King Dedede's grab has reached Kirby (bank 29): with the Kirby from outside the grab ends here (6177 frees it) and dl2_hazards tells of it, but he does not take hold: he would wait for ever for the throw to end, and cannot be hit while he holds him */
  case 0x2753: if(d->outside) g->pc=0x279A; return;                                             /* no touching the Kirby who is not there */
  case 0x2820: s=slot_of_page(HR(0xFF9A)); if(s>0&&is_boss(d,S(HR(0xFF9A)<<8))){ d->ev|=DL2_E_BOSS_HURT; d->reel=20; } return;
  case 0x2829: case 0x2836: s=slot_of_page(HR(0xFF9A)); if(s>0&&d->life[s]&&is_boss(d,S(HR(0xFF9A)<<8))){ d->life[s]=0; d->ev|=DL2_E_BOSS_HURT; if(++d->kills>=forms(d->boss)) d->ev|=DL2_E_BOSS_DEAD; else d->ev|=DL2_E_PHASE; } return;
  case 0x27D7: d->ev|=DL2_E_KIRBY_HURT; d->hurtt=31; return;
  case 0x1200: if(W(0xDA0F)||1){ if(S(0xA082)&&!d->over) d->over=S(0xA082); d->booting=0; } return;
  case 0x4299: if(g->bank1==0x1E&&d->mute){ g->pc=0x165B; return; } if(g->bank1==0x1E&&d->nsfx<8) d->sfx[d->nsfx++]=g->r[3]; return;
  case 0x4232: if(g->bank1==0x1F&&d->nmusic<4) d->music[d->nmusic++]=g->r[3]; return;
  }
}
static int run_to(Dl2 *d,int bank,u16 pc,int btn,int frames){      /* until the program stands before bank:pc */
  GB *g=&d->gb; u32 end=g->frame+(u32)frames; joy_set(g,g->joyp,(u8)btn);
  while(g->frame<end){ g->vblank_seen=0;
    while(!g->vblank_seen){ if(g->pc==pc&&(pc<0x4000||g->bank1==bank)) return 1; gb_step(g); if(!(g->lcdc&0x80)&&g->frame_cyc>=GB_CYC_FRAME) break; }
    if(!g->vblank_seen) g->frame_cyc-=GB_CYC_FRAME; else g->frame_cyc=0; apu_run(g); g->ar=g->aw; g->frame++; }
  return 0; }
/* power on, title, file choice, everything of a new game */
static int boot(Dl2 *d,const u8 *rom,u32 size){
  GB *g=&d->gb; int i;
  dl_zero(d,sizeof *d); if(size!=524288||dl_crc(rom,size)!=0x8DC07C35u) return 0;
  for(i=0;i<(int)(sizeof kWatch/2);i++) d->watch[kWatch[i]>>3]|=(u8)(1<<(kWatch[i]&7));
  gb_init(g,rom,size); g->watch=d->watch; g->watch_fn=on_pc; g->watch_user=d; d->booting=1;
  /* START through title and file choice, until the game is about to begin with file 1 (8:40AB) */
  for(i=0;i<1500&&!run_to(d,8,0x40AB,(i&8)?0:GB_START,1);i++) {} if(i==1500) return 0;
  return run_to(d,8,0x40AE,0,600); }                 /* 449B: everything of a new game */
int dl2_start_with(Dl2 *d,const u8 *rom,u32 size,int boss,int power,int friend_){
  GB *g=&d->gb; const Dl2Boss *b; if(boss<0||boss>=DL2_BOSSES) return 0; b=&dl2_bosses[boss]; if(!boot(d,rom,size)) return 0; d->boss=boss;
  if(power>=0&&power<DL2_POWERS){ S(0xA05B)=(u8)power; S(0xA051)=power==DL2_P_PARASOL?4:2; }      /* A051: his form, as the original sets it from the ability (its table 8:6D3B) */
  if(friend_>0&&friend_<DL2_FRIENDS){ S(0xA071)=(u8)friend_; S(0xA051)=(u8)(friend_+4); }       /* the values its own demonstrations use (8:446A) */
  g->pc=0x40E8;                                      /* not the picture of the level: panel, Kirby's pictures, then the room */
  if(!run_to(d,8,0x4107,0,600)) return 0;
  W(0xDB60)=b->world; W(0xDB61)=b->stage; g->r[4]=(u8)(b->at>>8); g->r[5]=(u8)b->at;
  if(!run_to(d,0,0x1200,0,900)||W(0xDB57)!=b->room) return 0;
  gb_audio(g,0,GB_ABUF); dl_copy(&d->ready,g,sizeof(GB)); d->ok=1; return dl2_retry(d); }
int dl2_start_boss(Dl2 *d,const u8 *rom,u32 size,int boss,int extra){ (void)extra; return dl2_start_with(d,rom,size,boss,DL2_P_NONE,DL2_A_NONE); }
int dl2_retry(Dl2 *d){ GB *g=&d->gb; int i; if(!d->ok) return 0; dl_copy(g,&d->ready,sizeof(GB)); W(0xDA30)^=(u8)d->seed; W(0xDA31)^=(u8)(d->seed>>8);
  d->fight=DL2_F_INTRO; d->over=0; d->fresh=1; d->moved=0; d->hits=d->hit_at=0; d->grab=0; d->hurtt=0; d->last_power=(s8)S(0xA05B); d->ev=0; d->nsfx=d->nmusic=0; d->reel=d->won_for=d->bar_max=d->dead_mask=0; d->kills=0;
  for(i=0;i<DL2_SLOTS;i++){ d->life[i]=0; d->take[i]=0; d->newobj[i]=0; d->serial[i]++; } d->last_health=12; d->last_boss=0; d->last_state=0; d->last_ground=1; d->last_mouth=0; return 1; }
int dl2_audio(Dl2 *d,s16 *out,int max){ return gb_audio(&d->gb,out,max); }

/* ------------------------------------------------ the View */
/* how far his feet are below his place: 7 pixels, with Rick, Kine and Coo 11, 9 and 13 (measured); on the way up to one still 7 */
static int under_of(int friend_,int state){ static const u8 kUnder[4]={7,11,9,13}; return friend_<DL2_FRIENDS&&state!=0x0F?kUnder[friend_]:7; }
#define FULL_FORM(f,p) ((f)==1||((f)==3&&(p)==0xFF)||((f)>=9&&(f)<=0x0B))      /* 9 to B: the same with each of the friends */
#define LA(s,o) (l->a[s][o])
#define LWR(x) (l->w[(x)-0xDA00])
#define L16(s,o) ((s16)(LA(s,o)|LA(s,(o)+1)<<8))
static int kind_of(const Dl2 *d,const Dl2Latch *l,int s){
  u8 id=LA(s,0);
  if(s==0) return DL2_K_KIRBY; if(s==12) return DL2_K_FRIEND;
  if(s>=13&&s<16) return DL2_K_FX;
  if(s>=16){ u8 k=LA(s,0x5A); return k==0?DL2_K_AIR:k==1||k==2||k==6||k==0x1C /* what Kine spits */?DL2_K_STAR:DL2_K_POWER; }
  if(is_boss(d,id)) return DL2_K_BOSS;
  if(id==0x9E||id==0x9F||id==0xA0) return DL2_K_SPARKLE; if(id==0x01) return DL2_K_FX; if(id==0x1E||id==0x11||id==0x22) return DL2_K_ITEM;
  if(LA(s,0x6F)) return !(LA(s,0x60)&8)?DL2_K_APPLE:LA(s,0x6E)&15?DL2_K_GUST:DL2_K_FX;
  return DL2_K_FX; }
static void place(const Dl2Latch *l,int s,s32 *x,s32 *y){      /* the object's middle, in the picture's places: 09/0A and 0B/0C are its place on the picture (0E2C), 03 and 06 the parts of a pixel */
  *x=L16(s,0x09)*256+LA(s,3); *y=(L16(s,0x0B)+DL2_ARENA_Y)*256+LA(s,6); }
static void world_place(const Dl2 *d,const Dl2Latch *l,int s,s32 *x,s32 *y){ if(s<DL2_SLOTS){ *x=(L16(s,4)+d->orgx)*256+LA(s,3); *y=(L16(s,7)+d->orgy)*256+LA(s,6); } else { *x=((s16)(LWR(0xDB51)|LWR(0xDB52)<<8)+d->orgx)*256; *y=((s16)(LWR(0xDB53)|LWR(0xDB54)<<8)+d->orgy)*256; } }
static void put_group(Dl2 *d,const Dl2Latch *l,const GB *n,Dl2View *v,int s){
  Dl2Group *q; int i,k,t,x,y,ax,ay,h=2; u32 hs=2166136261u; if(v->ngroup>=DL2_MAXGROUP) return; q=&v->group[v->ngroup]; q->ncell=0; h=(n->lcdc&4)?2:1;
  if(s<DL2_SLOTS) place(l,s,&q->x,&q->y); else { q->x=0; q->y=DL2_ARENA_Y*256; }
  ax=q->x>>8; ay=(q->y>>8)-DL2_ARENA_Y; if(d->world) world_place(d,l,s,&q->x,&q->y); q->minx=q->miny=127; q->maxx=q->maxy=-128;
  for(k=0;k<l->nown;k++) if(l->own_slot[k]==s){ int a=l->own_at[k]>>2,b=k+1<l->nown?l->own_at[k+1]>>2:40; 
    for(i=a;i<b&&i<40;i++) for(t=0;t<h;t++){ const u8 *o=&n->oam[i*4]; Dl2Cell *c; u8 raw[64]; int tile; if(o[0]==0||o[0]>=160||q->ncell>=DL2_MAXCELL) continue;
      if(k+1==l->nown&&i*4>=LWR(0xDA09)) continue;                                              /* the last one's end */
      c=&q->cell[q->ncell]; tile=h==2?(o[2]&0xFE)|((o[3]&0x40)?1-t:t):o[2]; gb_tile(n,(u32)tile*16,raw);
      c->dx=(s16)(o[1]-8-ax); c->dy=(s16)(o[0]-16+8*t-ay); c->pal=o[3]>>4&1; c->behind=o[3]>>7; c->oam=(u8)i; c->tile=(u8)tile;
      for(y=0;y<8;y++) for(x=0;x<8;x++){ u8 p=raw[((o[3]&0x40)?7-y:y)*8+((o[3]&0x20)?7-x:x)]; c->px[y*8+x]=p; if(p){ int X=c->dx+x,Y=c->dy+y; if(X<q->minx)q->minx=(s16)X; if(Y<q->miny)q->miny=(s16)Y; if(X>=q->maxx)q->maxx=(s16)(X+1); if(Y>=q->maxy)q->maxy=(s16)(Y+1); } }
      hs=(hs^(u8)c->dx)*16777619u; hs=(hs^(u8)c->dy)*16777619u; for(x=0;x<64;x++) hs=(hs^c->px[x])*16777619u; q->ncell++; } }
  if(!q->ncell) return;
  q->slot=(u8)s; q->hash=hs; q->pal=q->cell[0].pal;
  if(s<DL2_SLOTS){ q->kind=(u8)kind_of(d,l,s); q->serial=d->serial[s]; q->pic=(u16)(LA(s,0)<<8|LA(s,0x15)); q->vx=L16(s,0x0D); q->vy=L16(s,0x0F); q->facing=LA(s,0x45)>>7; }
  else { q->kind=DL2_K_OTHER; q->serial=0; q->pic=0; q->vx=q->vy=0; q->facing=0; }
  if(s==0){ q->vx=v->kvx; q->vy=v->kvy; } v->ngroup++; }
#include "dl2_ground.c"
static int kirby_state(const Dl2 *d,const Dl2Latch *l){ int full=d->world?FULL_FORM(LA(0,0x51),LA(0,0x5B)):LA(0,0x57)!=0;      /* his form: 1 = something in his mouth; 3 also while he flies as a flame */
  if(LA(0,0x4C)==0) return DL2_KS_DEAD;
  switch(LA(0,0x50)){ case 0: return full?DL2_KS_FULL:DL2_KS_STAND; case 1: return full?DL2_KS_FULL:DL2_KS_WALK; case 4: return DL2_KS_JUMP; case 5: return DL2_KS_FALL; case 6: return DL2_KS_DUCK; case 9: return DL2_KS_POWER; case 0x0A: return DL2_KS_INHALE; case 0x0D: return DL2_KS_EXHALE; }
  return DL2_KS_OTHER; }
/* what a block of the original's map is for him: the low three bits of its number (C900) */
static u8 block_at(const GB *n,int bx,int by){ int w=n->wram[0x1B3D],h=n->wram[0x1B3E]; u8 id; if(bx<0||by<0||bx>=w*16||by>=h*16) return 0;
  id=n->sram[((0xB3+(by>>4)*w+(bx>>4))<<8|(by&15)<<4|(bx&15))&0x1FFF]; id=n->wram[0x0900+id]; if(id>=0xF0) return 0;      /* FD, FE: the corners of the way the picture can go */
  switch(id&7){ case 0: return id&0x80?6:0; case 2: return 1; case 1: case 3: return 2; } return 3; }
static void build(Dl2 *d,const GB *n,Dl2View *v){
  const Dl2Latch *l=&d->shown; int i,x,y; u8 same[256],scx=n->scx,scy=n->scy; s32 rx,ry;
  v->lcd_on=n->lcdc>>7; for(i=0;i<4;i++){ v->bgp[i]=n->bgp>>(2*i)&3; v->obp[0][i]=n->obp0>>(2*i)&3; v->obp[1][i]=n->obp1>>(2*i)&3; }
  v->cam_x=0; v->cam_y=DL2_ARENA_Y*256; v->any_cell_changed=0;
  rx=(s16)(LWR(0xDB51)|LWR(0xDB52)<<8); ry=(s16)(LWR(0xDB53)|LWR(0xDB54)<<8); v->cam_dx=d->moved?rx-d->lcx:0; v->cam_dy=d->moved?ry-d->lcy:0; d->lcx=rx; d->lcy=ry; v->room_x=rx; v->room_y=ry;
  v->room_x0=(s16)(LWR(0xDB45)|LWR(0xDB46)<<8); v->room_y0=(s16)(LWR(0xDB47)|LWR(0xDB48)<<8); v->room_w=(s16)((LWR(0xDB49)|LWR(0xDB4A)<<8)-v->room_x0); v->room_h=(s16)((LWR(0xDB4B)|LWR(0xDB4C)<<8)-v->room_y0);
  v->shake_x=(s16)(s8)(scx-(u8)rx); v->shake_y=(s16)(s8)(scy-(u8)ry);
  if(!d->world) for(i=0;i<256;i++){ u32 a=(n->lcdc&0x10)?(u32)i*16:0x1000u+(u32)((s8)i*16),h=2166136261u; for(x=0;x<16;x++) h=(h^n->vram[(a+x)&0x1FFF])*16777619u;
    same[i]=!d->fresh&&h==d->tilehash[i]; v->tile_changed[i]=!same[i]; d->tilehash[i]=h; gb_tile(n,a,v->tile[i]); }
  v->bg_dx=scx&7; v->bg_dy=scy&7;
  if(!d->world) for(y=0;y<DL2_ROOM_CH;y++) for(x=0;x<DL2_ROOM_CW;x++){ u8 t=0,s=0,ch; int py=y-DL2_ARENA_Y/8;
    if(py>=0&&v->lcd_on){ t=n->vram[((n->lcdc&8)?0x1C00:0x1800)+(((scy>>3)+py)&31)*32+(((scx>>3)+x)&31)]; s=block_at(n,(((rx+v->shake_x)>>3)+x)>>1,(((ry+v->shake_y)>>3)+py)>>1); }
    ch=d->fresh||t!=d->cell[y][x]||!same[t]; v->cell_changed[y][x]=ch; v->any_cell_changed|=ch; v->cell[y][x]=t; v->solid[y][x]=s; d->cell[y][x]=t; }
  /* Kirby */
  v->kanim=LA(0,0x50); v->kfacing=LA(0,0x45)>>7; v->kinvincible=LA(0,0x54); v->konground=LA(0,0x4D)&1; v->kwater=0; v->kstate=(u8)kirby_state(d,l); if(d->hurtt>0&&v->kstate!=DL2_KS_DEAD) v->kstate=DL2_KS_HURT;
  if(d->world){ world_place(d,l,0,&v->kx,&v->ky); v->ky+=(under_of(n->sram[0x71],LA(0,0x50))-7)*256; v->kvx=d->moved?v->kx-d->lkx:0; v->kvy=d->moved?v->ky-d->lky:0; v->konground=LA(0,0x4D)!=0&&!LA(0,0x0F)&&!LA(0,0x10); v->kwater=d->solid?ground(d,v->kx>>12,v->ky>>12)->water:0; }
  else { place(l,0,&v->kx,&v->ky); v->kvx=d->moved?v->kx-d->lkx+v->cam_dx*256:0; v->kvy=d->moved?v->ky-d->lky+v->cam_dy*256:0; v->kwater=block_at(n,((v->kx>>8)+rx)>>4,((v->ky>>8)-DL2_ARENA_Y+ry)>>4)==6; } d->lkx=v->kx; d->lky=v->ky; d->moved=1;
  v->kbox_hw=l->h[0x20]*256; v->kbox_hh=l->h[0x21]*256; v->kbox_x=v->kx; v->kbox_y=v->ky;
  /* panel */
  v->friend_=0; { const GB *g=n; v->friend_=S(0xA071); v->health=v->friend_?S(0xA072)*2:S(0xA04C); v->health_max=12; v->lives=S(0xA084); v->boss_bar=W(0xDEDF)&1; v->power=(s8)S(0xA05B);
    v->score=0; for(i=0;i<3;i++) v->score=v->score*100+(W(0xDEDB+i)>>4)*10+(W(0xDEDB+i)&15); v->score*=10; }
  v->boss_part[0]=v->boss_part[1]=0; for(i=0,x=0;i<12&&x<2;i++) if(i&&is_boss(d,LA(i,0))) v->boss_part[x++]=LA(i,0x4C); for(i=1,x=0;i<12&&x<2;i++) if(is_boss(d,LA(i,0))){ if(!d->life[i]) v->boss_part[x]=0; x++; } v->boss_health=(u8)(v->boss_part[0]+v->boss_part[1]);
  if(d->kills<1) v->boss_health=(u8)(v->boss_health+(d->boss==DL2_KRACKO?80:d->boss==DL2_DARK?120:0)); else if(d->kills>=forms(d->boss)) v->boss_health=0; v->boss_health_max=dl2_bosses[d->boss].bars; v->boss_reeling=d->reel>0;
  v->power_left=0; v->taken=0; v->cost=0;
  /* sprites: what is drawn first is in front */
  { u8 done[DL2_SLOTS+1]; int ord[DL2_SLOTS+1],no=0; for(i=0;i<=DL2_SLOTS;i++) done[i]=0; for(i=0;i<l->nown;i++) if(!done[l->own_slot[i]]){ done[l->own_slot[i]]=1; ord[no++]=l->own_slot[i]; }
    v->kshown=done[0]; v->ngroup=0; for(i=no-1;i>=0;i--){ if(d->outside&&(ord[i]==0||(ord[i]>=12&&ord[i]<16))) continue; if(d->world&&ord[i]&&ord[i]<12&&offer_page(d,page_of_slot(ord[i]))>=0) continue; put_group(d,l,n,v,ord[i]); } }
  d->fresh=0; }
int dl2_step(Dl2 *d,u8 buttons,Dl2View *v){
  GB *g=&d->gb; int i; d->nsfx=d->nmusic=0; d->latched=0; d->evout=0; buttons&=(u8)~(d->world?GB_START:GB_START|GB_SELECT); if(d->world) world_before(d);
  if(d->outside){ s32 cx=(s16)(W(0xDB51)|W(0xDB52)<<8),sx=(d->ox>>8)+(s16)(W(0xDB51)|W(0xDB52)<<8),sy=(d->oy>>8)-DL2_ARENA_Y-7+(s16)(W(0xDB53)|W(0xDB54)<<8); buttons=0; S(0xA055)=S(0xA057)=S(0xA059)=0; if(sx<cx+8) sx=cx+8; if(sx>cx+152) sx=cx+152; if(sy<16) sy=16;
    S(0xA004)=(u8)sx; S(0xA005)=(u8)(sx>>8); S(0xA007)=(u8)sy; S(0xA008)=(u8)(sy>>8); for(i=0x0D;i<=0x12;i++) S(0xA000+i)=0; S(0xA04C)=12; }
  gb_frame(g,buttons); d->frame++; if(d->world) world_after(d); if(d->reel) d->reel--; if(d->hurtt) d->hurtt--; if(d->hits&&++d->hit_age>2) d->hits=0; if(d->grab) d->grab--;
  if(g->vblank_seen){ u64 end; d->latched=0; dl_copy(&d->next,g,sizeof(GB)); end=d->next.cycles+60000; while(d->next.pc!=0x0281&&d->next.cycles<end) gb_step(&d->next); if(d->latched||d->fresh) build(d,&d->next,v); }
  else { v->lcd_on=0; v->any_cell_changed=0; }
  { const Dl2Latch *l=&d->shown; u8 gr=LA(0,0x4D)&1; int gone=1; (void)l;
    for(i=1;i<12;i++){ int p=page_of_slot(i)<<8,mine=S(p)!=0xFF&&is_boss(d,S(p)); if(mine) gone=0; if(!mine) d->life[i]=0; else if(S(p+0x4C)>=30) d->life[i]=1; }
    if(d->fight==DL2_F_INTRO&&W(0xCD00)==W(0xCD09)&&W(0xCD01)==W(0xCD0A)&&W(0xCD02)==W(0xCD0B)) /* the room has come up out of the white */ for(i=1;i<12;i++) if(d->life[i]&&d->cur.a[i][0x6F]) d->fight=DL2_F_RUN;
    if(d->fight==DL2_F_RUN&&d->kills>=forms(d->boss)){ d->fight=DL2_F_WON; d->won_for=0; }
    if(d->fight==DL2_F_WON){ int drop=0; d->won_for++; for(i=1;i<12;i++) if(S(page_of_slot(i)<<8)==0xA0) drop=1;      /* A0: the way out, after the Rainbow Drop or the star has been taken and the tune is through */
      if(dl2_bosses[d->boss].mid?(gone&&d->won_for>150&&(d->outside||(S(0xA051)!=1&&!(S(0xA051)>=9&&S(0xA051)<=0x0B)&&!(S(0xA050)==9&&S(0xA057)&0x80))))||d->won_for>1200:drop||d->won_for>2400) d->fight=DL2_F_WON_OVER; }
    if(gr&&!d->last_ground) d->ev|=DL2_E_LAND; d->last_ground=gr;
    if(d->fight<DL2_F_WON&&(d->over==2||(!d->outside&&S(0xA04C)==0))){ d->fight=DL2_F_LOST; d->ev|=DL2_E_KIRBY_DEAD; }
    if(d->fight>=DL2_F_WON) d->ev&=~(u32)(DL2_E_BOSS_HURT|DL2_E_PHASE); if(d->last_power!=(s8)S(0xA05B)) d->ev|=DL2_E_POWER; d->last_power=(s8)S(0xA05B);
    d->evout=d->ev; d->ev=0; for(i=0;i<DL2_SLOTS;i++) d->newobj[i]=0; }
  if(d->over){ if(d->fight==DL2_F_WON) d->fight=DL2_F_WON_OVER; if(d->fight==DL2_F_LOST) d->fight=DL2_F_LOST_OVER; }
  v->frame=d->frame; v->events=d->evout; v->fight=d->fight; v->nsfx=d->nsfx; v->nmusic=d->nmusic; for(i=0;i<8;i++) v->sfx[i]=d->sfx[i]; for(i=0;i<4;i++) v->music[i]=d->music[i];
  return d->fight; }
int dl2_power(const Dl2 *d){ return (s8)d->gb.sram[0x5B]; }
int dl2_friend(const Dl2 *d){ int f=d->gb.sram[0x71]; return f<DL2_FRIENDS?f:0; }
int dl2_friend_health(const Dl2 *d){ return d->gb.sram[0x72]; }
int dl2_own_health(const Dl2 *d){ return d->gb.sram[0x4C]; }
void dl2_friend_begin(Dl2 *d,int health,int own){ GB *g; if(!dl2_friend(d)) return; g=&d->gb; if(health<1||health>6) health=6; if(own<1||own>12) own=12; S(0xA072)=(u8)health; S(0xA04C)=(u8)own; d->ready.sram[0x72]=(u8)health; d->ready.sram[0x4C]=(u8)own; }
void dl2_place(const Dl2 *d,s32 *x,s32 *y){ const GB *g=&d->gb; *x=((s16)(S(0xA004)|S(0xA005)<<8)-(s16)(W(0xDB51)|W(0xDB52)<<8))*256; *y=((s16)(S(0xA007)|S(0xA008)<<8)-(s16)(W(0xDB53)|W(0xDB54)<<8)+DL2_ARENA_Y+7)*256; }
void dl2_outside(Dl2 *d,int on,s32 x,s32 y){ d->outside=on; d->ox=x; d->oy=y; }
int dl2_hit_slot(Dl2 *d,int slot,int power){ return dl2_hit_points(d,slot,power*10); }
int dl2_hit_points(Dl2 *d,int slot,int points){ if(points<1||d->fight!=DL2_F_RUN||!boss_page(d,&d->gb,0xA8)) return 0; d->hits=points; d->hit_at=slot; d->hit_age=0; return 1; }
int dl2_hit_boss(Dl2 *d,int power){ return dl2_hit_slot(d,0,power); }
int dl2_take(Dl2 *d,int slot,int how){ GB *g=&d->gb; int p; if(slot<1||slot>11) return 0; p=page_of_slot(slot)<<8; if(S(p)==0xFF||!S(p)) return 0; d->take[slot]=(u8)(how?2:1); return 1; }
int dl2_hazards(const Dl2 *d,Dl2Hazard *h,int max){ const Dl2Latch *l=&d->shown; int s,k=0;
  for(s=1;s<12&&k<max;s++){ u8 f=LA(s,0x60); if(LA(s,0)==0xFF||!LA(s,0x6F)) continue; { int q=kind_of(d,l,s); if(q!=DL2_K_BOSS&&q!=DL2_K_APPLE&&q!=DL2_K_GUST) continue; } h[k].kind=(u8)kind_of(d,l,s); h[k].slot=(u8)s; h[k].damage=LA(s,0x6E)&15; h[k].inhalable=!(f&8)&&d->boss!=DL2_DARK; h[k].power=LA(s,0x70)<DL2_POWERS?(s8)LA(s,0x70):DL2_P_NONE; h[k].beaten=0; h[k].hittable=!(f&0x90); h[k].bursts=!(f&1)&&LA(s,0x4C)<=2; if(LA(s,0x61)&0x40) h[k].damage=0; if(is_boss(d,LA(s,0))){ if(d->life[s]||f&8) h[k].inhalable=0; else h[k].kind=DL2_K_APPLE,h[k].beaten=1,h[k].damage=0; }
    place(l,s,&h[k].x,&h[k].y); h[k].hw=LA(s,0x5E)*256; h[k].hh=LA(s,0x5F)*256; k++; } 
  if(d->grab&&k<max){ place(l,0,&h[k].x,&h[k].y); h[k].kind=DL2_K_GUST; h[k].slot=12; h[k].damage=2; h[k].inhalable=h[k].hittable=h[k].bursts=0; h[k].hw=h[k].hh=8*256; k++; }      /* King Dedede's grab, where it caught him: costs 2 (36 of 36 grabs) */
  return k; }
