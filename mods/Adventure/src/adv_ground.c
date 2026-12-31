/* adv_ground.c - the original Kirby on ground that comes from outside (see adv.h, "WORLD"). Included by adv.c.
   How: the original looks up what a block is in very few places: 3F:EF90 (what is at this point) and 3F:F6FB (the four measuring routines F14D up, F241 down, F39E left, F4E2 right, which also look at the
   block next to it: F649, F677, F6A0, F6C8). There the block's number comes from the callback instead of the room; all else (walking, slopes, landing, dropping through, ladders, water, stars, shots) the original
   does itself. Its own slopes rise by a whole or half a block; for others the height inside the block is handed to its slope routine. His room is a place far inside the original's 16 bit numbers. */
#define AWX 0x2000               /* where in the original's numbers he is put */
#define AWY 0x1000
#define AWREC 0x6A00             /* the hit record of offered things: in the room's map, which nobody reads now */
static void start_floor(void *u,s32 x,s32 y,AdvGround *q);
static const AdvGround *aground(Adv *d,s32 bx,s32 by){
  int i=(int)((bx*7+by*13)&63); AdvGCache *c=&d->gc[i];
  if(!c->ok||c->bx!=bx||c->by!=by){ av_zero(&c->g,sizeof c->g); c->bx=bx; c->by=by; c->ok=1; if(d->riding) start_floor(0,bx,by,&c->g); else if(d->solid) d->solid(d->suser,bx,by,&c->g); }
  return &c->g; }
static int aheight(int l,int r,s32 x){ int f=(int)(x&15),n; if(l==r) return l; n=(r-l)*(2*f+1); return l+(n>=0?n/32:-((-n+31)/32)); }      /* the original's own slopes: 0, 1 ... 15 */
/* the original's number of a block. *kind: 0 as it is, 1 a slope of the ground, 2 a slope of the ceiling whose height the original does not know */
static int anumber(const AdvGround *q,int *kind){ int w=q->water?0x30:0,l=q->top_l,r=q->top_r; *kind=0;
  if(q->ladder&&!q->solid) return w+(q->ladder==2?0x22:0x23);
  if(q->solid||q->oneway){
    if(l!=r){ int up=l<r,t=up?r-l:l-r; if(t==16) return w+(up?0x10:0x11); if(t==8) return w+(up?(l==0?0x12:0x13):(r==0?0x14:0x15)); *kind=1; return w+(up?0x13:0x14); }
    if(q->solid&&!q->oneway&&q->bot_l!=q->bot_r){ int up=q->bot_l<q->bot_r,t=up?q->bot_r-q->bot_l:q->bot_l-q->bot_r; if(t!=16) *kind=2; return w+(up?0x17:0x16); }
    return w+(q->oneway==1?0x0F:q->oneway?0x0E:0x0D); }
  return w; }
