/* adv.c - see adv.h. Include after (or together with) nes.c. Every number below is an address or value of the original program (USA, Rev 1); the meaning of
   each is written down in notes/adv_map.md. "39:8000" = 8 KB bank 39 of the program, seen by the processor at 8000. */
#include "adv.h"
#define R(a) (g->ram[(a)&0x7FF])
#define W(a) (g->wram[(a)&0x1FFF])

/* rooms: midbosses in the rooms of the game's stages where they are alone, entered where the door before that room leads; bosses through the door routine of their level */
const AdvBoss adv_bosses[ADV_BOSSES]={
  {"Poppy Bros. Sr.","7-2",1,0,0x22,0,0x072,0,0x29,-1,0},{"Mr. Frosty","7-2",1,0,0x48,0,0x076,0,0x29,-1,0},{"Whispy Woods","1 boss",0,0,0x43,0,0x008,1,0x92,0,0},
  {"Grand Wheelie","3-2",1,0,0x49,0,0x0D1,0,0xC6,-1,0},{"Meta-Knights","2-3",1,0,0x30,0,0x0B4,0,0x1A,-1,0},{"Mr. Tick-Tock","3-1",1,0,0x4F,0,0x0C8,0,0x39,-1,0},{"Paint Roller","2 boss",0,0,0x44,0,0x009,0,0x26,1,0},
  {"Bugzzy","3-2",1,0,0x4A,0,0x0D2,0,0x39,-1,0},{"Meta-Knights","3-4",1,0,0x30,0,0x0DB,0,0x6A,-1,0},{"Bonkers","3-5",1,0,0x4C,0,0x0E1,0,0x39,-1,0},{"Mr. Shine & Mr. Bright","3 boss",0,0,0x45,0,0x00A,0,0x86,2,0},
  {"Rolling Turtle","6-1",1,0,0x4B,0,0x03E,0,0x22,-1,0},{"Meta-Knights","4-5",1,0,0x30,0,0x108,0,0x7A,-1,0},{"Kracko","4 boss",0,0,0x3D,0,0x00B,11,0x39,3,0},
  {"Meta-Knights","5-4",1,0,0x30,0,0x124,0,0x49,-1,0},{"Fire Lion","7-2",1,0,0x4D,0,0x07E,0,0x29,-1,0},{"Heavy Mole","5 boss",0,0,0x46,0,0x00C,2,0x31,4,0},
  {"Meta-Knights","6-6",1,0,0x30,0,0x06A,0,0x8A,-1,0},{"Meta Knight","6 boss",0,0,0x42,0,0x06C,0,0x29,5,0},{"King Dedede","7 boss",0,0,0x47,0,0x00E,1,0x26,6,0},
  {"Nightmare's Power Orb","Fountain of Dreams",0,1,0x3F,0,0x00F,4,0x47,-2,0},{"Nightmare Wizard","Fountain of Dreams",0,0,0x4E,0,0x010,0,0x00,-2,0}};

static void av_zero(void *p,u32 n){ volatile u64 *a=(volatile u64*)p; volatile u8 *b; u32 i; for(i=0;i<n/8;i++) a[i]=0; b=(volatile u8*)p; for(i=n&~7u;i<n;i++) b[i]=0; }
static void av_copy(void *d,const void *s,u32 n){ u64 *a=(u64*)d; const u64 *b=(const u64*)s; u32 i; for(i=0;i<n/8;i++) a[i]=b[i]; for(i=n&~7u;i<n;i++) ((u8*)d)[i]=((const u8*)s)[i]; }
static u32 av_crc(const u8 *p,u32 n){ u32 c=~0u; while(n--){ int k; c^=*p++; for(k=0;k<8;k++) c=c>>1^(0xEDB88320u&(0u-(c&1))); } return ~c; }
#define BK8 (g->prgoff[0]>>13)
#define BKA (g->prgoff[1]>>13)
static int is_boss(const Adv *d,int type){ int t=adv_bosses[d->boss].type; type&=0x7F; return t==0x30?type>=0x32&&type<=0x35:type==t||(t==0x4E&&type==0x62); }      /* the knights are 32..35; 31 = what they throw and the puff they come out of. 62 = the Wizard's body under the cloak, the only part of him that can be hit */
/* health of the fight = what the original's own bar follows: the object in 59A once 59B says the bar runs (F0). The knights' object 30 (Meta Knight looking on) counts for
   all of them: each one that falls takes his share off. Shine and Bright have one value each */
