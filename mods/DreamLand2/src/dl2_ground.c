/* dl2_ground.c - the original Kirby on ground that comes from outside (see dl2.h, "WORLD"). Included by dl2.c.
   How: the original asks for the block at a point in very few places (0:16EF and 17A3 walls, 184E floor, 18D7 ceiling, 1716 and 17C7 the sides of shots, 1646 the block itself). In the world these questions
   are answered from the callback; everything else (steps, speeds, slopes, landing on platforms, dropping through them, water) is done by the original with the answers.
   His room is a place far inside the original's 16 bit numbers, its camera follows him by itself, its own drawing of the room and its enemies are left out (0:11D7). */
#define RM 0x2000                /* where in the original's numbers he is put */
#define WTOL 7                   /* pixels he steps up or down on the ground without jumping: steps of a third of a block, gentle slopes */
#define NOY 0x7FFFFFFF
#ifndef DL2_FIRST_ROOM
#define DL2_FIRST_ROOM 0x48D3     /* the record of the game's first room (bank 8); only his pictures and the panel are used of it */
#endif
static const Dl2Ground *ground(Dl2 *d,s32 bx,s32 by){
  int i=(int)((bx*7+by*13)&63); Dl2GCache *c=&d->gc[i];
  if(!c->ok||c->bx!=bx||c->by!=by){ dl_zero(&c->g,sizeof c->g); c->bx=bx; c->by=by; c->ok=1; if(d->solid) d->solid(d->suser,bx,by,&c->g); }
  return &c->g; }
static int height(int l,int r,s32 x){ int f=(int)(x&15),n; if(l==r) return l; n=(r-l)*(2*f+1); return l+(n>=0?n/32:-((-n+31)/32)); }      /* the original's own slopes: 0, 1 ... 15 and 15 ... 0 */
#define TOP(q,x,by) ((by)*16+16-height((q)->top_l,(q)->top_r,x))      /* first row of the ground */
#define BOT(q,x,by) ((by)*16+16-height((q)->bot_l,(q)->bot_r,x)-((q)->bot_l!=(q)->bot_r))      /* first row below it */
#define STEEP(l,r) ((l)-(r)==16||(r)-(l)==16)
static int in_solid(Dl2 *d,s32 x,s32 y){ const Dl2Ground *q=ground(d,x>>4,y>>4); return (q->solid||q->oneway)&&y>=TOP(q,x,y>>4)&&y<BOT(q,x,y>>4)?q->oneway==2?2:q->oneway?3:1:0; }
static int raw_at(Dl2 *d,s32 x,s32 y){ return in_solid(d,x,y)|(ground(d,x>>4,y>>4)->water?0x80:0); }
static int call(GB *g,int bank,u16 a){ u8 r[8],b=HR(0xFFA4),p=HR(0xFF9A); int i,ok; for(i=0;i<8;i++) r[i]=g->r[i]; HR(0xFFA4)=(u8)bank; ok=gb_call(g,bank,a,60000); for(i=0;i<8;i++) g->r[i]=r[i]; HR(0xFFA4)=b; HR(0xFF9A)=p; return ok; }

/* is he on the ground (or going up or down a slope)? */
#define UNDER under_of(S(0xA071),S(0xA050))
static int grounded(const GB *g){ return S(0xA04D)!=0&&S(0xA00F)==0&&S(0xA010)==0; }
/* the answer to a question: A and the carry, as the original's own routine leaves them; type = FF9E */
static int answer(GB *g,int type,int hit,int a){ HR(0xFF9E)=(u8)type; g->r[7]=(u8)a; g->r[6]=(u8)((g->r[6]&~0x10)|(hit?0x10:0)); g->pc=0x165B; return 1; }
/* a wall at this point? dir 1: he goes right. How far he has to be put back, as 17A3 and 16EF say it */
static int wall(Dl2 *d,GB *g,s32 x,s32 y,int dir){
  const Dl2Ground *q=ground(d,x>>4,y>>4),*n; s32 by=y>>4; int t=dir>0?q->top_l:q->top_r,b=dir>0?q->bot_l:q->bot_r,kirby=HR(0xFF9A)==0xA0; s32 feet=(s32)(S(0xA007)|S(0xA008)<<8)+d->orgy+UNDER,top=by*16+16-t,bot=by*16+16-b; int tol=0;
  if(!q->solid||q->oneway) return answer(g,0,0,0); if(STEEP(q->top_l,q->top_r)||STEEP(q->bot_l,q->bot_r)) return answer(g,4,0,0);      /* the original's own slopes are no walls, from no side */
  if(t<=b||y<top||y>=bot) return answer(g,0,0,0);
  if(kirby){ const Dl2Ground *u=ground(d,x>>4,by-1); int sl=q->top_l!=q->top_r||(S(0xA04D)>=4); tol=S(0xA04D)||sl?WTOL:0; if(u->solid&&!u->oneway&&(dir>0?u->bot_l:u->bot_r)==0&&(dir>0?u->top_l:u->top_r)>0) top=by*16-(dir>0?u->top_l:u->top_r); if(top>=feet-tol) return answer(g,1,0,0); }
  n=ground(d,(x>>4)-dir,by); if(n->solid&&!n->oneway&&(STEEP(n->top_l,n->top_r)||STEEP(n->bot_l,n->bot_r))) return answer(g,1,0,0); if(n->solid&&!n->oneway){ int nt=dir>0?n->top_r:n->top_l,nb=dir>0?n->bot_r:n->bot_l; if(y>=by*16+16-nt&&y<by*16+16-nb) return answer(g,1,0,0); }      /* already deep inside: the original does nothing then */
  return answer(g,1,1,dir>0?-(int)(x&15)-1:16-(int)(x&15)); }