static void world_pc(Adv *d,NES *g,u16 pc){ const AdvGround *q; int k,n; s32 x,y;
  switch(pc){
  case 0xF14D: d->probe=1; return;                                       /* up */
  case 0xF241: d->probe=2; return;                                       /* down */
  case 0xF39E: case 0xF4E2: d->probe=3; return;                          /* sideways */
  case 0xEF90: case 0xF6FB: d->px=(g->x|(s32)R(0x4B)<<8); d->py=(g->y|(s32)R(0x4C)<<8); d->pdx=d->pdy=0; if(pc==0xEF90) d->probe=0; return;
  case 0xF649: d->pdy=16; return;
  case 0xF677: d->pdy=-16; return;
  case 0xF6A0: d->pdx=-1; return;                                        /* the column beside it: the original wants the block of the next pixel */
  case 0xF6C8: d->pdx=1; return;
  case 0xEFE4: q=aground(d,(d->px+d->gorgx)>>4,(d->py+d->gorgy)>>4); g->a=(u8)anumber(q,&k); return;
  case 0xF766:
    x=d->px+d->gorgx; y=d->py+d->gorgy; { s32 bx=x>>4,by=y>>4; if(d->pdy) by+=d->pdy>>4; if(d->pdx<0&&(x&15)==0) bx--; else if(d->pdx>0&&(x&15)==15) bx++; q=aground(d,bx,by); n=anumber(q,&k);
      if(q->oneway&&d->probe!=2) n=q->water?0x30:0, k=0;                    /* what carries only from above is no ceiling and no wall, slanted or not */
      if(k==1&&d->probe==2){ s32 kx=(W(0x6075)|(s32)W(0x6087)<<8)+d->gorgx,off=x-kx,s=0; int up=q->top_l<q->top_r,done=0;
        if(R(0x6E)==1&&(off==6||off==-6)){ const AdvGround *c=aground(d,kx>>4,by); s32 cy=by; int e; for(e=0;e<3&&!done;e++){ cy=by+(e==0?0:e==1?-1:1); c=aground(d,kx>>4,cy); if((c->solid||c->oneway)&&c->top_l!=c->top_r&&(c->top_l<c->top_r)==up){ s=cy*16+15-aheight(c->top_l,c->top_r,kx)+(((off>0)==up)?-3:3); done=1; } } }      /* his feet stand 6 pixels beside him; the original reckons 3 of height for that on a gentle slope */
        if(!done) s=by*16+15-aheight(q->top_l,q->top_r,x);
        R(0x11)=0; R(0x12)=(u8)((up?7:8)+d->pdy-(s-y)); }
      else if(k==2&&d->probe==1){ int up=q->bot_l<q->bot_r; s32 s=by*16+15-aheight(q->bot_l,q->bot_r,x); R(0x11)=0; R(0x12)=(u8)((up?15:0)+d->pdy-(s-y)); }
      if(d->probe==2&&q->oneway&&q->top_l!=q->top_r&&R(0x6E)==1){ s32 s=by*16+15-aheight(q->top_l,q->top_r,x); if(y-s>9&&(W(0x6117)&0x80)) n=q->water?0x30:0; }
      g->a=(u8)n; } return;
  } }

/* one of the original's routines, in between: bank at 8000 (b8) and at A000 (ba) for it, -1 = as they are. Returns A; everything is as before afterwards */
static int ncall(NES *g,int b8,int ba,u16 pc,int a,int x,int y){ u8 A=g->a,X=g->x,Y=g->y,P=g->p,o8=R(0x48),oa=R(0x49); int r;
  if(b8>=0){ g->a=(u8)b8; nes_call(g,0xD787,2000); } if(ba>=0){ g->a=(u8)ba; nes_call(g,0xD796,2000); }
  g->a=(u8)a; g->x=(u8)x; g->y=(u8)y; r=nes_call(g,pc,60000)?g->a:-1;
  g->a=o8; nes_call(g,0xD787,2000); g->a=oa; nes_call(g,0xD796,2000); g->a=A; g->x=X; g->y=Y; g->p=P; return r; }
/* things from outside that he may inhale: quiet objects of the original's, without a picture and their program held still (62A2 = 80); the test is its own (39:8000), and once caught its own program draws
   them in (22:8003). Kind 11 = one of the game's ordinary things that have an ability */