static int bar_on(const NES *g){ return !(R(0x59A)&0x80)||(R(0x59A)!=0xFF&&R(0x59B)==0xF0); }      /* midbosses have no 80 there and are ready at once */
static int boss_total(const Adv *d,const NES *g){ int s=R(0x59A)&0x7F,n=0,t=adv_bosses[d->boss].type; if(!bar_on(g)) return 0; if(t==0x45){ int c=s,full=0,x; for(s=15;s<17;s++) if(s!=c&&W(0x6128+s)==t&&!(W(0x61CA+s)&0x80)){ x=W(0x61CA+s); n+=x; if(x>full) full=x; } /* the two are always in 15 and 16; the object the bar follows is a third one, it only repeats the health of the one that is down; while the bar fills it is what fills */ if(d->fight==ADV_F_INTRO&&c<18&&n) n-=full-W(0x61CA+c); return n; }
  if(s>17||W(0x6128+s)!=t||(W(0x61CA+s)&0x80)) return 0; return W(0x61CA+s); }

static const u16 kWatch[]={0xCD1E,0xCD66,0xCD72,0xE48C,0xA2F9,0xF826,0xF859,0xCC63,0x8000,0x83BB,0x85BA,0x9DFD,0xA06F};
static const u16 kWorld[]={0xE4A2,0x8A15,0xC996,0xCEC3,0xEF90,0xEFE4,0xF14D,0xF241,0xF39E,0xF4E2,0xF6FB,0xF649,0xF677,0xF6A0,0xF6C8,0xF766};
static void frame(Adv *d,u8 b); static int boot(Adv *d,const u8 *rom,u32 size,int extra); static int arrive(Adv *d,int max);
#include "adv_ground.c"
static void box(Adv *d,NES *g){                       /* 39:8000: object 6E tests itself against Kirby's weapons, his shots and Kirby; its record is at (27) */
  int s=R(0x6E); u16 p=(u16)(R(0x27)|R(0x28)<<8); u8 fl=nes_peek(g,(u16)(p+2)),touch=nes_peek(g,(u16)(p+4)); AdvHazard *h; if(s>17) return;
  if(d->hits[s]){ int n=d->hits[s]; d->hits[s]=0; if(!(fl&0x20)){ R(0x508)=(u8)(n>255?255:n); g->pc=0x8396; } }
  /* the record: 0,1 half width and height; 2 flags (C0 = a boss or midboss, 20 = not to be hit, C8 = touching Kirby does it no harm); 3 the ability it gives when swallowed; 4 the damage it does (8 = one bar);
     then what it does, as (low, high, bank) of a routine each: 6 when inhaled, 9 when its health is gone, 12 when hit */
  if(d->work.nhz<24){ h=&d->work.hz[d->work.nhz++]; h->slot=(u8)s; h->type=W(0x6128+s)&0x7F; h->x=(W(0x6074+s)|W(0x6086+s)<<8)*256+W(0x6050+s); h->y=(W(0x6098+s)|(s32)(s8)W(0x60AA+s)*256)*256+W(0x6062+s);
    h->hw=nes_peek(g,p)*256; h->hh=nes_peek(g,(u16)(p+1))*256; h->damage=(u8)((touch+7)/8); h->inhalable=nes_peek(g,(u16)(p+7))!=0; h->hittable=!(fl&0x20)&&(nes_peek(g,(u16)(p+10))|nes_peek(g,(u16)(p+13))); h->bursts=!(fl&0xC8); h->ability=nes_peek(g,(u16)(p+3));
    h->health=W(0x61CA+s); h->kind=h->type==5?ADV_K_ITEM:is_boss(d,h->type)&&((fl&0xC0)||(h->type>=0x32&&h->type<=0x35))?ADV_K_BOSS:h->inhalable?ADV_K_ENEMY:h->damage?ADV_K_HAZARD:ADV_K_FX; d->known[s]=h->kind; d->knownser[s]=d->serial[s]; } }
