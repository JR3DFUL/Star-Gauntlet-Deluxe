/* adv_idle.c - part of adv.c: one of the original's creatures as it is when nobody disturbs it (adv.h, adv_idle). The original's own program runs in a room of its own where it has that creature; what it draws is written down
   until it comes round again. Rooms, places and object numbers were found by letting the original run through its rooms. No picture is in here. */
static const struct { u8 power, type, screen, pos, wait, floats; u16 room; } kIdle[]={ {5,0x16,1,0x37,6,10,0x94}, {17,0x2D,1,0x37,6,0,0x94}, {20,0x37,1,0x37,4,8,0x113}, {23,0x28,1,0x37,20,14,0x46}, {22,0x4B,0,0,60,0,0} /* the turtle: after his fight */ };
static int idle_slot(const Adv *d,int type){ const NES *g=&d->n; int s; for(s=9;s<ADV_SLOTS;s++) if(W(0x6128+s)==type) return s; return -1; }
int adv_idle(Adv *d,const u8 *rom,u32 size,int power,AdvIdle *o){
  static AdvView v; NES *g=&d->n; int k,i,n,s,seen=0,y0=0,lo=0,hi=0,loop=0; u32 first[ADV_IDLE_POSES+1]; u16 at[ADV_IDLE_POSES+1]; int runs=0; u32 last=0; av_zero(o,sizeof *o);
  for(k=0;k<(int)(sizeof kIdle/sizeof *kIdle)&&kIdle[k].power!=power;k++) {} if(k==(int)(sizeof kIdle/sizeof *kIdle)) return 0;
  if(kIdle[k].room){ if(!boot(d,rom,size,0)) return 0; d->visit.name="a visit"; d->visit.room=kIdle[k].room; d->visit.screen=kIdle[k].screen; d->visit.pos=kIdle[k].pos; d->visit.level=-1; d->force=1; R(0x56A)=1; if(!arrive(d,600)) return 0;
    d->room=R(0x55E)|R(0x55F)<<8; av_copy(&d->ready,g,sizeof *g); av_copy(d->ready_page,d->page,sizeof d->page); d->ok=1; if(!adv_retry(d)) return 0; }
  else if(!adv_start_boss(d,rom,size,ADV_TURTLE,0)) return 0;
  for(n=0;n<900;n++){ const AdvGroup *q=0; int y; R(0x597)=R(0x596); if(kIdle[k].room) d->fight=ADV_F_WON; else if(d->fight==ADV_F_RUN) adv_hit_boss(d,1); adv_step(d,0,&v); if(!kIdle[k].room&&d->fight<ADV_F_WON) continue;
    s=idle_slot(d,kIdle[k].type); if(s<0){ if(seen) break; continue; } for(i=0;i<v.ngroup;i++) if(v.group[i].slot==s&&!v.group[i].back) q=&v.group[i]; if(!q){ if(seen) break; continue; } if(!seen&&kIdle[k].room){ s32 kx,ky; adv_kirby_at(d,&kx,&ky); adv_outside(d,1,kx,ky); } /* he stays where he is, so the picture does too */ i=(q->x-v.cam_x)>>8; y=(q->y-v.cam_y)>>8; if(i+q->minx<9||i+q->maxx>247||y+q->miny<1||y+q->maxy>=ADV_PIC_H){ if(o->steps) break; continue; } /* it leaves the picture */ if(seen++<kIdle[k].wait) continue;
    if(!runs&&!last){ last=q->hash; continue; } if(!runs&&q->hash==last) continue;      /* from the beginning of a pose on */
    if(q->hash!=last||!runs){ last=q->hash; if(runs>1&&!loop){ /* the same two poses as at the beginning: once round */ if(first[0]==first[runs-1]&&q->hash==first[1]){ loop=at[runs-1]; break; } } if(runs>=ADV_IDLE_POSES) break; first[runs]=q->hash; at[runs++]=(u16)o->steps; }
    if(o->steps>=ADV_IDLE_STEPS) break; for(i=0;i<o->poses&&o->g[i].hash!=q->hash;i++) {} if(i==o->poses){ av_copy(&o->g[i],q,sizeof *q); if(!i) av_copy(o->obj,v.obj,sizeof o->obj); if(q->maxy>o->low||!i) o->low=q->maxy; o->poses++; }
    y=q->y>>8; if(!o->steps) y0=lo=hi=y; if(y<lo) lo=y; if(y>hi) hi=y; o->pose[o->steps]=(u8)i; y-=y0; o->up[o->steps]=(s8)(y<-100?-100:y>100?100:y); o->steps++; }
  if(loop) o->steps=loop; if(!o->steps) return 0; if(hi-lo>20) for(i=0;i<o->steps;i++) o->up[i]=0;      /* it leaps or flies off: here it does so on the spot */
  else for(i=0;i<o->steps;i++) o->up[i]=(s8)(o->up[i]+y0-hi); o->power=power; o->floats=kIdle[k].floats; return 1; }