static void aoffer_free(NES *g,AdvOffer *o){ if(o->slot){ if(!(W(0x6128+o->slot)&0x80)) ncall(g,-1,-1,0xD655,0,o->slot,0); o->slot=0; } }
static void awrite16(NES *g,u16 lo,u16 hi,int s,int v){ W(lo+s)=(u8)v; W(hi+s)=(u8)(v>>8); }
static void world_offers(Adv *d,NES *g){ int i;
  for(i=0;i<ADV_MAXOFFER;i++){ AdvOffer *o=&d->of[i]; s32 lx,ly,cx,cy; int s; if(!o->used||o->state) continue; lx=o->px-d->orgx; ly=o->py-d->orgy; cx=lx-(W(0x6075)|W(0x6087)<<8); cy=ly-(W(0x6099)|W(0x60AB)<<8);
    if(cx<-140||cx>140||cy<-110||cy>110||lx<0||ly<0){ aoffer_free(g,o); continue; }
    if(!o->slot){ int k; for(k=0;k<8;k++) W(0x6023+k)=0; W(0x602B)=(u8)(lx>>8); W(0x602C)=(u8)(ly>>8); W(0x602F)=9; W(0x6030)=18; W(0x6023)=1; d->making=1; s=ncall(g,-1,-1,0xCBA2,0x11,(u8)lx,(u8)ly); d->making=0; if(s<9||s>17) continue; o->slot=s; }
    s=o->slot; W(0x62A2+s)=0x80; W(0x630E+s)=0x22; W(0x62C6+s)=0xFF; W(0x61CA+s)=1; awrite16(g,0x6074,0x6086,s,(int)lx); awrite16(g,0x6098,0x60AA,s,(int)ly); g->ram[0x82+s]=(u8)lx; g->ram[0x94+s]=(u8)(lx>>8); g->ram[0xB8+s]=(u8)ly; g->ram[0xCA+s]=(u8)(ly>>8);
    if(R(0x501)!=0&&R(0x501)!=3) continue;                                                 /* he does not breathe in (3: the breath of Back Drop and Throw) */
    { static const u8 rec[24]={8,8,0,0xFF,0,5,3,0x80,0x22,0,0,0,0,0,0,0,0,0,0,0,0,0xCE,0xA9,0x16}; int k; u8 a=R(0x27),b=R(0x28),inh=R(0x5E5); for(k=0;k<24;k++) W(AWREC+k)=rec[k]; W(AWREC)=o->hw; W(AWREC+1)=o->hh; W(AWREC+3)=(u8)(o->power<0?0xFF:o->power); R(0x27)=(u8)AWREC; R(0x28)=(u8)(AWREC>>8);
      k=R(0x6E); R(0x6E)=(u8)s; d->offering=1; ncall(g,0x39,-1,0x8000,0,s,0); d->offering=0; R(0x6E)=(u8)k; R(0x27)=a; R(0x28)=b; if(R(0x5E5)!=inh){ o->state=1; o->told=0; } } } }

/* once per frame, when the original's objects are through (3F:E4A2) */
static void world_work(Adv *d,NES *g){ int s; if(d->leave&&R(0x56A)){ R(0x56A)=0; d->leave=1000; }      /* his door script is through: the original would leave the room now */
  world_offers(d,g);
  if(d->hurt>999&&(R(0x597)&0x80)) d->hurt=0;
  if(d->hurt){ int p=d->hurt; if(p>999){ p=48; R(0x597)=0; R(0x5F9)=0; } else d->hurt=0; if(!R(0x5F9)&&!(R(0x597)&0x80)){ u8 k[4],a=R(0x27),b=R(0x28); int kx=(W(0x6075)|W(0x6087)<<8)+(d->hurt_right?8:-8);      /* the original's own touch of something that hurts (39:8464), with a thing in slot 0 beside him */
      for(s=0;s<24;s++) W(AWREC+s)=0; W(AWREC+4)=(u8)p; k[0]=W(0x6074); k[1]=W(0x6086); W(0x6074)=(u8)kx; W(0x6086)=(u8)(kx>>8); R(0x27)=(u8)AWREC; R(0x28)=(u8)(AWREC>>8); s=R(0x6E); R(0x6E)=0; ncall(g,0x39,-1,0x8464,0,0,0); R(0x6E)=(u8)s; W(0x6074)=k[0]; W(0x6086)=k[1]; R(0x27)=a; R(0x28)=b; } }
  if(d->give&&!d->give_wait&&!R(0x5F9)&&!R(0x5E5)&&R(0x501)==0xFF&&!(R(0x597)&0x80)&&R(0x5E1)<2&&W(0x6117)<0x80&&R(0x5E3)!=d->give-1&&((W(0x62A3)>=0x14&&W(0x62A3)<0x18)||W(0x62A3)==0||W(0x62A3)==0x21)){ int k=d->give-1;      /* it is in his mouth, and he swallows it as after DOWN (18:B32E), as soon as he stands or walks */
    R(0x5E3)=0xFF; R(0x5E0)=1; R(0x5E6)=1; R(0x5E7)=1; R(0x5E2)=(u8)k; R(0x5E9)=0x80; R(0x5E8)=nes_peek(g,(u16)(0xE3CB+k)); W(0x6031)=0x18; ncall(g,-1,-1,0xCCA7,0x2E,1,0xB3); d->give_wait=120; }
  for(s=6;s<9;s++) if(d->burst[s]){ d->burst[s]=0; if(!(W(0x6128+s)&0x80)){ W(0x6031)=0x16; ncall(g,-1,-1,0xCCA7,0x81,s,0xB3); } } }      /* a shot has hit: it bursts as after any blow (39:8221) */