/* the floor at this point (184E): A = how far down it is, less than 0 if the point is inside */
static int floor_at(Dl2 *d,GB *g,s32 x,s32 y){
  int kirby=HR(0xFF9A)==0xA0,gr=kirby&&grounded(g),k,type,water; s32 kx=(s32)(S(0xA004)|S(0xA005)<<8)+d->orgx,by=y>>4,s=NOY,off=x-kx; const Dl2Ground *q=ground(d,x>>4,by),*u; water=q->water?0x80:0;
  if((q->solid||q->oneway)&&(q->top_l||q->top_r)){ s=TOP(q,x,by); if(y>=BOT(q,x,by)) s=NOY; else if(kirby&&q->oneway&&d->drop&&s<d->dropy+8) s=NOY; }
  if(s!=NOY&&y>=s&&s==by*16){ u=ground(d,x>>4,by-1); if((u->solid||(u->oneway&&u->top_l!=u->top_r))&&u->bot_l==0&&u->bot_r==0&&(u->top_l||u->top_r)){ s=TOP(u,x,by-1); if(s==by*16-16&&height(u->top_l,u->top_r,x)==16){ if(u->top_l==u->top_r) { HR(0xFF9F)=(u8)(1|water); return answer(g,1,0,0); } } q=u; } }
  if(s==NOY&&gr){ int e; for(e=0;e<2&&s==NOY;e++){ const Dl2Ground *w=ground(d,x>>4,by+e); s32 t; if(!w->solid&&!w->oneway) continue; t=TOP(w,x,by+e); if(t<y||t>y+WTOL||(w->oneway&&d->drop&&t<d->dropy+8)) continue; s=t; q=w; } }      /* a gentle way or a small step down */
  if(s==NOY) { HR(0xFF9F)=(u8)water; return answer(g,0,0,0); }
  type=q->top_l<q->top_r?4:q->top_l>q->top_r?5:q->oneway==2?2:q->oneway?3:1;
  if(y<s&&type<4&&!gr){ HR(0xFF9F)=(u8)water; return answer(g,0,0,0); }                      /* above a flat one he is simply in the air */
  if(gr&&s<y-WTOL-1&&(q->oneway||q->top_l!=16||q->top_r!=16)) { HR(0xFF9F)=(u8)water; return answer(g,0,0,0); }
  if(kirby&&off&&type>=4&&!STEEP(q->top_l,q->top_r)){ type=1; if(y<s){ HR(0xFF9F)=(u8)water; return answer(g,0,0,0); } s=TOP(q,(off>0?(x&~15):(x|15)),s>=by*16?by:by-1); if(s>y) { HR(0xFF9F)=(u8)water; return answer(g,0,0,0); } }      /* one foot on a gentle slope: its edge counts. At 45 degrees the original reckons itself */
  k=(int)(s-1-y); HR(0xFF9F)=(u8)(type|water); return answer(g,type,1,k); }
/* the ceiling at this point (18D7): A = how far he has to come down */
static int ceil_at(Dl2 *d,GB *g,s32 x,s32 y){ s32 by=y>>4,b; const Dl2Ground *q=ground(d,x>>4,by),*u; int type;
  if(!q->solid||q->oneway||STEEP(q->top_l,q->top_r)) return answer(g,0,0,0); if(!STEEP(q->bot_l,q->bot_r)&&(y<TOP(q,x,by)||y>=BOT(q,x,by))) return answer(g,0,0,0); b=BOT(q,x,by);
  if(b==by*16+16){ u=ground(d,x>>4,by+1); if(u->solid&&!u->oneway&&height(u->top_l,u->top_r,x)==16){ b=BOT(u,x,by+1); if(b==by*16+32) return answer(g,1,0,0); q=u; } }
  type=HR(0xFF9A)==0xA0&&!STEEP(q->bot_l,q->bot_r)&&x!=(s32)(S(0xA004)|S(0xA005)<<8)+d->orgx?1:q->bot_l>q->bot_r?6:q->bot_l<q->bot_r?7:1; return answer(g,type,1,(int)(b-y)); }