static void on_pc(NES *g,u16 pc,void *user){
  Adv *d=(Adv*)user; int i,s; AdvLatch *w=&d->work;
  if(d->world>1&&pc>=0xEF00&&pc<0xF800){ world_pc(d,g,pc); return; }      /* also for the copy that only draws: it walks on the same ground */
  if(g!=&d->n) return;                                /* the scratch machine only shows, it must not count */
  switch(pc){
  case 0xCD1E: d->s68=R(0x68); d->s69=R(0x69); d->kept=g->x; return;                                /* object X is about to draw itself: its sprites go in at 68 upwards or at 69 downwards */
  case 0xCD66: if(w->n<42){ if(R(0x68)!=d->s68){ w->own[w->n].o=(u8)d->kept; w->own[w->n].a=d->s68>>2; w->own[w->n].b=(u8)(R(0x68)>d->s68?R(0x68)>>2:64); w->own[w->n++].back=0; }
      if(R(0x69)!=d->s69){ w->own[w->n].o=(u8)d->kept; w->own[w->n].a=(u8)((R(0x69)>>2)+1); w->own[w->n].b=(u8)((d->s69>>2)+1); w->own[w->n++].back=1; } } return;
  case 0xCD72: { AdvLatch *p=&d->page[W(0x603D)&1]; av_copy(w->r,g->ram,0x600); av_copy(w->w,g->wram,0x700); av_copy(p,w,sizeof *w); w->n=0; w->nhz=0; return; }      /* the picture's list of sprites is complete */
  case 0xE48C: d->main++; if(d->ok&&d->fight<ADV_F_WON&&R(0x56A)==1) d->left=1; for(s=2;s<ADV_SLOTS;s++) if(d->take[s]==1){ u8 a=g->a,x=g->x,y=g->y; d->take[s]=0; g->x=(u8)s; if(!(W(0x6128+s)&0x80)) nes_call(g,0xD655,20000); g->a=a; g->x=x; g->y=y; } return;
  case 0xA2F9: if(BKA==0x13&&d->boss==ADV_WHISPY&&!d->lead){ R(0x560)=adv_bosses[ADV_WHISPY].screen; R(0x561)=adv_bosses[ADV_WHISPY].pos; } return;      /* the original lets Kirby in one screen higher and he walks down to Whispy; here he starts beside him */
  case 0xE4A2: if(d->world>1) world_work(d,g); return;
  case 0x8A15: if(BK8==0x21) d->asks=1; return;                                        /* UP, and is there a door? */
  case 0xC996: if(d->world>1&&d->leave) g->pc=0xC9CB; return;                          /* his door script fades the picture: Deluxe has its own */
  case 0xCEC3: if(d->world>1&&d->leave&&R(0x6E)==1) g->pc=0xCEC6; return;              /* its last word takes him away (D655): the original makes a new one for the next room. Here he stays, and only the script stops */
  case 0xF826: if(d->nsfx<4) d->sfx[d->nsfx++]=g->a; return;
  case 0xF859: if(d->world){ g->pc=0xEFA6; return; } if(d->nmusic<4) d->music[d->nmusic++]=g->a; return;
  case 0xCC63: s=g->x; if(s<ADV_SLOTS){ d->serial[s]++; if(s>=6&&s<9) d->ev|=ADV_E_SHOT; else if(s>=9) d->ev|=ADV_E_NEW; } return;
  case 0x8000: if(BK8==0x39) { if(!d->offering) box(d,g); } return;
  case 0x83BB: if(BK8==0x39&&d->outside&&(W(0x6128+(R(0x6E)&31))&0x7F)!=5) g->pc=0x840E; return;       /* no touching the Kirby who is not there */
  case 0x85BA: if(BK8==0x39&&is_boss(d,W(0x6128+(R(0x6E)&31)))) d->ev|=ADV_E_BOSS_HURT; return;
  case 0x9DFD: if(BK8==0x21) d->ev|=ADV_E_KIRBY_HURT; return;
  case 0xA06F: { const AdvBoss *b=d->visit.name?&d->visit:&adv_bosses[d->boss]; if(BKA!=0x13||!d->force) return; d->force=0; R(0x1A2)=0xFC; /* as a door leaves it: faded to black. The new room's own object then fades in (14:8196), and only that sends the room's colours to the screen */ if(d->world){ R(1)=R(2)=0; R(3)=0x90; R(4)=0; R(5)=0x26; g->pc=0xA0EF; return; }    /* the original's way into a room; led to the boss' door */
      if(b->level>=0){ R(0x558)=(u8)b->level; R(0x55E)=(u8)b->level; R(0x55F)=0; R(1)=R(2)=0; g->pc=0xA2B0; }
      else { R(1)=R(2)=0; R(3)=(u8)b->room; R(4)=(u8)((b->room>>8)<<7|b->screen); R(5)=b->pos; g->pc=0xA0EF; } return; }
  } }