static void start_floor(void *u,s32 x,s32 y,AdvGround *q){ (void)u; (void)x; if(y>=0){ q->solid=1; q->top_l=q->top_r=16; } }
void adv_world(Adv *d,AdvSolid f,void *user){ d->solid=f; d->suser=user; }
static void world_room(Adv *d){ NES *g=&d->n; int i; for(i=0;i<40;i++) W(0x676D+i)=0x38; W(0x67EE)=0x38; W(0x67EF)=0x20; W(0x67ED)=0xFF; for(i=0;i<0xA5;i++) W(0x67F6+i)=0; R(0x51E)=0; W(0x78D1)=0;
  R(0x5C0)=R(0x5C1)=0; R(0x5C2)=0; R(0x5C3)=0x38; R(0x5C4)=R(0x5C5)=0; R(0x5C6)=0; R(0x5C7)=0x20; R(0x5C8)=0x10; R(0x5C9)=0; R(0x5CA)=0; R(0x5CB)=0x37; R(0x5CC)=0x1C; R(0x5CD)=0; }
/* his action 0 (21:8CE8), a door: script 14:A5AE; puffed up he lets the air out, with a full mouth he spits; at A5F3 he goes in: there it ends, and he stands as at the start of a new room: 05E1 = 0 (14:A0D5; else he takes off again), his form 05E0 by the table there (A14D), and the branch 14:A0A3 to the script in which that form stands */
static void his_action(Adv *d,int bank,u16 a){ NES *g=&d->n; W(0x6031)=(u8)bank; ncall(g,-1,-1,0xCCA7,a&255,1,a>>8); }
static void door_step(Adv *d){ NES *g=&d->n; int s,p; if(!d->leave) return; s=W(0x614D)&31; p=W(0x63A0+s)<<8|W(0x6380+s); if((!d->whole&&W(0x63C0+s)==0x14&&p>=0xA5F3&&p<0xA61D)||++d->leave>90){ int f=g->prg[0x14*0x2000+0x14D+(R(0x5E0)&15)]; R(0x5E1)=0; R(0x5E0)=(u8)f; if(!f) R(0x5E3)=0xFF; his_action(d,0x14,0xA0A3); d->leave=0; } }
int adv_world_door(Adv *d){ NES *g=&d->n; if(!d->world||d->fight!=ADV_F_RUN||(R(0x597)&0x80)) return 0; if(d->leave) return 1; d->leave=1; his_action(d,0x14,0xA5AE); return 1; }
static u8 world_before(Adv *d,u8 b);
void adv_world_put(Adv *d,s32 x,s32 y){ NES *g=&d->n; int i; if(!d->world) return;
  while(d->leave&&d->fight==ADV_F_RUN){ world_before(d,0); frame(d,0); door_step(d); } d->leave=0;
  if(d->over||d->fight!=ADV_F_RUN){ adv_retry(d); d->give=d->give_wait=0; d->last_mouth=0; d->gone=d->spat=d->holds=0; }
  for(i=0;i<ADV_MAXOFFER;i++){ aoffer_free(g,&d->of[i]); av_zero(&d->of[i],sizeof(AdvOffer)); }
  for(i=6;i<ADV_SLOTS;i++) if(!(W(0x6128+i)&0x80)) ncall(g,-1,-1,0xD655,0,i,0);
  x>>=8; y=(y>>8)-ADV_FEET; { int lx=AWX+(int)(x&15),ly=AWY+(int)(y&15); d->orgx=(x&~15)-AWX; d->orgy=(y&~15)-AWY; d->gorgx=d->orgx; d->gorgy=d->orgy; d->riding=0;
    W(0x6075)=R(0x83)=(u8)lx; W(0x6087)=R(0x95)=(u8)(lx>>8); W(0x6099)=R(0xB9)=(u8)ly; W(0x60AB)=R(0xCB)=(u8)(ly>>8); W(0x6051)=R(0x71)=W(0x6063)=R(0xA7)=0x80;
    W(0x60E1)=W(0x60F3)=0; if(W(0x6117)&0x80) W(0x6105)=W(0x6117)=R(0x5BD)=R(0x5BE)=0;      /* the speed of a fall stays: at its greatest the original has already taken his weight away, with speed 0 he would hang there */
    R(0x5BB)=R(0x5BC)=0; R(0xDD)=(u8)(lx-0x78); R(0xDE)=(u8)((lx-0x78)>>8); R(0xE0)=(u8)(ly-0x68); R(0xE1)=(u8)((ly-0x68)>>8); }
  d->hurt=0; W(0x78E7)=0; d->fresh=1; d->fight=ADV_F_RUN; }