/* things from outside that he may inhale: quiet objects of the original's, without a picture and their program held still; the test is its own (2588), and once caught its own program draws them in (3:4D9B) */
static int offer_page(const Dl2 *d,int p){ int i; for(i=0;i<DL2_MAXOFFER;i++) if(d->of[i].used&&d->of[i].page==p&&p) return i; return -1; }
static void offer_free(GB *g,Dl2Offer *o){ if(o->page&&S(o->page<<8)!=0xFF){ u8 h=g->r[4]; g->r[4]=o->page; call(g,HR(0xFFA4),0x0BBA); g->r[4]=h; } o->page=0; }
static void world_offers(Dl2 *d,GB *g){ int i; u8 r[8];
  for(i=0;i<DL2_MAXOFFER;i++){ Dl2Offer *o=&d->of[i]; s32 lx,ly,cx,cy; u16 p; if(!o->used||o->state) continue; lx=o->px-d->orgx; ly=o->py-d->orgy; cx=lx-(S(0xA004)|S(0xA005)<<8); cy=ly-(S(0xA007)|S(0xA008)<<8);
    if(cx<-120||cx>120||cy<-100||cy>100){ offer_free(g,o); continue; }
    if(!o->page){ int k; for(k=0;k<8;k++) r[k]=g->r[k]; g->r[7]=0x12; g->r[4]=0xA8; g->r[5]=0xB0; g->r[0]=(u8)(lx>>8); g->r[1]=(u8)lx; g->r[2]=(u8)(ly>>8); g->r[3]=(u8)ly; d->making=1; call(g,7,0x07C4); d->making=0; for(k=0;k<8;k++) g->r[k]=r[k]; o->page=W(0xDA4A); if(!o->page) continue; }
    p=(u16)(o->page<<8); S(p+0x19)|=0x20; S(p+0x1C)|=0x20; S(p+0x1F)|=0x20; S(p+0x15)=0xFF; S(p+0x60)=0; S(p+0x61)=0; S(p+0x4C)=10; S(p+0x5E)=o->hw; S(p+0x5F)=o->hh; S(p+4)=(u8)lx; S(p+5)=(u8)(lx>>8); S(p+7)=(u8)ly; S(p+8)=(u8)(ly>>8);
    if(S(0xA05D)!=0) continue;                                                              /* he does not breathe in */
    { int k,c; u8 f=HR(0xFF9A),b=HR(0xFFA4); for(k=0;k<8;k++) r[k]=g->r[k]; HR(0xFF9A)=o->page; HR(0xFFA4)=3; g->r[2]=o->page; W(0xDD29)=0x15; W(0xDD2A)=0x40; W(0xDD2C)=0; d->offering=i+1; gb_call(g,3,0x2588,60000); d->offering=0; c=g->r[6]&0x10; HR(0xFF9A)=f; HR(0xFFA4)=b; for(k=0;k<8;k++) g->r[k]=r[k]; if(c){ o->state=1; o->told=0; } } } }

/* the friend who waits there: his object is made at his place, asks its own question (1A:453C) and goes again, unless he has been taken: then it has put Kirby on him and gone by itself */
static void friend_met(Dl2 *d,GB *g){ int k; u8 r[8],f,b; u16 p; s32 lx,ly,cx,cy; if(!d->fr_id) return; lx=(d->fr_x>>8)-d->orgx; ly=(d->fr_y>>8)-d->orgy; cx=lx-(S(0xA004)|S(0xA005)<<8); cy=ly-(S(0xA007)|S(0xA008)<<8);
  if(cx<-64||cx>64||cy<-64||cy>64||!S(0xA04C)||d->leave||W(0xCD4D)){ d->fr_id=0; return; }
  for(k=0;k<8;k++) r[k]=g->r[k]; g->r[7]=0x1E; g->r[4]=0xA8; g->r[5]=0xB2; g->r[0]=(u8)(lx>>8); g->r[1]=(u8)lx; g->r[2]=(u8)(ly>>8); g->r[3]=(u8)ly; d->making=1; call(g,7,0x07C4); d->making=0; p=(u16)(W(0xDA4A)<<8);
  if(p){ f=HR(0xFF9A); b=HR(0xFFA4); S(p+0x15)=0xFF; S(p+0x5B)=(u8)d->fr_id; S(p+0x5E)=3; S(p+0x5F)=8; S(p+0x60)=0x0A; S(p+0x61)=0x40; S(p+3)=S(p+6)=0x80; S(p+4)=(u8)lx; S(p+5)=(u8)(lx>>8); S(p+7)=(u8)ly; S(p+8)=(u8)(ly>>8);
    HR(0xFF9A)=(u8)(p>>8); HR(0xFFA4)=0x1A; g->r[2]=(u8)(p>>8); gb_call(g,0x1A,0x453C,60000); HR(0xFF9A)=f; HR(0xFFA4)=b; if(S(p)==0xFF) d->fr_took=d->fr_id; else { g->r[4]=(u8)(p>>8); call(g,HR(0xFFA4),0x0BBA); } }
  for(k=0;k<8;k++) g->r[k]=r[k]; d->fr_id=0; }

