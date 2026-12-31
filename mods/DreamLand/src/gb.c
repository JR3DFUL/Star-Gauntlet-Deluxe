/* gb.c - see gb.h */
#include "gb.h"
#ifdef GB_LAB
extern void gb_lab_write(GB *g, u16 a, u8 v);
extern void gb_lab_read(GB *g, u16 a);
#endif
enum { rB, rC, rD, rE, rH, rL, rF, rA };
enum { FZ=0x80, FN=0x40, FH=0x20, FC=0x10 };
enum { IVBL=1, ISTAT=2, ITIM=4, ISER=8, IJOY=16 };

static void gb_zero(void *p, u32 n){ volatile u8 *b=(volatile u8*)p; while(n--) *b++=0; }

/* ---------------------------------------------------------------- sound */
static const u8 kDuty[4]={0x01,0x81,0x87,0x7E};     /* bit 7 = step 0 */
static s32 ch_period(const GB *g,int c){
  static const u8 div[8]={8,16,32,48,64,80,96,112};
  if(c<2) return (2048-g->ch[c].freq)*4;
  if(c==2) return (2048-g->ch[c].freq)*2;
  return (s32)div[g->nr[0x12]&7]<<(g->nr[0x12]>>4);
}
static int ch_level(const GB *g,int c){             /* digital 0..15 */
  const GBch *h=&g->ch[c]; if(!h->on) return 0;
  if(c<2) return (kDuty[g->nr[c?6:1]>>6]>>(7-h->duty_pos)&1)?h->vol:0;
  if(c==2){ int s=g->nr[0x0C]>>5&3; return s?h->wave_buf>>(s-1):0; }
  return (h->lfsr&1)?0:h->vol;
}
static void ch_step(GB *g,int c){
  GBch *h=&g->ch[c];
  if(c<2) h->duty_pos=(h->duty_pos+1)&7;
  else if(c==2){ u8 b; h->duty_pos=(h->duty_pos+1)&31; b=g->nr[0x20+(h->duty_pos>>1)]; h->wave_buf=(h->duty_pos&1)?b&15:b>>4; }
  else if((g->nr[0x12]>>4)<14){ u16 x=(h->lfsr^h->lfsr>>1)&1; h->lfsr=(u16)(h->lfsr>>1|x<<14); if(g->nr[0x12]&8) h->lfsr=(u16)((h->lfsr&~0x40)|x<<6); }
}
static void apu_run(GB *g){                         /* catches up apu_pend clocks */
  u32 left=g->apu_pend; g->apu_pend=0;
#ifdef GB_BLIND
  return;
#endif
  while(left){
    s32 n=g->smp_left<(s32)left?g->smp_left:(s32)left; int c;
    if(g->apu_on) for(c=0;c<4;c++){
      GBch *h=&g->ch[c]; s32 t=n,sum=0; u8 pan=g->nr[0x15];
      if(!h->dac) continue;
      if(!h->on) sum=-15*n;
      else { int lv=2*ch_level(g,c)-15;
        while(t>=h->timer){ sum+=lv*h->timer; t-=h->timer; ch_step(g,c); h->timer=ch_period(g,c); lv=2*ch_level(g,c)-15; }
        h->timer-=t; sum+=lv*t; }
      if(pan>>(4+c)&1) g->acc_l+=sum*((g->nr[0x14]>>4&7)+1);
      if(pan>>c&1)     g->acc_r+=sum*((g->nr[0x14]&7)+1);
    }
    left-=n; g->smp_left-=n;
    if(!g->smp_left){                               /* one output sample: mean over its clocks, then the output capacitor */
      s64 l=((s64)g->acc_l*30<<16)/g->smp_len, r=((s64)g->acc_r*30<<16)/g->smp_len, ol=l-g->cap_l, or=r-g->cap_r; u32 k;
      g->cap_l+=ol*240>>16; g->cap_r+=or*240>>16; ol>>=16; or>>=16;
      if(ol>32767)ol=32767; if(ol<-32768)ol=-32768; if(or>32767)or=32767; if(or<-32768)or=-32768;
      if(g->aw-g->ar>=GB_ABUF) g->ar++;             /* nobody fetches: oldest goes */
      k=g->aw++&(GB_ABUF-1); g->abuf[k][0]=(s16)ol; g->abuf[k][1]=(s16)or;
      g->acc_l=g->acc_r=0; g->smp_len=(s32)((g->smp_num+g->smp_rem)/g->smp_den); g->smp_rem=(g->smp_num+g->smp_rem)%g->smp_den; g->smp_left=g->smp_len;
    }
  }
}
static u16 sweep_calc(GB *g){
  GBch *h=&g->ch[0]; u16 d=h->sweep_f>>(g->nr[0]&7), f;
  if(g->nr[0]&8){ f=h->sweep_f-d; h->neg_used=1; } else f=h->sweep_f+d;
  if(f>2047) h->on=0; return f;
}
static const u8 kLenReg[4]={0x04,0x09,0x0E,0x13};
static void apu_len(GB *g){ int c; for(c=0;c<4;c++) if((g->nr[kLenReg[c]]&0x40)&&g->ch[c].len&&!--g->ch[c].len) g->ch[c].on=0; }
static void apu_seq(GB *g){                         /* 512 Hz */
  int c; if(!g->apu_on) return; apu_run(g);
  if(!(g->seq&1)) apu_len(g);
  if((g->seq&3)==2){ GBch *h=&g->ch[0]; if(h->sweep_t&&!--h->sweep_t){ int p=g->nr[0]>>4&7; h->sweep_t=p?p:8;
      if(h->sweep_on&&p){ u16 f=sweep_calc(g); if(f<2048&&(g->nr[0]&7)){ h->sweep_f=h->freq=f; sweep_calc(g); } } } }
  if(g->seq==7) for(c=0;c<4;c++) if(c!=2){ GBch *h=&g->ch[c]; u8 e=g->nr[c==0?2:c==1?7:0x11];
      if((e&7)&&h->env_t&&!--h->env_t){ h->env_t=e&7; if(e&8){ if(h->vol<15)h->vol++; } else if(h->vol)h->vol--; } }
  g->seq=(g->seq+1)&7;
}
static u8 apu_read(GB *g,u8 a){                     /* a = 0..2F for FF10.. */
  static const u8 m[0x20]={0x80,0x3F,0x00,0xFF,0xBF, 0xFF,0x3F,0x00,0xFF,0xBF, 0x7F,0xFF,0x9F,0xFF,0xBF, 0xFF,0xFF,0x00,0x00,0xBF, 0,0,0x70,
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
  if(a==0x16){ int c; u8 v=0x70|g->apu_on<<7; apu_run(g); for(c=0;c<4;c++) v|=g->ch[c].on<<c; return v; }
  if(a>=0x20){ if(g->ch[2].on){ apu_run(g); return g->nr[0x20+(g->ch[2].duty_pos>>1)]; } return g->nr[a]; }
  return g->nr[a]|m[a];
}
static void apu_write(GB *g,u8 a,u8 v){
  int c; apu_run(g);
  if(a>=0x20){ g->nr[a]=v; return; }
  if(a==0x16){ if(!(v&0x80)&&g->apu_on){ int i; for(i=0;i<0x16;i++) g->nr[i]=0; for(c=0;c<4;c++){ u16 l=g->ch[c].len; gb_zero(&g->ch[c],sizeof(GBch)); g->ch[c].len=l; } g->apu_on=0; }
    else if((v&0x80)&&!g->apu_on){ g->apu_on=1; g->seq=0; } return; }
  if(!g->apu_on){ if(a==1||a==6) g->ch[a==6].len=64-(v&63); else if(a==0x0B) g->ch[2].len=256-v; else if(a==0x10) g->ch[3].len=64-(v&63); return; }
  { u8 old=g->nr[a]; if(a<0x20) g->nr[a]=v;
  switch(a){
    case 0x00: if((old&8)&&!(v&8)&&g->ch[0].neg_used) g->ch[0].on=0; break;
    case 0x01: g->ch[0].len=64-(v&63); break;
    case 0x06: g->ch[1].len=64-(v&63); break;
    case 0x0B: g->ch[2].len=256-v; break;
    case 0x10: g->ch[3].len=64-(v&63); break;
    case 0x02: case 0x07: case 0x11: c=a==2?0:a==7?1:3; g->ch[c].dac=(v&0xF8)!=0; if(!g->ch[c].dac) g->ch[c].on=0; break;
    case 0x0A: g->ch[2].dac=v>>7; if(!(v&0x80)) g->ch[2].on=0; break;
    case 0x03: case 0x08: case 0x0D: c=a==3?0:a==8?1:2; g->ch[c].freq=(g->ch[c].freq&0x700)|v; break;
    case 0x04: case 0x09: case 0x0E: case 0x13: { GBch *h; c=a==4?0:a==9?1:a==0xE?2:3; h=&g->ch[c];
      if(c<3) h->freq=(h->freq&0xFF)|(v&7)<<8;
      if((g->seq&1)&&(v&0x40)&&!(old&0x40)&&h->len){ if(!--h->len&&!(v&0x80)) h->on=0; }
      if(v&0x80){ u8 e; h->on=h->dac; if(!h->len){ h->len=c==2?256:64; if((g->seq&1)&&(v&0x40)) h->len--; }
        h->timer=ch_period(g,c); if(c==2){ h->duty_pos=0; h->timer+=6; }
        if(c!=2){ e=g->nr[c==0?2:c==1?7:0x11]; h->vol=e>>4; h->env_t=(e&7)?(e&7):8; }
        if(c==3) h->lfsr=0x7FFF;
        if(c==0){ int p=g->nr[0]>>4&7; h->sweep_f=h->freq; h->sweep_t=p?p:8; h->sweep_on=p||(g->nr[0]&7); h->neg_used=0; if(g->nr[0]&7) sweep_calc(g); } }
      break; }
  } }
}
int gb_audio(GB *g,s16 *out,int max){ int n=0; apu_run(g); while(n<max&&g->ar!=g->aw){ if(out){ out[2*n]=g->abuf[g->ar&(GB_ABUF-1)][0]; out[2*n+1]=g->abuf[g->ar&(GB_ABUF-1)][1]; } g->ar++; n++; } return n; }
void gb_audio_60hz(GB *g,int on){ if(on){ g->smp_num=GB_CYC_FRAME; g->smp_den=800; } else { g->smp_num=4194304; g->smp_den=48000; } g->smp_rem=0; }

/* ---------------------------------------------------------------- picture */
static void stat_update(GB *g){                     /* the STAT interrupt fires when the OR of its sources rises */
  u8 l=0; if(!(g->lcdc&0x80)){ g->statline=0; return; }
  if(g->ly_reg==g->lyc) g->stat|=4; else g->stat&=~4;
  if((g->stat&0x40)&&(g->stat&4)) l=1;
  if((g->stat&0x20)&&(g->mode==2||(g->mode==1&&g->ly==144&&g->dot<4))) l=1;
  if((g->stat&0x10)&&g->mode==1) l=1;
  if((g->stat&0x08)&&g->mode==0) l=1;
  if(l&&!g->statline) g->iflag|=ISTAT; g->statline=l;
}
static void line_sprites(GB *g){
  int i,j,h=(g->lcdc&4)?16:8; g->nspr=0;
  for(i=0;i<40&&g->nspr<10;i++){ int y=g->ly+16-g->oam[i*4]; if(y>=0&&y<h){ for(j=g->nspr++; j>0&&g->oam[g->spr[j-1]*4+1]>g->oam[i*4+1]; j--) g->spr[j]=g->spr[j-1]; g->spr[j]=(u8)i; } }
}
static void draw_to(GB *g,s32 end){                 /* pixels px..end-1 of line ly with the registers of now */
  int ly=g->ly; if(end>GB_W) end=GB_W;
#ifdef GB_BLIND      /* tools only: neither picture nor sound, the program itself sees nothing of it */
  if(g->px<end) g->px=end; return;
#endif
  for(;g->px<end;g->px++){
    int x=g->px,i,c=0,win=0,who=GB_L_BG; u8 sh; 
    if(g->lcdc&1){ u32 map,t; int mx,my; u8 id;
      if((g->lcdc&0x20)&&g->wy_hit&&g->wx<=166&&x+7>=g->wx){ win=1; g->win_drawn=1; map=(g->lcdc&0x40)?0x1C00:0x1800; mx=x+7-g->wx; my=g->wline; who=GB_L_WIN; }
      else { map=(g->lcdc&8)?0x1C00:0x1800; mx=(x+g->scx)&255; my=(ly+g->scy)&255; }
      id=g->vram[map+(my>>3)*32+(mx>>3)]; t=(g->lcdc&0x10)?id*16u:0x1000u+(u32)((s8)id*16); t+=(my&7)*2;
      c=(g->vram[t]>>(7-(mx&7))&1)|(g->vram[t+1]>>(7-(mx&7))&1)<<1; }
    (void)win; sh=g->bgp>>(c*2)&3;
    if(g->lcdc&2) for(i=0;i<g->nspr;i++){ const u8 *o=&g->oam[g->spr[i]*4]; int sx=x+8-o[1],sy,sc; u32 t; if(sx<0||sx>7) continue;
      sy=ly+16-o[0]; t=o[2]; if(g->lcdc&4){ if(o[3]&0x40) sy=15-sy; t&=0xFE; } else if(o[3]&0x40) sy=7-sy; sy&=15; t=t*16+sy*2; if(!(o[3]&0x20)) sx=7-sx;
      sc=(g->vram[t]>>sx&1)|(g->vram[t+1]>>sx&1)<<1; if(!sc) continue;
      if(!(o[3]&0x80)||!c){ sh=((o[3]&0x10)?g->obp1:g->obp0)>>(sc*2)&3; who=GB_L_SPR+g->spr[i]; } break; }
    if(g->lcd_first){ sh=0; who=GB_L_BG; }
    g->fb[ly][x]=sh; g->layer[ly][x]=(u8)who;
  }
}
static void ppu_sync(GB *g){ if(g->mode==3) draw_to(g,g->dot-92); }   /* before a register or VRAM changes in mode 3 */
static void ppu_mode(GB *g,int m){ g->mode=(u8)m; g->stat=(u8)((g->stat&~3)|m); }
static void ppu_tick(GB *g){                        /* 4 dots */
  if(!(g->lcdc&0x80)) return;
  g->dot+=4;
  switch(g->mode){
  case 2: if(g->dot<80) return; { int i,p=0; u8 seen=0xFF; line_sprites(g); if(g->wy==g->ly) g->wy_hit=1;
      g->line[g->ly].scx=g->scx; g->line[g->ly].scy=g->scy; g->line[g->ly].lcdc=g->lcdc; g->line[g->ly].bgp=g->bgp; g->line[g->ly].obp0=g->obp0; g->line[g->ly].obp1=g->obp1; g->line[g->ly].wx=g->wx; g->line[g->ly].wy=g->wy;
      if(g->lcdc&2) for(i=0;i<g->nspr;i++){ u8 x=g->oam[g->spr[i]*4+1],tx=(u8)((x+g->scx)>>3); int k=5-((x+g->scx)&7); p+=6; if(tx!=seen&&k>0) p+=k; seen=tx; }
      g->m3len=80+172+(g->scx&7)+p; g->px=0; g->win_drawn=0; ppu_mode(g,3); stat_update(g); } return;
  case 3: if(g->dot<g->m3len) return; draw_to(g,GB_W); if(g->win_drawn) g->wline++; ppu_mode(g,0); stat_update(g); return;
  case 0: if(g->dot<456) return; g->dot-=456; g->ly_reg=++g->ly;
      if(g->ly==144){ ppu_mode(g,1); g->iflag|=IVBL; g->vblank_seen=1; g->lcd_first=0; } else ppu_mode(g,2); stat_update(g); return;
  case 1: if(g->ly==144&&g->dot==4) stat_update(g);
      if(g->ly==153&&g->dot==4){ g->ly_reg=0; stat_update(g); }
      if(g->dot<456) return; g->dot-=456;
      if(g->ly==153){ g->ly=g->ly_reg=0; g->wline=0; g->wy_hit=0; ppu_mode(g,2); } else g->ly_reg=++g->ly; stat_update(g); return;
  }
}

/* ---------------------------------------------------------------- bus */
static u8 bus_read(GB *g,u16 a);
static void timer_sig(GB *g,u16 od,u8 ot,u16 nd,u8 nt){ static const u8 b[4]={9,3,5,7};
  if(((ot&4)&&(od>>b[ot&3]&1))&&!((nt&4)&&(nd>>b[nt&3]&1))){ if(!++g->tima) g->tima_reload=1; } }
static void tick(GB *g){                            /* one machine cycle = 4 clocks */
  u16 od=g->div; g->cycles+=4; g->frame_cyc+=4; g->apu_pend+=4;
  if(g->tima_reload==1){ g->tima=g->tma; g->iflag|=ITIM; g->tima_reload=0; }
  g->div=(u16)(od+4); if(g->tac&4) timer_sig(g,od,g->tac,g->div,g->tac);
  if((od&0x1000)&&!(g->div&0x1000)) apu_seq(g);
  if(g->dma_on){ if(g->dma_on==2) g->dma_on=1; else { g->oam[g->dma_pos]=bus_read(g,(u16)((g->dma<<8)+g->dma_pos)); if(++g->dma_pos==160) g->dma_on=0; } }
  ppu_tick(g);
}
static u8 joy_read(const GB *g){ u8 v=0x0F; if(!(g->joyp&0x10)) v&=~(g->buttons>>4); if(!(g->joyp&0x20)) v&=~(g->buttons&15); return 0xC0|(g->joyp&0x30)|(v&15); }
static void joy_set(GB *g,u8 joyp,u8 btn){ u8 o=joy_read(g)&15,n; g->joyp=joyp; g->buttons=btn; n=joy_read(g)&15; if(o&~n) g->iflag|=IJOY; }
static u8 io_read(GB *g,u8 a){
  if(a>=0x10&&a<0x40) return apu_read(g,a-0x10);
  switch(a){
    case 0x00: return joy_read(g); case 0x02: return g->io[2]|0x7E; case 0x04: return g->div>>8; case 0x05: return g->tima; case 0x06: return g->tma; case 0x07: return g->tac|0xF8;
    case 0x0F: return g->iflag|0xE0; case 0x40: return g->lcdc; case 0x41: return g->stat|0x80; case 0x42: return g->scy; case 0x43: return g->scx; case 0x44: return g->ly_reg; case 0x45: return g->lyc;
    case 0x46: return g->dma; case 0x47: return g->bgp; case 0x48: return g->obp0; case 0x49: return g->obp1; case 0x4A: return g->wy; case 0x4B: return g->wx; case 0x01: return g->io[1];
  } return 0xFF;
}
static void io_write(GB *g,u8 a,u8 v){
  if(a>=0x10&&a<0x40){ apu_write(g,a-0x10,v); return; }
  if(a>=0x40&&a<=0x4B) ppu_sync(g);
  switch(a){
    case 0x00: joy_set(g,v&0x30,g->buttons); break;
    case 0x01: g->io[1]=v; break; case 0x02: g->io[2]=v&0x81; break;       /* no link partner */
    case 0x04: { u16 od=g->div; g->div=0; timer_sig(g,od,g->tac,0,g->tac); if(od&0x1000) apu_seq(g); } break;
    case 0x05: if(g->tima_reload) g->tima_reload=0; g->tima=v; break;
    case 0x06: g->tma=v; break;
    case 0x07: { u8 o=g->tac; g->tac=v&7; timer_sig(g,g->div,o,g->div,g->tac); } break;
    case 0x0F: g->iflag=v&31; break;
    case 0x40: { u8 o=g->lcdc; g->lcdc=v;
        if((o&0x80)&&!(v&0x80)){ g->ly=g->ly_reg=0; g->dot=0; ppu_mode(g,0); g->statline=0; }
        else if(!(o&0x80)&&(v&0x80)){ g->ly=g->ly_reg=0; g->dot=4; g->wline=0; g->wy_hit=0; g->lcd_first=1; g->px=0; ppu_mode(g,2); stat_update(g); } } break;
    case 0x41: g->stat=(u8)((g->stat&0x87)|(v&0x78)); stat_update(g); break;
    case 0x42: g->scy=v; break; case 0x43: g->scx=v; break; case 0x45: g->lyc=v; stat_update(g); break;
    case 0x46: g->dma=v; g->dma_on=2; g->dma_pos=0; break;
    case 0x47: g->bgp=v; break; case 0x48: g->obp0=v; break; case 0x49: g->obp1=v; break;
    case 0x4A: g->wy=v; if(g->mode!=1&&v==g->ly) g->wy_hit=1; break; case 0x4B: g->wx=v; break;
  }
}
static u32 rom_off(const GB *g,u16 a){ u32 b; if(a<0x4000) b=g->mode1?(u32)g->bank2<<5:0; else b=(u32)g->bank2<<5|g->bank1; return ((b<<14)|(a&0x3FFF))&(g->rom_size-1); }
u8 gb_peek(const GB *g,u16 a){ if(a>=0xFF00&&a<0xFF80) return io_read((GB*)g,(u8)a);
  if(a<0x8000) return g->rom[rom_off(g,a)]; if(a<0xA000) return g->vram[a&0x1FFF]; if(a<0xC000) return 0xFF; if(a<0xFE00) return g->wram[a&0x1FFF]; if(a<0xFEA0) return g->oam[a-0xFE00]; if(a<0xFF00) return 0; if(a<0xFFFF) return g->hram[a&0x7F]; return g->ie; }
void gb_poke(GB *g,u16 a,u8 v){ if(a<0x8000) return; if(a<0xA000) g->vram[a&0x1FFF]=v; else if(a<0xC000) return; else if(a<0xFE00) g->wram[a&0x1FFF]=v; else if(a<0xFEA0) g->oam[a-0xFE00]=v; else if(a>=0xFF80&&a<0xFFFF) g->hram[a&0x7F]=v; }
static u8 bus_read(GB *g,u16 a){
#ifdef GB_LAB
  gb_lab_read(g,a);
#endif
  if(a<0x8000) return g->rom[rom_off(g,a)];
  if(a<0xA000) return g->mode==3?0xFF:g->vram[a&0x1FFF];
  if(a<0xC000) return 0xFF;
  if(a<0xFE00) return g->wram[a&0x1FFF];
  if(a<0xFEA0) return (g->mode>=2||g->dma_on)?0xFF:g->oam[a-0xFE00];
  if(a<0xFF00) return 0;
  if(a<0xFF80) return io_read(g,(u8)a);
  return a==0xFFFF?g->ie:g->hram[a&0x7F];
}
static void bus_write(GB *g,u16 a,u8 v){
#ifdef GB_LAB
  gb_lab_write(g,a,v);
#endif
  if(a<0x8000) switch(a>>13){ case 0: g->ramen=(v&15)==10; return; case 1: g->bank1=(v&31)?(v&31):1; return; case 2: g->bank2=v&3; return; default: g->mode1=v&1; return; }
  if(a<0xA000){ if(g->mode==3){ g->lost_vram++; return; } g->vram[a&0x1FFF]=v; return; }
  if(a<0xC000) return;
  if(a<0xFE00){ g->wram[a&0x1FFF]=v; return; }
  if(a<0xFEA0){ if(g->mode>=2||g->dma_on){ g->lost_oam++; return; } g->oam[a-0xFE00]=v; return; }
  if(a<0xFF00) return;
  if(a<0xFF80){ io_write(g,(u8)a,v); return; }
  if(a==0xFFFF) g->ie=v; else g->hram[a&0x7F]=v;
}

/* ---------------------------------------------------------------- processor */
#define R g->r
static u8 rd(GB *g,u16 a){ tick(g); return bus_read(g,a); }
static void wr(GB *g,u16 a,u8 v){ tick(g); bus_write(g,a,v); }
static u8 imm(GB *g){ return rd(g,g->pc++); }
static u16 imm16(GB *g){ u8 l=imm(g); return (u16)(l|imm(g)<<8); }
static u16 rr(GB *g,int p){ return p==3?g->sp:(u16)(R[p*2]<<8|R[p*2+1]); }
static void srr(GB *g,int p,u16 v){ if(p==3) g->sp=v; else { R[p*2]=(u8)(v>>8); R[p*2+1]=(u8)v; } }
static void push(GB *g,u16 v){ wr(g,--g->sp,(u8)(v>>8)); wr(g,--g->sp,(u8)v); }
static u16 pop(GB *g){ u8 l=rd(g,g->sp++); return (u16)(l|rd(g,g->sp++)<<8); }
static u8 r8(GB *g,int i){ return i==6?rd(g,rr(g,2)):R[i]; }
static void s8r(GB *g,int i,u8 v){ if(i==6) wr(g,rr(g,2),v); else R[i]=v; }
static int cond(GB *g,int c){ u8 f=R[rF]; switch(c){ case 0: return !(f&FZ); case 1: return f&FZ; case 2: return !(f&FC); } return f&FC; }
static void alu(GB *g,int op,u8 v){ int a=R[rA],c=(R[rF]&FC)?1:0,r; u8 f=0;
  switch(op){
    case 0: c=0; case 1: r=a+v+c; f=((a&15)+(v&15)+c>15?FH:0)|(r>255?FC:0); R[rA]=(u8)r; break;
    case 2: case 7: c=0; case 3: r=a-v-c; f=FN|((a&15)-(v&15)-c<0?FH:0)|(r<0?FC:0); if(op!=7) R[rA]=(u8)r; break;
    case 4: r=R[rA]=a&v; f=FH; break; case 5: r=R[rA]=a^v; break; default: r=R[rA]=a|v; break; }
  R[rF]=f|((r&255)?0:FZ); }
static u8 rot(GB *g,int op,u8 v){ int c=(R[rF]&FC)?1:0,o; u8 r;                /* RLC RRC RL RR SLA SRA SWAP SRL */
  switch(op){ case 0: o=v>>7; r=(u8)(v<<1|o); break; case 1: o=v&1; r=(u8)(v>>1|o<<7); break; case 2: o=v>>7; r=(u8)(v<<1|c); break; case 3: o=v&1; r=(u8)(v>>1|c<<7); break;
    case 4: o=v>>7; r=(u8)(v<<1); break; case 5: o=v&1; r=(u8)(v>>1|(v&0x80)); break; case 6: o=0; r=(u8)(v<<4|v>>4); break; default: o=v&1; r=v>>1; break; }
  R[rF]=(r?0:FZ)|(o?FC:0); return r; }
static void exec(GB *g){
  u8 op=imm(g); int x=op>>6,y=op>>3&7,z=op&7,p=y>>1,q=y&1; u16 t; u8 v;
  if(g->haltbug){ g->haltbug=0; g->pc--; }
  if(x==1){ if(op==0x76){ if(!g->ime&&(g->ie&g->iflag&31)) g->haltbug=1; else g->halted=1; } else s8r(g,y,r8(g,z)); return; }
  if(x==2){ alu(g,y,r8(g,z)); return; }
  if(x==0) switch(z){
    case 0: if(y==0) return; if(y==1){ t=imm16(g); wr(g,t,(u8)g->sp); wr(g,(u16)(t+1),(u8)(g->sp>>8)); return; }
      if(y==2){ g->pc++; g->div=0; g->halted=1; return; }                      /* STOP: treated as a HALT */
      v=imm(g); if(y==3||cond(g,y-4)){ tick(g); g->pc=(u16)(g->pc+(s8)v); } return;
    case 1: if(!q) srr(g,p,imm16(g)); else { u32 h=rr(g,2),n=rr(g,p),s=h+n; tick(g); R[rF]=(R[rF]&FZ)|((h&0xFFF)+(n&0xFFF)>0xFFF?FH:0)|(s>0xFFFF?FC:0); srr(g,2,(u16)s); } return;
    case 2: t=p<2?rr(g,p):rr(g,2); if(p==2) srr(g,2,(u16)(t+1)); if(p==3) srr(g,2,(u16)(t-1)); if(q) R[rA]=rd(g,t); else wr(g,t,R[rA]); return;
    case 3: tick(g); srr(g,p,(u16)(rr(g,p)+(q?-1:1))); return;
    case 4: v=(u8)(r8(g,y)+1); s8r(g,y,v); R[rF]=(R[rF]&FC)|(v?0:FZ)|((v&15)?0:FH); return;
    case 5: v=(u8)(r8(g,y)-1); s8r(g,y,v); R[rF]=(R[rF]&FC)|FN|(v?0:FZ)|((v&15)==15?FH:0); return;
    case 6: v=imm(g); s8r(g,y,v); return;
    case 7: if(y<4){ R[rA]=rot(g,y,R[rA]); R[rF]&=~FZ; return; }
      if(y==4){ int a=R[rA]; u8 f=R[rF],c=f&FC; if(f&FN){ if(f&FH) a-=6; if(c) a-=0x60; } else { u8 o=(u8)a; if((f&FH)||(o&15)>9) a+=6; if(c||o>0x99){ a+=0x60; c=FC; } } R[rA]=(u8)a; R[rF]=(f&FN)|c|(R[rA]?0:FZ); return; }
      if(y==5){ R[rA]^=255; R[rF]|=FN|FH; return; }
      if(y==6){ R[rF]=(R[rF]&FZ)|FC; return; } R[rF]=(R[rF]&FZ)|(~R[rF]&FC); return;
  }
  switch(z){
    case 0: if(y<4){ tick(g); if(cond(g,y)){ g->pc=pop(g); tick(g); } return; }
      if(y==4){ v=imm(g); wr(g,0xFF00|v,R[rA]); return; } if(y==6){ v=imm(g); R[rA]=rd(g,0xFF00|v); return; }
      v=imm(g); t=(u16)(g->sp+(s8)v); R[rF]=((g->sp&15)+(v&15)>15?FH:0)|((g->sp&255)+v>255?FC:0); tick(g); if(y==5){ tick(g); g->sp=t; } else srr(g,2,t); return;
    case 1: if(!q){ t=pop(g); if(p==3){ R[rA]=(u8)(t>>8); R[rF]=t&0xF0; } else srr(g,p,t); return; }
      if(p==0){ g->pc=pop(g); tick(g); return; } if(p==1){ g->pc=pop(g); tick(g); g->ime=1; return; } if(p==2){ g->pc=rr(g,2); return; } tick(g); g->sp=rr(g,2); return;
    case 2: if(y<4){ t=imm16(g); if(cond(g,y)){ tick(g); g->pc=t; } return; }
      if(y==4){ wr(g,0xFF00|R[rC],R[rA]); return; } if(y==6){ R[rA]=rd(g,0xFF00|R[rC]); return; } t=imm16(g); if(y==5) wr(g,t,R[rA]); else R[rA]=rd(g,t); return;
    case 3: if(y==0){ t=imm16(g); tick(g); g->pc=t; return; } if(y==6){ g->ime=0; g->ei_pend=0; return; } if(y==7){ g->ei_pend=1; return; }
      if(y==1){ u8 c=imm(g); int o=c>>3&7,i=c&7; v=r8(g,i); switch(c>>6){ case 0: s8r(g,i,rot(g,o,v)); return; case 1: R[rF]=(R[rF]&FC)|FH|((v>>o&1)?0:FZ); return; case 2: s8r(g,i,(u8)(v&~(1<<o))); return; } s8r(g,i,(u8)(v|1<<o)); return; }
      break;
    case 4: if(y<4){ t=imm16(g); if(cond(g,y)){ tick(g); push(g,g->pc); g->pc=t; } return; } break;
    case 5: if(!q){ tick(g); push(g,p==3?(u16)(R[rA]<<8|R[rF]):rr(g,p)); return; } if(p==0){ t=imm16(g); tick(g); push(g,g->pc); g->pc=t; return; } break;
    case 6: alu(g,y,imm(g)); return;
    case 7: tick(g); push(g,g->pc); g->pc=(u16)(y*8); return;
  }
  g->locked=1; g->pc--;                               /* D3 DB DD E3 E4 EB EC ED F4 FC FD: the processor hangs */
}
#ifdef GB_FAST      /* tools only: while the processor waits, up to the tick in which something happens */
static void skip(GB *g,int by){ int n,m; if(g->tima_reload||g->dma_on||!(g->lcdc&0x80)) return;
  n=(g->mode==2?80:g->mode==3?g->m3len:g->mode==1&&g->dot<4?4:456)-g->dot; m=0x2000-(g->div&0x1FFF); if(m<n) n=m;
  if(g->tac&4){ static const int b[4]={1024,16,64,256}; int p=b[g->tac&3]; m=p-(g->div&(p-1)); if(m<n) n=m; }
  n=by==4?((n+3)&~3)-4:(n/by-1)*by; if(n<=0) return; g->cycles+=(u32)n; g->frame_cyc+=(u32)n; g->div=(u16)(g->div+n); g->dot+=n; }
#endif
void gb_step(GB *g){
  u8 pend=g->ie&g->iflag&31;
  if(g->locked){ tick(g); return; }
#ifdef GB_FAST
  if(g->halted&&!pend) skip(g,4);
#ifdef GB_IDLE      /* the program waits for the picture in a loop at this place: whole rounds of it are left out */
  if(g->pc==GB_IDLE&&!pend&&!g->ei_pend&&(g->hram[0x0C]&0x60)) skip(g,g->hram[0x0C]&0x20?32:48);
#endif
#endif
  if(g->halted){ if(!pend){ tick(g); return; } g->halted=0; }
  if(g->ime&&pend){ int i; g->ime=0; tick(g); tick(g); push(g,g->pc); pend=g->ie&g->iflag&31; g->pc=0; for(i=0;i<5;i++) if(pend>>i&1){ g->iflag&=~(1<<i); g->pc=(u16)(0x40+8*i); break; } tick(g); return; }
  if(g->ei_pend){ g->ei_pend=0; g->ime=1; }
  if(g->watch&&(g->watch[g->pc>>3]>>(g->pc&7)&1)) g->watch_fn(g,g->pc,g->watch_user);
  exec(g);
}
int gb_frame(GB *g,u8 buttons){
  joy_set(g,g->joyp,buttons); g->vblank_seen=0;
  while(!g->vblank_seen){ gb_step(g); if(!(g->lcdc&0x80)&&g->frame_cyc>=GB_CYC_FRAME) break; }
  if(!g->vblank_seen){ g->frame_cyc-=GB_CYC_FRAME; gb_zero(g->fb,sizeof g->fb); gb_zero(g->layer,sizeof g->layer); } else g->frame_cyc=0;
  apu_run(g); g->frame++; return g->vblank_seen;
}
int gb_call(GB *g,int bank,u16 addr,u32 maxcyc){
  u16 pc=g->pc,sp=g->sp; u8 b=g->bank1,ime=g->ime,ei=g->ei_pend,h=g->halted; u64 end=g->cycles+maxcyc; int ok=0;
  if(bank>=0) g->bank1=(u8)bank; g->ime=0; g->ei_pend=0; g->halted=0;
  gb_poke(g,--g->sp,0); gb_poke(g,--g->sp,0);              /* returns to 0000: nothing of the game runs there with this SP */
  g->pc=addr; while(g->cycles<end){ gb_step(g); if(g->pc==0&&g->sp==sp){ ok=1; break; } }
  g->pc=pc; g->sp=sp; if(bank>=0) g->bank1=b; g->ime=ime; g->ei_pend=ei; g->halted=h; return ok;
}
void gb_tile(const GB *g,u32 a,u8 out[64]){ int x,y; for(y=0;y<8;y++) for(x=0;x<8;x++) out[y*8+x]=(u8)((g->vram[(a+y*2)&0x1FFF]>>(7-x)&1)|(g->vram[(a+y*2+1)&0x1FFF]>>(7-x)&1)<<1); }
void gb_init(GB *g,const u8 *rom,u32 size){
  static const u8 nr[0x17]={0x80,0xBF,0xF3,0xFF,0xBF,0,0x3F,0,0xFF,0xBF,0x7F,0xFF,0x9F,0xFF,0xBF,0,0xFF,0,0,0xBF,0x77,0xF3,0xF1}; int i;
  gb_zero(g,sizeof *g); g->rom=rom; g->rom_size=size; g->bank1=1;
  R[rA]=1; R[rF]=0xB0; R[rC]=0x13; R[rE]=0xD8; R[rH]=1; R[rL]=0x4D; g->sp=0xFFFE; g->pc=0x100;
  g->div=0xABCC; g->joyp=0x30; g->iflag=1; g->lcdc=0x91; g->bgp=0xFC; g->obp0=g->obp1=0xFF; ppu_mode(g,1); g->ly=g->ly_reg=153; g->dot=400;
  for(i=0;i<0x17;i++) g->nr[i]=nr[i]; g->apu_on=1; g->ch[0].dac=1; g->ch[0].on=0;
  gb_audio_60hz(g,1); g->smp_len=g->smp_left=87; stat_update(g); g->iflag=1;
}