/* he sits on something that Deluxe moves (feet at x, y): the original knows level ground only at whole blocks, so he stands on a floor of his own in a world of his own, and only his place outside goes along. adv_world_put ends it */
void adv_world_ride(Adv *d,s32 x,s32 y){ NES *g=&d->n; if(!d->world) return; if(!d->riding||d->fight!=ADV_F_RUN){ adv_world_put(d,0,0); d->riding=1; } d->orgx=((x+128)>>8)-(W(0x6075)|W(0x6087)<<8); d->orgy=((y+128)>>8)-ADV_FEET-(W(0x6099)|W(0x60AB)<<8); }
void adv_world_shift(Adv *d,s32 x,s32 y){ NES *g=&d->n; int lx,ly; if(!d->world||d->fight!=ADV_F_RUN) return;
  if(x>23||x<-23){ d->orgx+=x&~15; d->gorgx+=x&~15; x&=15; } if(y>23||y<-23){ d->orgy+=y&~15; d->gorgy+=y&~15; y&=15; }      /* far: the whole room has moved, and everything of his goes along */
  lx=(W(0x6075)|W(0x6087)<<8)+(int)x; ly=(W(0x6099)|W(0x60AB)<<8)+(int)y;
  W(0x6075)=R(0x83)=(u8)lx; W(0x6087)=R(0x95)=(u8)(lx>>8); W(0x6099)=R(0xB9)=(u8)ly; W(0x60AB)=R(0xCB)=(u8)(ly>>8); if(y>0&&(W(0x6117)&0x80)) W(0x6105)=W(0x6117)=0; }
int adv_world_hurt(Adv *d,int points,int from_right){ NES *g=&d->n; if(!d->world||points<1||d->hurt||R(0x5F9)||(R(0x597)&0x80)||d->fight!=ADV_F_RUN) return 0; d->hurt=points>48?48:points; d->hurt_right=from_right; return 1; }
void adv_world_health(Adv *d,int n){ NES *g=&d->n; if(!d->world||(R(0x597)&0x80)) return; if(n<1){ d->hurt=1000; return; }      /* the last blow: again in every step until the original has taken it (right after another blow it does not) */
  if(n>48) n=48; R(0x597)=(u8)(n-1); }
int adv_give(Adv *d,int power){ if(!d->world||power<0||power>=ADV_POWERS) return 0; if(d->give!=power+1){ d->give=power+1; d->give_wait=0; } return 1; }
int adv_world_offer(Adv *d,int id,s32 x,s32 y,s32 hw,s32 hh,int power){ int i,f=-1; AdvOffer *o; if(!d->world) return -1;
  for(i=0;i<ADV_MAXOFFER;i++){ if(d->of[i].used&&d->of[i].id==id) break; if(!d->of[i].used&&f<0) f=i; }
  if(i==ADV_MAXOFFER){ if(f<0) return -1; i=f; av_zero(&d->of[i],sizeof(AdvOffer)); d->of[i].used=1; d->of[i].id=id; }
  o=&d->of[i]; o->seen=1; if(o->state) return o->state; o->px=x>>8; o->py=y>>8; hw>>=8; hh>>=8; o->hw=(u8)(hw<2?2:hw>100?100:hw); o->hh=(u8)(hh<2?2:hh>100?100:hh); o->power=power; return 0; }