/* once per frame, when the original's objects are through (0:11D7) */
static void world_work(Dl2 *d,GB *g){ int k; u8 r[8];
  if(d->todo){ int a=d->todo; d->todo=0; call(g,HR(0xFFA4),(u16)a); }
  world_offers(d,g); friend_met(d,g);
  if(d->hurt){ int last=d->hurt>999; if(last){ d->hurt=S(0xA04C); S(0xA054)=0; } if(!S(0xA054)&&S(0xA04C)){ u8 kp[4]; u16 p=0xB200; int own=S(p)!=0xFF; for(k=0;k<8;k++) r[k]=g->r[k]; kp[0]=S(p+0x60); kp[1]=HR(0xFF9A); S(p+0x60)=1; S(0xA044)=(u8)d->hurt; W(0xDD2B)=d->hurt_right?0:0xFF; g->r[2]=0xB2; g->r[0]=(u8)d->hurt; HR(0xFF9A)=0xB2; gb_call(g,-1,0x27D4,60000); HR(0xFF9A)=kp[1]; S(p+0x60)=kp[0]; for(k=0;k<8;k++) g->r[k]=r[k]; (void)own; } if(last) S(0xA04C)=0; d->hurt=0; }
  for(k=5;k<8;k++) if(d->take[k+11]){ d->take[k+11]=0; if(S((0xA0+k)<<8)!=0xFF){ int kd=S(((0xA0+k)<<8)+0x5A); if(kd!=6&&kd!=0x0A&&kd!=0x16){ int i; for(i=0;i<8;i++) r[i]=g->r[i]; g->r[4]=(u8)(0xA0+k); g->r[3]=7; g->r[0]=0x4C; g->r[1]=0x83; call(g,HR(0xFFA4),0x0849); for(i=0;i<8;i++) g->r[i]=r[i]; } } }      /* a shot has hit: it bursts as after any blow (2720) */
  if(d->give){ int st=S(0xA050); if(S(0xA05B)==d->give-1) d->give=0; else if(d->give_wait) d->give_wait--; else if((st==0||st==1)&&S(0xA04D)&&S(0xA051)!=1&&S(0xA051)!=3&&!(S(0xA051)>=9&&S(0xA051)<=0x0B)&&S(0xA04C)){      /* put into his mouth and swallowed, as after DOWN with something in it (1:777F) */
      S(0xA058)=(u8)(d->give-1); S(0xA059)=1; S(0xA05A)=0; S(0xA057)=0x80; S(0xA056)=1; for(k=0;k<8;k++) r[k]=g->r[k]; { static const u16 kSwallow[4]={0x777F,0x5220,0x66BD,0x725D}; int q=S(0xA071)&3; g->r[4]=0xA0; g->r[3]=q?2:1; g->r[0]=(u8)(kSwallow[q]>>8); g->r[1]=(u8)kSwallow[q]; } /* with a friend his own (2:5220, 66BD, 725D) */ call(g,HR(0xFFA4),0x0849); for(k=0;k<8;k++) g->r[k]=r[k]; d->give_wait=90; } } }