static void frame(Adv *d,u8 b){ nes_frame(&d->n,b); }
static int boot(Adv *d,const u8 *rom,u32 size,int extra){ NES *g=&d->n; int i; static const u32 crc=0x5ED6F221u;
  av_zero(d,sizeof *d); if(size!=786448||av_crc(rom+16,size-16)!=crc||!nes_init(g,rom,size)) return 0;
  for(i=0;i<(int)(sizeof kWatch/2);i++) d->watch[kWatch[i]>>3]|=(u8)(1<<(kWatch[i]&7)); g->watch=d->watch; g->watch_fn=on_pc; g->watch_user=d; g->nopic=1; d->boss=ADV_POPPY; d->extra=extra;
  for(i=0;i<1500&&!d->main;i++) frame(d,(i%20)<4?NES_START:0); if(!d->main) return 0; for(i=0;i<300;i++) frame(d,0);      /* he lands in the first room; leaving earlier would take his landing stars along into the fight */
  if(extra){ R(0xF4)=1; R(0x596)=R(0x597)=0x17; } return 1; }
/* waits until the main loop runs in a new room and its colours are up */
static int arrive(Adv *d,int max){ NES *g=&d->n; int i,m=d->main; for(i=0;i<max;i++){ frame(d,0); if(d->main>m+1&&!R(0x56A)&&!R(0x1A2)){ frame(d,0); frame(d,0); return 1; } } return 0; }
int adv_start_boss(Adv *d,const u8 *rom,u32 size,int boss,int extra){
  NES *g=&d->n; const AdvBoss *b; int i; if(boss<0||boss>=ADV_BOSSES||!boot(d,rom,size,extra&1)) return 0; d->boss=boss; d->lead=extra>>1&1; b=&adv_bosses[boss];
  if(b->level==-2){ /* the Fountain of Dreams: the original's own two entries for a continued game (3D:9CAD): the Orb, and the Wizard with scene 4 before him */
    R(0x557)=R(0x558)=7; W(0x79E9)=7; R(0x55E)=R(0x55F)=0xFF; R(0x562)=(u8)b->room; R(0x563)=0; R(0x564)=b->screen; R(0x565)=b->pos; R(0x7F5)=boss==ADV_WIZARD?4:0; }
  else d->force=1;
  if(extra>>8){ i=(extra>>8)-1; R(0x5EA)=(u8)i; R(0x5EB)=(u8)(i==3?3:i==8?4:i==9?5:i==0x17?0x0D:i==0x18?6:2); /* what he holds has its own number */ R(0x5EC)=0; }      /* what 14:8115 gives him in the next room */
  R(0x56A)=1; if(!arrive(d,600)) return 0;
  if(b->level<0&&b->level!=-2&&R(0x55E)!=(b->room&255)) return 0;
  if(boss==ADV_KRACKO&&!d->lead) for(i=0;i<4000&&(R(0xE1)||R(0xE0)>8);i++){ R(0x597)=R(0x596); frame(d,i>200?NES_UP:0); }      /* his small form breaks the floor and Kirby flies up 11 screens before the fight */
  if(b->level==-2) for(i=0;i<2000&&!bar_on(g);i++) frame(d,0);      /* the scenes before the fights: the Orb breaks out and Kirby rides the star up (some 330 frames), or the way to the Wizard (1200) */
  d->room=R(0x55E)|R(0x55F)<<8; nes_audio(g,0,NES_ABUF); av_copy(&d->ready,g,sizeof *g); av_copy(d->ready_page,d->page,sizeof d->page); d->ok=1; return adv_retry(d); }
int adv_retry(Adv *d){ int i; if(!d->ok) return 0; av_copy(&d->n,&d->ready,sizeof(NES)); av_copy(d->page,d->ready_page,sizeof d->page); d->fight=ADV_F_INTRO; d->over=0; d->won_for=d->max=d->still=0; d->last=-1; d->ev=0; d->nsfx=d->nmusic=0; d->fresh=1; d->last_ability=-1; d->force=0; for(i=0;i<ADV_SLOTS;i++) d->known[i]=0; d->left=0; d->held=0; d->slot=-1;
  for(i=0;i<ADV_SLOTS;i++){ d->hits[i]=0; d->take[i]=0; d->serial[i]++; } d->work.n=d->work.nhz=0; return 1; }
int adv_audio(Adv *d,s16 *out,int max){ return nes_audio(&d->n,out,max); }

/* ------------------------------------------------ the View */
#define LR(a) (l->r[a])
#define LW(a) (l->w[(a)-0x6000])
static int kind_of(const Adv *d,const AdvLatch *l,int s){ int t; if(s==1) return ADV_K_KIRBY; if(s<6||s>=18) return ADV_K_FX; if(s<9) return ADV_K_SHOT; t=LW(0x6128+s)&0x7F;
  if(d->knownser[s]==d->serial[s]&&d->known[s]) return d->known[s];      /* what its hit record said when it was last tested */
  if(is_boss(d,t)||(t==adv_bosses[d->boss].type&&t!=0x30)) return ADV_K_BOSS; return t>=4&&t<=6?ADV_K_ITEM:ADV_K_FX; }