int adv_world_pulls(const Adv *d,AdvPull *p,int max){ int i,k=0; for(i=0;i<ADV_MAXOFFER&&k<max;i++){ const AdvOffer *o=&d->of[i]; if(!o->used||!o->state||(o->state==2&&o->told!=1)) continue; p[k].id=o->id; p[k].state=o->state; p[k].x=o->sx; p[k].y=o->sy; k++; } return k; }
int adv_world_breath(const Adv *d){ const NES *g=&d->n; return d->world&&d->fight==ADV_F_RUN&&(R(0x501)==0||R(0x501)==3); }
int adv_world_guard(const Adv *d){ const NES *g=&d->n; return d->world&&(R(0x5F9)||R(0x50C)||R(0x501)==5||R(0x5E0)==8||R(0x5E0)==9); }
int adv_world_shot_gone(Adv *d,int slot){ if(slot<6||slot>8) return 0; d->burst[slot]=1; return 1; }
int adv_world_shots(const Adv *d,AdvHazard *h,int max){ const NES *g=&d->n; int s,k=0; if(!d->world||d->fight!=ADV_F_RUN) return 0;
  for(s=6;s<9&&k<max;s++) if(!(W(0x6128+s)&0x80)&&W(0x61CA+s)&&!(W(0x61CA+s)&0x80)){ int kd=W(0x6200+s); AdvHazard *q=&h[k]; if(kd==0xFF||kd>13) continue; av_zero(q,sizeof *q); q->kind=ADV_K_SHOT; q->slot=(u8)s; q->type=(u8)kd; q->damage=W(0x61CA+s); q->bursts=kd!=8&&kd!=9&&kd!=11&&kd!=4&&kd!=7; q->hw=q->hh=(kd==6?2:7)*256; q->ability=0xFF; if(kd==4||kd==7){ q->hw=128*256; q->hh=88*256; q->x=((R(0xDD)|R(0xDE)<<8)+128+d->orgx)*256; q->y=((R(0xE0)|R(0xE1)<<8)+88+d->orgy)*256; k++; continue; }      /* his song: whatever is in the picture */
      q->x=((W(0x6074+s)|W(0x6086+s)<<8)+d->orgx)*256+W(0x6050+s); q->y=((W(0x6098+s)|W(0x60AA+s)<<8)+d->orgy)*256+W(0x6062+s); k++; }
  s=R(0x501); if(k<max&&s!=0xFF&&s!=0){ AdvHazard *q=&h[k]; av_zero(q,sizeof *q); q->kind=ADV_K_KIRBY; q->slot=1; q->type=(u8)s; q->damage=R(0x508); q->ability=0xFF; q->hw=R(0x506)*256; q->hh=R(0x507)*256; q->x=((R(0x502)|R(0x503)<<8)+d->orgx)*256; q->y=((R(0x504)|R(0x505)<<8)+d->orgy)*256; if(q->damage) k++; }      /* what is in his hand, his body, his breath: 1 .. 7 = the original's kinds of a blow */
  return k; }
/* each adv_step: before and after the frame */
static u8 world_before(Adv *d,u8 b){ NES *g=&d->n; int i; d->asks=0; for(i=0;i<64;i++) d->gc[i].ok=0;
  if(d->fight==ADV_F_LOST) d->watch[0xF859>>3]&=(u8)~(1<<(0xF859&7)); else d->watch[0xF859>>3]|=(u8)(1<<(0xF859&7));      /* his music calls are left out, but the death tune is his when he dies */
  if(d->give){ int k=d->give-1; if(R(0x5E3)==k){ d->give=0; d->give_wait=0; }
    else if(d->give_wait) d->give_wait--; }
  return b; }