/* returns 1 if the hook is done */
static int world_pc(Dl2 *d,GB *g,u16 pc){ s32 x,y;
  switch(pc){
  case 0x606D: if(g->bank1==0x1E&&d->mute){ g->pc=0x165B; return 1; } return 0;
  case 0x4232: if(g->bank1==0x1F&&d->fight!=DL2_F_LOST){ g->pc=0x165B; return 1; } return 0;                     /* no music of his: only his own sounds, and the death tune when he dies */
  case 0x73A8: if(g->bank1==8) g->pc=0x73CA; return 1;                                   /* the picture's edge does not kill him */
  case 0x36DE: if(!d->thru){ d->thru=40; d->thruy=(s16)(S(0xA007)|S(0xA008)<<8); } return 0;      /* DOWN, and nothing but such a floor under him: he drops through it */
  case 0x11D7: world_work(d,g); g->pc=0x11E7; return 1; }                                 /* the room is not drawn, no enemies come */
  if(!d->solid) return 0;
  x=(s32)(g->r[0]<<8|g->r[1])+d->orgx; y=(s32)(g->r[2]<<8|g->r[3])+d->orgy;
  switch(pc){
  case 0x1646: HR(0xFF9C)=0; HR(0xFF9D)=0; g->r[4]=0xC9; g->r[5]=0; g->r[7]=(u8)raw_at(d,x,y); g->pc=0x165B; return 1;
  case 0x17A3: return wall(d,g,x,y,1);
  case 0x16EF: return wall(d,g,x,y,-1);
  case 0x17C7: return answer(g,0,in_solid(d,x,y)==1,-1);
  case 0x1716: return answer(g,0,in_solid(d,x,y)==1,1);
  case 0x184E: return floor_at(d,g,x,y);
  case 0x18D7: return ceil_at(d,g,x,y);
  case 0x36E6: d->asks=1; return 0;
  case 0x08F1: if(d->leave&&g->r[2]==0xA0) g->pc=0x08FA; return 0;                                      /* the last word of his door script takes him away: the original makes a new one for the next room. Here he stays, and only the script stops */
  case 0x1200: if(d->leave&&S(0xA082)==1){ S(0xA082)=0; d->leave=1000; } return 0;                    /* his door script is through (62D6): the original would leave the room now */
  case 0x2653: if(d->offering){ int p=d->of[d->offering-1].power; g->r[7]=(u8)(p<0?0xFF:p); } return 1;
  }
  return 0; }
static void start_floor(void *u,s32 x,s32 y,Dl2Ground *q){ (void)u; (void)x; if(y>=0){ q->solid=1; q->top_l=q->top_r=16; } }
void dl2_world(Dl2 *d,Dl2Solid f,void *user){ d->solid=f; d->suser=user; }
static void set16(GB *g,u16 a,int v){ if(a<0xC000){ S(a)=(u8)v; S(a+1)=(u8)(v>>8); } else { W(a)=(u8)v; W(a+1)=(u8)(v>>8); } }
/* he is moved by x to the right, y down (pixels), and keeps what he does. Far: the whole room has moved, and everything of his goes along */
void dl2_world_shift(Dl2 *d,s32 x,s32 y){ GB *g=&d->gb; if(!d->world||d->fight!=DL2_F_RUN) return; if(x>23||x<-23){ d->orgx+=x&~15; x&=15; } if(y>23||y<-23){ d->orgy+=y&~15; y&=15; }
  set16(g,0xA004,(S(0xA004)|S(0xA005)<<8)+(int)x); set16(g,0xA007,(S(0xA007)|S(0xA008)<<8)+(int)y); }
/* one of his scripts, by the original's own call */
static void his_script(Dl2 *d,int bank,u16 a){ GB *g=&d->gb; u8 r[8]; int k; for(k=0;k<8;k++) r[k]=g->r[k]; g->r[4]=0xA0; g->r[3]=(u8)bank; g->r[0]=(u8)(a>>8); g->r[1]=(u8)a; call(g,HR(0xFFA4),0x0849); for(k=0;k<8;k++) g->r[k]=r[k]; }
/* his door script 8:6282: 6345 lets the air out, 6318 spits; at 629A he goes in: there it ends, and he goes on as at the start of a new room (1:4047: by his form A051 to the script in which it stands) */
static void door_step(Dl2 *d){ GB *g=&d->gb; int p; if(!d->leave) return; p=S(0xA01A)<<8|S(0xA01B); if((!d->whole&&(S(0xA019)&0x1F)==8&&p>=0x629A&&p<0x62DB)||++d->leave>90){ his_script(d,1,0x4047); d->leave=0; } }
int dl2_world_door(Dl2 *d){ GB *g=&d->gb; if(!d->world||d->fight!=DL2_F_RUN||!S(0xA04C)) return 0; if(d->leave) return 1; d->leave=1; his_script(d,8,0x6282); return 1; }
static void world_before(Dl2 *d);
void dl2_world_put(Dl2 *d,s32 x,s32 y){ GB *g=&d->gb; int i; if(!d->world) return;
  while(d->leave&&d->fight==DL2_F_RUN){ world_before(d); gb_frame(g,0); door_step(d); } d->leave=0;
  if(d->over||d->fight!=DL2_F_RUN) dl2_retry(d);
  for(i=0;i<DL2_MAXOFFER;i++){ offer_free(g,&d->of[i]); dl_zero(&d->of[i],sizeof(Dl2Offer)); }
  x>>=8; y=(y>>8)-UNDER; set16(g,0xA004,RM+(int)(x&15)); set16(g,0xA007,RM+(int)(y&15));      /* the blocks' edges stay where they are: the original asks his own numbers on which half of a block he stands */
  S(0xA003)=S(0xA006)=0x80; set16(g,0xA00D,0); set16(g,0xA00F,0); S(0xA04D)=0; d->orgx=(x&~15)-RM; d->orgy=(y&~15)-RM;
  set16(g,0xDB51,RM-0x50); set16(g,0xDB53,RM-0x40); d->hurt=0; d->drop=0; d->thru=0; d->moved=0; d->fight=DL2_F_RUN; }