/* a byte of sprite graphics with the banks as they are in the play area (the panel below switches others in; sprites with even tile numbers use the background's half) */
static u8 spr_rd(const NES *n,u16 a){ int i=a>>10&7,inv=n->ln[40].sel>>5&4,b; const u8 *r=n->ln[40].reg; i^=inv; b=i<2?(r[0]&0xFE)|i:i<4?(r[1]&0xFE)|(i-2):r[i-2]; return n->chr[((u32)b*0x400&(n->chr_size-1))+(a&0x3FF)]; }
static void put_group(Adv *d,const AdvLatch *l,const NES *n,AdvView *v,int s,int from,int to,int back){
  AdvGroup *q; int i,x,y,ax,ay; u32 hs=2166136261u; if(v->ngroup>=ADV_MAXGROUP) return; q=&v->group[v->ngroup]; q->ncell=0; q->back=(u8)back;
  if(s<ADV_SLOTS){ q->x=(LW(0x6074+s)|(s32)(s8)LW(0x6086+s)*256)*256+LW(0x6050+s); q->y=(LW(0x6098+s)|(s32)(s8)LW(0x60AA+s)*256)*256+LW(0x6062+s); } else { q->x=v->cam_x; q->y=v->cam_y; }
  ax=(q->x>>8)-(v->cam_x>>8); ay=(q->y>>8)-(v->cam_y>>8); q->minx=q->miny=32767; q->maxx=q->maxy=-32768;
  for(i=from;i<to&&i<64;i++){ AdvCell *c; const u8 *o=&n->oam[i*4]; int tile=o[1],at=o[2]; if(o[0]>=ADV_PIC_H-1||q->ncell>=ADV_MAXCELL) continue;
    c=&q->cell[q->ncell]; c->dx=(s16)(o[3]-ax); c->dy=(s16)(o[0]+1-ay); c->pal=at&3; c->behind=at>>5&1; c->oam=(u8)i;
    for(y=0;y<16;y++){ int Y=(at&0x80)?15-y:y; u16 a=(u16)((tile&1)<<12|(tile&0xFE)<<4|(Y&8)<<1|(Y&7)); u8 lo=spr_rd(n,a),hi=spr_rd(n,(u16)(a+8));
      for(x=0;x<8;x++){ int b=(at&0x40)?x:7-x; u8 p=(u8)((lo>>b&1)|(hi>>b&1)<<1); c->px[y*8+x]=p; if(p){ int X=c->dx+x,Y2=c->dy+y; if(X<q->minx) q->minx=(s16)X; if(Y2<q->miny) q->miny=(s16)Y2; if(X>=q->maxx) q->maxx=(s16)(X+1); if(Y2>=q->maxy) q->maxy=(s16)(Y2+1); } } }
    hs=(hs^(u16)c->dx)*16777619u; hs=(hs^(u16)c->dy)*16777619u; hs=(hs^c->pal)*16777619u; for(x=0;x<128;x++) hs=(hs^c->px[x])*16777619u; q->ncell++; }
  if(!q->ncell||q->minx>q->maxx) return;
  q->slot=(u8)s; q->kind=(u8)kind_of(d,l,s); q->type=s<ADV_SLOTS?LW(0x6128+s)&0x7F:0; q->serial=s<ADV_SLOTS?d->serial[s]:0; q->hash=hs; q->pal=q->cell[0].pal;
  if(s<ADV_SLOTS){ q->vx=(s16)(LW(0x60E0+s)|LW(0x60F2+s)<<8); q->vy=(s16)(LW(0x6104+s)|LW(0x6116+s)<<8); q->facing=LW(0x61DC+s)>>7; } else { q->vx=q->vy=0; q->facing=0; }
  v->ngroup++; }