static void world_after(Adv *d){ NES *g=&d->n; int i,full; door_step(d); full=R(0x5E0)==1;
  if(d->ev&ADV_E_SHOT) for(i=6;i<9;i++) if(!(W(0x6128+i)&0x80)&&W(0x6200+i)<4&&W(0x61CA+i)>=ADV_STAR&&d->last_mouth){ d->ev|=ADV_E_STAR; d->spat=10; } if(d->spat) d->spat--;
  if(full&&!d->last_mouth) d->ev|=ADV_E_INHALE; if(d->last_mouth&&!full) d->gone=6; if(d->gone&&!--d->gone&&!d->spat) d->ev|=ADV_E_SWALLOWED; d->last_mouth=(u8)full;
  { int now=0,thrown=0; for(i=6;i<9;i++) if(!(W(0x6128+i)&0x80)){ if(W(0x6200+i)==11) now=1; if(W(0x6200+i)==9) thrown=1; } if(now&&!d->holds) d->ev|=ADV_E_INHALE; if(d->holds&&!now) d->ev|=thrown?ADV_E_STAR:ADV_E_SWALLOWED; d->holds=now; }      /* thrown, or slammed down with him */
  for(i=0;i<ADV_MAXOFFER;i++){ AdvOffer *o=&d->of[i]; int s=o->slot; if(!o->used) continue;
    if(o->state==1&&s&&!(W(0x6128+s)&0x80)){ o->sx=((W(0x6074+s)|W(0x6086+s)<<8)+d->orgx)*256; o->sy=((W(0x6098+s)|W(0x60AA+s)<<8)+d->orgy)*256; }
    if(o->state==1&&(!s||(W(0x6128+s)&0x80))){ o->state=2; o->slot=0; o->told=0; }
    if(o->state==2&&o->told<9) o->told++;
    if(!o->seen&&o->state!=1){ aoffer_free(g,o); o->used=0; } o->seen=0; } }
static void world_view(Adv *d,AdvView *v){ NES *g=&d->n; int i; s32 fx=(W(0x6075)|(s32)W(0x6087)<<8)+d->gorgx,fy=(W(0x6099)|(s32)W(0x60AB)<<8)+d->gorgy+ADV_FEET; const AdvGround *q;
  v->kmouth=R(0x5E0)==1||d->holds; v->kladder=R(0x5E1)==8; v->konground=0;
  if(!(W(0x6117)&0x80)) for(i=-5;i<=5&&!v->konground;i+=5){ s32 x=fx+i; int k; for(k=-1;k<=1;k++){ s32 by=(fy>>4)+k,s; q=aground(d,x>>4,by); if(!q->solid&&!q->oneway&&q->ladder!=2) continue; s=by*16+(q->ladder==2?0:16-aheight(q->top_l,q->top_r,x)); if(s-fy>=-4&&s-fy<=(q->top_l!=q->top_r?4:1)) v->konground=1; } }
  q=aground(d,fx>>4,fy>>4); if(q->oneway&&!v->konground&&!(W(0x6117)&0x80)&&(W(0x6117)|W(0x6105))&&fy>(fy>>4)*16+16-aheight(q->top_l,q->top_r,fx)) d->thru=6; else if(d->thru) d->thru--; v->kthru=d->thru>0; }
int adv_start_world(Adv *d,const u8 *rom,u32 size){ NES *g=&d->n; int i; if(!boot(d,rom,size,0)) return 0;
  for(i=0;i<(int)(sizeof kWorld/2);i++) d->watch[kWorld[i]>>3]|=(u8)(1<<(kWorld[i]&7));
  d->world=1; d->force=1; R(0x56A)=1; if(!arrive(d,600)) return 0;
  d->world=2; d->solid=start_floor; world_room(d); d->fight=ADV_F_RUN; adv_world_put(d,0,0); for(i=0;i<200;i++){ world_before(d,0); frame(d,0); }
  if(d->fight!=ADV_F_RUN||R(0x56A)||(R(0x597)&0x80)) return 0; d->world=0; ncall(g,-1,-1,0xF859,0xFF,0,0); d->world=2;      /* the piece from the way into the game ends (number FF); from here on none begins: Deluxe's rooms have their own */
  adv_world_put(d,0,0); for(i=0;i<30;i++){ world_before(d,0); frame(d,0); }
  d->solid=0; nes_audio(g,0,NES_ABUF); av_copy(&d->ready,g,sizeof *g); av_copy(d->ready_page,d->page,sizeof d->page); d->ok=1; adv_retry(d); d->fight=ADV_F_RUN; return 1; }