int dl2_world_hurt(Dl2 *d,int power,int from_right){ GB *g=&d->gb; if(!d->world||power<1||d->hurt||S(0xA054)||!S(0xA04C)) return 0; d->hurt=power>12?12:power; d->hurt_right=from_right; return 1; }
void dl2_world_health(Dl2 *d,int n){ GB *g=&d->gb; if(n<1){ if(d->world&&S(0xA04C)) d->hurt=1000; return; } if(n>12) n=12; if(dl2_friend(d)) S(0xA072)=(u8)((n+1)/2); else S(0xA04C)=(u8)n; }      /* 0: the last blow, taken in the next step */      /* with a friend it is the friend's, as on the original's panel; he has 6 */
int dl2_give(Dl2 *d,int power){ if(!d->world||power<0||power>=DL2_POWERS) return 0; if(d->give!=power+1){ d->give=power+1; d->give_wait=0; } return 1; }
int dl2_world_offer(Dl2 *d,int id,s32 x,s32 y,s32 hw,s32 hh,int power){ int i,f=-1; Dl2Offer *o; if(!d->world) return -1;
  for(i=0;i<DL2_MAXOFFER;i++){ if(d->of[i].used&&d->of[i].id==id) break; if(!d->of[i].used&&f<0) f=i; }
  if(i==DL2_MAXOFFER){ if(f<0) return -1; i=f; dl_zero(&d->of[i],sizeof(Dl2Offer)); d->of[i].used=1; d->of[i].id=id; }
  o=&d->of[i]; o->seen=1; if(o->state) return o->state; o->px=x>>8; o->py=y>>8; hw>>=8; hh>>=8; o->hw=(u8)(hw<2?2:hw>100?100:hw); o->hh=(u8)(hh<2?2:hh>100?100:hh); o->power=power; return 0; }
int dl2_world_pulls(const Dl2 *d,Dl2Pull *p,int max){ int i,k=0; for(i=0;i<DL2_MAXOFFER&&k<max;i++){ const Dl2Offer *o=&d->of[i]; if(!o->used||!o->state||(o->state==2&&o->told!=1)) continue; p[k].id=o->id; p[k].state=o->state; p[k].x=o->sx; p[k].y=o->sy; k++; } return k; }
int dl2_world_breath(const Dl2 *d){ const Dl2Latch *l=&d->shown; return d->world&&LA(0,0x5D)==0&&LA(0,0x4C); }
int dl2_world_guard(const Dl2 *d){ const Dl2Latch *l=&d->shown; return d->world&&(LA(0,0x5D)==1||LA(0,0x5D)==4||LA(0,0x54)); }
int dl2_world_shots(const Dl2 *d,Dl2Hazard *h,int max){ const Dl2Latch *l=&d->shown; int s,k=0; if(!d->world) return 0;
  for(s=16;s<19&&k<max;s++) if(LA(s,0)!=0xFF&&LA(s,0x4C)){ h[k].kind=(u8)kind_of(d,l,s); h[k].slot=(u8)s; h[k].damage=LA(s,0x4C); h[k].inhalable=0; h[k].bursts=LA(s,0x5A); h[k].hittable=0; h[k].hw=LA(s,0x39)*256; h[k].hh=LA(s,0x3A)*256; h[k].x=(L16(s,4)+d->orgx)*256+LA(s,3); h[k].y=(L16(s,7)+d->orgy)*256+LA(s,6); k++; }
  if(k<max&&((LA(0,0x5D)>=1&&LA(0,0x5D)<=3)||LA(0,0x5D)==5)&&LA(0,0x4C)){ h[k].kind=DL2_K_POWER; h[k].slot=0; h[k].damage=LA(0,0x62); h[k].inhalable=0; h[k].bursts=LA(0,0x5D); h[k].hittable=0; h[k].hw=l->h[0x22]*256; h[k].hh=l->h[0x23]*256; h[k].x=(L16(0,0x5E)+d->orgx)*256; h[k].y=(L16(0,0x60)+d->orgy)*256; k++; }      /* his body or what is before it: Burning and Stone (1), Parasol, Needle and Spark (2, 3), his breath of Ice (5) */
  return k; }