static int kirby_state(int k,int hp){ if(hp&0x80) return ADV_KS_DEAD; if(k==0xFF) return ADV_KS_OTHER; k=(k&0x7F); if(k<0x12) return ADV_KS_STAND; if(k<0x1E) return ADV_KS_WALK; if(k<0x22) return ADV_KS_SLIDE; if(k<0x24) return ADV_KS_JUMP; if(k<0x2E) return ADV_KS_FALL; if(k<0x38) return ADV_KS_DUCK; if(k<0x3A) return ADV_KS_SLIDE; if(k<0x4A) return ADV_KS_OTHER; if(k<0x56) return ADV_KS_FLY; if(k<0x6C) return ADV_KS_OTHER; if(k<0x70) return ADV_KS_CLIMB; return ADV_KS_OTHER; }
int adv_solid(const Adv *d,int bx,int by){ const NES *g=&d->n; int w=W(0x67EE),h=W(0x67EF),sx=bx>>4,sy=by>=0?by/12:-1,s; if(bx<0||sx>=w||by<0) return 0xFF; if(sy>=h) return 0xFF; s=W(0x67F6+sy*w+sx); return W(0x7F00+W(0x68C8+192*s+(by%12)*16+(bx&15))); }
static void build(Adv *d,NES *n,AdvView *v){ const AdvLatch *l=&d->shown; const NES *g=&d->n; int i,x,y; u32 h=2166136261u; int b0;
  v->shown=(n->ln[40].mask&0x18)!=0; v->emphasis=n->ln[40].mask>>5; v->x0=(n->ln[40].mask&4)?0:ADV_PIC_X0;
  b0=(LR(0xDD)|LR(0xDE)<<8); v->cam_x=b0*256; b0=LR(0xE0)|(s32)(s8)LR(0xE1)*256; v->cam_y=b0*256; v->room=LR(0x55E)|LR(0x55F)<<8; v->room_w=W(0x67EE)*256; v->room_h=W(0x67EF)*192;
  v->bg_dx=(u8)n->ln[40].fx; v->bg_dy=(u8)(((n->ln[40].v>>12&7)-40)&7);
  for(y=0;y<ADV_PIC_H;y++) for(x=0;x<ADV_PIC_W;x+=8){ u64 q=*(const u64*)&n->bg[y][x]; *(u64*)&v->bg[y][x]=q; h=(h^(u32)q^(u32)(q>>32)*31)*16777619u; }
  v->bg_changed=d->fresh||h!=d->bghash; d->bghash=h;
  { int bx=v->cam_x>>12,by=v->cam_y>>12; for(y=0;y<ADV_BH;y++) for(x=0;x<ADV_BW;x++) v->solid[y][x]=(u8)adv_solid(d,bx+x,by+y); }
  h=2166136261u; for(i=0;i<4;i++) for(x=0;x<4;x++){ v->obj[i][x]=x?n->pal[16+i*4+x]&(n->ln[40].mask&1?0x30:0x3F):0; h=(h^v->obj[i][x])*16777619u; } v->objhash=h;
  /* Kirby */
  v->kpose=LW(0x62C7); v->kstate=(u8)kirby_state(v->kpose,LR(0x597)); if(v->kstate!=ADV_KS_DEAD&&LW(0x62A3)==0x14&&LW(0x6291)==0xA2&&LW(0x627F)==0x4A) v->kstate=ADV_KS_HURT;      /* 14:A24A = tumbling after a hit, 11 frames */ v->kfacing=LW(0x61DD)>>7; v->kinvincible=LR(0x5F9);
  v->kx=(LW(0x6075)|(s32)(s8)LW(0x6087)*256)*256+LW(0x6051); v->ky=(LW(0x6099)|(s32)(s8)LW(0x60AB)*256)*256+LW(0x6063); v->kvx=d->fresh?0:v->kx-d->lkx; v->kvy=d->fresh?0:v->ky-d->lky; d->lkx=v->kx; d->lky=v->ky;
  v->kbox_y=(LR(0x509)|(s32)(s8)LR(0x50A)*256)*256; v->kbox_hw=4*256; v->kbox_hh=LR(0x50B)*256; v->ability=LR(0x5E3)==0xFF?-1:LR(0x5E3);
  v->points=(LR(0x597)&0x80)?0:LR(0x597)+1; v->health=(u8)((v->points+7)/8); v->health_max=(u8)((LR(0x596)+1)/8); v->lives=LR(0x599); v->score=(LR(0x593)|LR(0x594)<<8|(u32)LR(0x595)<<16)*10;
  /* sprites: the lists give who drew which; the lowest numbers are in front */
  { u8 who[64],bk[64]; int e; for(i=0;i<64;i++){ who[i]=ADV_SLOTS; bk[i]=0; } for(i=0;i<l->n;i++) for(x=l->own[i].a;x<l->own[i].b&&x<64;x++){ who[x]=l->own[i].o; bk[x]=l->own[i].back; }
    v->ngroup=0; v->kshown=0; for(e=64;e>0;){ i=e-1; while(i>0&&who[i-1]==who[e-1]&&bk[i-1]==bk[e-1]) i--; if(who[i]==1) v->kshown=1; if(!(d->outside&&who[i]<6)) put_group(d,l,n,v,who[i],i,e,bk[i]); e=i; } }
  if(d->world>1){ s32 ax=d->orgx*256,ay=d->orgy*256; v->cam_x+=ax; v->cam_y+=ay; v->kx+=ax; v->ky+=ay; v->kbox_y+=ay; for(i=0;i<v->ngroup;i++) v->group[i].x+=ax,v->group[i].y+=ay; }      /* world pixels */
  d->fresh=0; }
/* Kirby's own routines are in banks 14 to 17 (00:D786 = none for a moment). From bank 20 on something else moves him: Dedede's mouth, Bugzzy's and the Turtle's grip, a scene */
static void outside_before(Adv *d){ NES *g=&d->n; int bk=W(0x62A3)&0x7F; if(bk>=0x20) d->held=1; else if(bk) d->held=0; R(0x597)=R(0x596); d->life_was=R(0x597); if(d->held) return; { int x=d->ox>>8,y=(d->oy>>8)-ADV_FEET; W(0x6075)=R(0x83)=(u8)x; W(0x6087)=R(0x95)=(u8)(x>>8); /* in the Orb's fight, and in the first frames of some rooms, the game works with his height in the picture: the difference stays as it is */ int off=(s16)((W(0x6099)|W(0x60AB)<<8)-(R(0xB9)|R(0xCB)<<8)); W(0x6099)=(u8)y; W(0x60AB)=(u8)(y>>8); y-=off; R(0xB9)=(u8)y; R(0xCB)=(u8)(y>>8);
  W(0x60E1)=W(0x60F3)=W(0x6105)=W(0x6117)=0; } }
int adv_idle(Adv *d,const u8 *rom,u32 size,int power,AdvIdle *o);
int adv_step(Adv *d,u8 buttons,AdvView *v){ NES *g=&d->n; int i,tot,first; if(!d->ok) return 0;
  for(i=0;i<ADV_SLOTS;i++) if(d->hits[i]&&d->hitage[i]++>1) d->hits[i]=0;      /* the original looks in the next frame, rarely one later; a blow it does not look at then has missed and does not wait for him */
  d->nsfx=d->nmusic=0; d->ev=0; if(d->world&&d->fight==ADV_F_LOST_OVER){ v->fight=d->fight; v->events=0; v->nsfx=v->nmusic=0; return d->fight; } if(d->world) buttons=world_before(d,buttons); if(d->outside){ buttons=(u8)(R(0x5E3)==0x18&&!d->held?buttons&NES_B:0); outside_before(d); if(buttons&&!d->held) W(0x61DD)=d->oleft?0xC0:0x40; }      /* the Star Rod against Nightmare stays the original's own: a player outside only says when and to which side */
  nes_frame(g,(u8)(buttons&~(NES_START|(d->world?0:NES_SELECT)))); d->frame++;
  /* what the console will show next: the page of sprites its NMI is about to send, and a whole picture drawn by a copy of the machine */
  av_copy(&d->shown,&d->page[(W(0x603D)&1)^1],sizeof(AdvLatch)); if(d->blind){ v->frame=d->frame; } else { av_copy(&d->next,g,(u32)((u8*)g->ln-(u8*)g)); d->next.nopic=0; nes_frame(&d->next,0); build(d,&d->next,v); }
  if(d->world){ world_after(d); if(d->fight==ADV_F_RUN&&(R(0x597)&0x80)){ d->fight=ADV_F_LOST; d->ev|=ADV_E_KIRBY_DEAD; } if(R(0x56A)) d->fight=ADV_F_LOST_OVER; world_view(d,v); tot=0; first=-1; goto told; }
  tot=boss_total(d,g); first=-1; for(i=0;i<d->shown.nhz&&first<0;i++) if(d->shown.hz[i].kind==ADV_K_BOSS&&d->shown.hz[i].hittable&&d->shown.hz[i].health>0&&d->shown.hz[i].health<128) first=d->shown.hz[i].slot;
  d->slot=first; i=R(0x55E)|R(0x55F)<<8;
  if(tot==d->last) d->still++; else { d->still=0; d->last=tot; }
  if(d->fight==ADV_F_INTRO&&tot&&d->still>14&&(adv_bosses[d->boss].type==0x30?first>=0:1)){ int k,wait=0; for(k=9;k<18;k++) if(d->boss==ADV_META&&W(0x6128+k)==5) wait=1; if(!wait){ d->fight=ADV_F_RUN; d->max=tot; } }
  if(d->fight==ADV_F_RUN&&!d->left&&i==d->room){ if(tot>d->max) d->max=tot; if(!tot){ d->fight=ADV_F_WON; d->ev|=ADV_E_BOSS_DEAD; } }
  if(d->fight<ADV_F_WON&&(R(0x597)&0x80)){ d->fight=ADV_F_LOST; d->ev|=ADV_E_KIRBY_DEAD; }
  if(d->left&&d->fight<ADV_F_WON) return adv_retry(d)?adv_step(d,buttons,v):0;      /* he walked out of the room through its door before the win: the fight begins anew */
  if(R(0x56A)||i!=d->room){ if(d->fight==ADV_F_WON) d->fight=ADV_F_WON_OVER; else if(d->fight==ADV_F_LOST) d->fight=ADV_F_LOST_OVER; }
  if(d->fight==ADV_F_WON) d->won_for++;
told:
  if(!d->world) v->kmouth=R(0x5E0)==1; v->kbreath=R(0x5E1)==9;
  i=R(0x5E3)==0xFF?-1:R(0x5E3); if(i!=d->last_ability&&i>=0) d->ev|=ADV_E_ABILITY; d->last_ability=i;
  v->held=(u8)(d->outside&&d->held); v->cost=0; if(d->outside&&R(0x597)!=d->life_was) v->cost=(u8)((d->life_was-((R(0x597)&0x80)?-1:R(0x597))+7)/8);
  v->boss_health=tot; v->boss_health_max=d->max; v->frame=d->frame; v->events=d->ev; v->fight=d->fight; v->nsfx=d->nsfx; v->nmusic=d->nmusic; for(i=0;i<4;i++){ v->sfx[i]=d->sfx[i]; v->music[i]=d->music[i]; }
  return d->fight; }