/* each dl2_step: before and after the frame */
static void world_before(Dl2 *d){ int i; d->asks=0; for(i=0;i<64;i++) d->gc[i].ok=0; }
static void world_after(Dl2 *d){ GB *g=&d->gb; int i,full; door_step(d); full=FULL_FORM(S(0xA051),S(0xA05B));
  for(i=5;i<8;i++) if(d->newobj[i+11]&&(S(((0xA0+i)<<8)+0x5A)-1u<2||S(((0xA0+i)<<8)+0x5A)==6||S(((0xA0+i)<<8)+0x5A)==0x1C)){ d->ev|=DL2_E_STAR; d->spat=10; } if(d->spat) d->spat--;
  if(full&&!d->last_mouth) d->ev|=DL2_E_INHALE; if(d->last_mouth&&!full) d->gone=8; if(d->gone&&!--d->gone&&!d->spat) d->ev|=DL2_E_SWALLOWED; d->last_mouth=(u8)full; if(d->thru&&(!--d->thru||(s16)(S(0xA007)|S(0xA008)<<8)>d->thruy+17||(d->thru<34&&S(0xA04D)))) d->thru=0;      /* his mouth is empty and no star has come out: swallowed */
  for(i=0;i<DL2_MAXOFFER;i++){ Dl2Offer *o=&d->of[i]; u16 p=(u16)(o->page<<8); if(!o->used) continue;
    if(o->state==1&&o->page&&S(p)!=0xFF){ o->sx=((s16)(S(p+4)|S(p+5)<<8)+d->orgx)*256; o->sy=((s16)(S(p+7)|S(p+8)<<8)+d->orgy)*256; }
    if(o->state==1&&(!o->page||S(p)==0xFF)){ o->state=2; o->page=0; o->told=0; }
    if(o->state==2&&o->told<9) o->told++;
    if(!o->seen&&o->state!=1){ offer_free(g,o); o->used=0; } o->seen=0; } }
int dl2_friend_meet(Dl2 *d,int friend_,s32 x,s32 y){ int k=d->fr_took; if(!d->world||friend_<1||friend_>=DL2_FRIENDS) return 0; d->fr_took=0; if(k) return 1; d->fr_id=friend_; d->fr_x=x; d->fr_y=y; return 0; }
int dl2_friend_group(const Dl2 *f,const Dl2Group *q){ return f->fr_page&&(q->pic>>8)==0x1E&&q->slot==slot_of_page(f->fr_page); }
static void still_floor(void *u,s32 x,s32 y,Dl2Ground *q){ const Dl2 *f=(const Dl2*)u; s32 t=f->fr_y>>8,top; (void)x; top=t-y*16; if(top<16){ q->solid=1; q->top_l=q->top_r=(s8)(16-(top<0?0:top)); } }      /* flat, everywhere as high as where he stands */
/* one of the original's routines with these numbers in its registers; afterwards they are as before */
static void with(GB *g,int bank,u16 a,int A,int bc,int de,int h,int l){ u8 r[8]; int k; for(k=0;k<8;k++) r[k]=g->r[k]; g->r[7]=(u8)A; g->r[0]=(u8)(bc>>8); g->r[1]=(u8)bc; g->r[2]=(u8)(de>>8); g->r[3]=(u8)de; g->r[4]=(u8)h; g->r[5]=(u8)l; call(g,bank,a); for(k=0;k<8;k++) g->r[k]=r[k]; }
/* one frame of a world, not looked at */
static void blind(Dl2 *d){ world_before(d); gb_frame(&d->gb,0); door_step(d); gb_audio(&d->gb,0,GB_ABUF); }
int dl2_friend_show(Dl2 *f,const Dl2 *from,int friend_,s32 x,s32 y){ GB *g=&f->gb; int i; u16 p; s32 lx,ly; if(!from->ok||!from->world||friend_<1||friend_>=DL2_FRIENDS) return 0;
  dl_copy(f,from,sizeof *f); g->watch=f->watch; g->watch_user=f; f->fr_page=0; f->fr_id=f->fr_took=0; f->ready.watch=f->watch; f->ready.watch_user=f; f->fr_x=x; f->fr_y=y; for(i=0;i<DL2_MAXOFFER;i++) dl_zero(&f->of[i],sizeof(Dl2Offer)); f->todo=f->leave=f->give=f->hurt=f->drop=f->thru=f->over=0;
  dl2_retry(f); f->fight=DL2_F_RUN; f->solid=still_floor; f->suser=f; dl2_world_put(f,x-56*256,y); for(i=0;i<4;i++) blind(f);
  lx=(x>>8)-f->orgx; ly=(y>>8)-8-f->orgy; with(g,7,0x07C4,0x1E,(int)lx,(int)ly,0xA8,0xB2); p=(u16)(W(0xDA4A)<<8); if(!p) return 0;
  /* his pictures, by the original's own request (43E4, worked off by 2422 as while the bag shakes), then his own program from where he has come down and waits (449C) */
  S(p+0x5B)=(u8)friend_; S(p+0x15)=0xFF; S(p+0x19)|=0x20; S(p+0x1C)|=0x20; S(p+0x1F)|=0x20; { u8 k=HR(0xFF9A); HR(0xFF9A)=(u8)(p>>8); with(g,0x1A,0x43E4,0,0,p,0,0); HR(0xFF9A)=k; } if(S(p+0x5B)!=friend_) return 0;
  for(i=0;i<60&&W(0xCD4D);i++){ f->todo=0x2422; blind(f); } if(W(0xCD4D)||S(p)!=0x1E) return 0;
  S(p+0x22)=0xFF; S(p+0x23)=0x0D;      /* how he is drawn: as his program says at its very beginning (432C: 17) */
  with(g,HR(0xFFA4),0x0849,0,0x449C,0x1A,p>>8,0); f->fr_page=(u8)(p>>8); return 1; }