void adv_outside_side(Adv *d,int left){ d->oleft=left!=0; }
void adv_outside(Adv *d,int on,s32 x,s32 y){ d->outside=on; d->ox=x; d->oy=y; }
int adv_hit_points(Adv *d,int slot,int points){ int i; if(slot<9||slot>=ADV_SLOTS||points<1||(d->n.wram[0x128+slot]&0x80)) return 0; for(i=0;i<d->shown.nhz;i++) if(d->shown.hz[i].slot==slot&&d->shown.hz[i].hittable){ if(points>d->hits[slot]) d->hits[slot]=points; d->hitage[slot]=0; return 1; } return 0; }
int adv_can_hit(const Adv *d,int slot){ int i; for(i=0;i<d->shown.nhz;i++) if(d->shown.hz[i].slot==slot) return d->shown.hz[i].hittable&&!(d->n.wram[0x128+slot]&0x80); return 0; }
int adv_hit_boss(Adv *d,int stars){ if(d->fight!=ADV_F_RUN||d->slot<0) return 0; return adv_hit_points(d,d->slot,stars*ADV_STAR); }
int adv_take(Adv *d,int slot,int how){ if(slot<6||slot>=ADV_SLOTS||(d->n.wram[0x128+slot]&0x80)) return 0; if(how) return adv_hit_points(d,slot,255); d->take[slot]=1; return 1; }
int adv_hazards(const Adv *d,AdvHazard *h,int max){ int i,n=0; for(i=0;i<d->shown.nhz&&n<max;i++) if((d->shown.hz[i].damage||(d->shown.hz[i].kind==ADV_K_BOSS&&d->shown.hz[i].hittable)||d->shown.hz[i].inhalable)&&d->shown.hz[i].kind!=ADV_K_ITEM) /* Bugzzy and the Turtle do not hurt by a touch, they take hold: they can be hit all the same */ h[n++]=d->shown.hz[i]; return n; }
/* where the original has its Kirby right now (feet), before any adv_step has said it */
void adv_kirby_at(const Adv *d,s32 *x,s32 *y){ const NES *g=&d->n; *x=(W(0x6075)|W(0x6087)<<8)<<8; *y=((W(0x6099)|W(0x60AB)<<8)+ADV_FEET)<<8; }
/* puts one of the original's things somewhere else, and it stands still: for what an outside player is inhaling */
void adv_put(Adv *d,int s,s32 x,s32 y){ NES *g=&d->n; int X=x>>8,Y=y>>8; if(s<6||s>=ADV_SLOTS||!W(0x6128+s)) return; W(0x6074+s)=(u8)X; W(0x6086+s)=(u8)(X>>8); W(0x6098+s)=(u8)Y; W(0x60AA+s)=(u8)(Y>>8); W(0x60E0+s)=W(0x60F2+s)=W(0x6104+s)=W(0x6116+s)=0; }
#include "adv_idle.c"