int dl2_friend_lose(Dl2 *d,int from_right){ GB *g=&d->gb; if(!d->world||!dl2_friend(d)||S(0xA050)==0x0F||!S(0xA072)) return 0; S(0xA054)=0; d->hurt=12; d->hurt_right=from_right; return 1; }
void dl2_friend_set(Dl2 *d,int friend_,int health,int own){ GB *g=&d->gb; int i,x,y,safe=S(0xA054); if(!d->world||d->fight!=DL2_F_RUN||friend_<0||friend_>=DL2_FRIENDS) return;
  if(friend_!=dl2_friend(d)){ x=S(0xA004)|S(0xA005)<<8; y=(S(0xA007)|S(0xA008)<<8)+UNDER; d->mute=1;
    if(friend_){ S(0xA043)=(u8)friend_; his_script(d,2,0x7340); for(i=0;i<120&&(S(0xA050)==0x0F||i<4);i++) blind(d); }      /* the way onto him, as he gets one in his own game */
    else { S(0xA071)=0; S(0xA051)=S(0xA05B)==0xFF?0:S(0xA05B)==DL2_P_PARASOL?4:2; W(0xDEE3)=0; W(0xDEDF)&=(u8)~2; d->todo=0x3576; blind(d); for(i=0;i<60&&S(0xA064);i++) blind(d); d->todo=0x357F; blind(d); for(i=0;i<60&&S(0xA064);i++) blind(d); his_script(d,1,0x4047); for(i=0;i<4;i++) blind(d); }
    d->mute=0; S(0xA054)=(u8)safe; set16(g,0xA004,x); set16(g,0xA007,y-UNDER); set16(g,0xA00D,0); set16(g,0xA00F,0); d->moved=0; d->ev=0; d->last_power=(s8)S(0xA05B); }
  if(friend_) S(0xA072)=(u8)(health<1||health>6?6:health); if(own>0&&own<=12) S(0xA04C)=(u8)own; }
int dl2_start_world(Dl2 *d,const u8 *rom,u32 size){
  GB *g=&d->gb; int i; static const u16 kMore[]={0x11D7,0x1646,0x17A3,0x16EF,0x17C7,0x1716,0x184E,0x18D7,0x2653,0x36DE,0x36E6,0x08F1,0x606D}; if(!boot(d,rom,size)) return 0; for(i=0;i<13;i++) d->watch[kMore[i]>>3]|=(u8)(1<<(kMore[i]&7));
  g->r[3]=0xFF; call(g,0x1F,0x4232);                 /* the title's music ends, as the original ends it (number FF); from here on its music calls are left out */
  d->world=1; g->pc=0x40E8; if(!run_to(d,8,0x4107,0,600)) return 0;
  W(0xDB60)=0; W(0xDB61)=0; g->r[4]=(u8)(DL2_FIRST_ROOM>>8); g->r[5]=(u8)DL2_FIRST_ROOM; if(!run_to(d,0,0x1200,0,900)) return 0;            /* the game's first room, by its own record */
  for(i=0xA8;i<0xB3;i++) if(S(i<<8)!=0xFF){ g->r[4]=(u8)i; call(g,HR(0xFFA4),0x0BBA); }
  for(i=0;i<8;i+=2) set16(g,(u16)(0xDB45+i),i<4?0:0x7000); set16(g,0xDB3F,8); set16(g,0xDB41,8); set16(g,0xDB43,0x7098); set16(g,0xDB4D,0x7078); W(0xDB77)=0; W(0xDB64+0x13)=0;
  d->solid=start_floor; d->fight=DL2_F_RUN; dl2_world_put(d,0,0); for(i=0;i<120;i++){ world_before(d); gb_frame(g,0); } if(!run_to(d,0,0x1200,0,4)) return 0;
  d->solid=0; gb_audio(g,0,GB_ABUF); dl_copy(&d->ready,g,sizeof(GB)); d->ok=1; dl2_retry(d); d->fight=DL2_F_RUN; return 1; }
