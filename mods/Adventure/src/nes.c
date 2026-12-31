/* nes.c - see nes.h */
#include "nes.h"
#ifdef NES_LAB
extern void nes_lab_write(NES *g, u16 a, u8 v);
extern void nes_lab_read(NES *g, u16 a);
#endif
enum { FC=1, FZ=2, FI=4, FD=8, FB=16, FU=32, FV=64, FN=128 };
static void nes_zero(void *p,u32 n){ volatile u8 *b=(volatile u8*)p; while(n--) *b++=0; }
#include "nes_rgb.h"

/* ---------------------------------------------------------------- board (MMC3) */
static void map_banks(NES *g){
  u32 pm=g->prg_size/0x2000-1,cm=g->chr_size/0x400-1; int i,inv=g->sel&0x80?4:0;
  g->prgoff[1]=(g->reg[7]&pm)*0x2000; g->prgoff[3]=pm*0x2000;
  if(g->sel&0x40){ g->prgoff[0]=(pm-1)*0x2000; g->prgoff[2]=(g->reg[6]&pm)*0x2000; } else { g->prgoff[0]=(g->reg[6]&pm)*0x2000; g->prgoff[2]=(pm-1)*0x2000; }
  g->chroff[0^inv]=(g->reg[0]&0xFE&cm)*0x400; g->chroff[1^inv]=((g->reg[0]|1)&cm)*0x400; g->chroff[2^inv]=(g->reg[1]&0xFE&cm)*0x400; g->chroff[3^inv]=((g->reg[1]|1)&cm)*0x400;
  for(i=0;i<4;i++) g->chroff[(4+i)^inv]=(g->reg[2+i]&cm)*0x400;
  for(i=0;i<4;i++) g->ntoff[i]=(u16)(g->fourscreen?i*0x400:(g->mirror&1)?(i>>1)*0x400:(i&1)*0x400);
}
static void map_clock(NES *g){                      /* the counter sees A12 rise */
  if(!g->irq_cnt||g->irq_reload){ g->irq_cnt=g->irq_latch; g->irq_reload=0; } else g->irq_cnt--;
  if(!g->irq_cnt&&g->irq_on){ if(!(g->irq&NES_IRQ_MAP)) g->mapirqs++; g->irq|=NES_IRQ_MAP; } }
static void map_write(NES *g,u16 a,u8 v){
  switch(a&0xE001){
  case 0x8000: g->sel=v; map_banks(g); break;
  case 0x8001: g->reg[g->sel&7]=v; map_banks(g); break;
  case 0xA000: g->mirror=v; map_banks(g); break;
  case 0xA001: g->ramprot=v; break;
  case 0xC000: g->irq_latch=v; break;
  case 0xC001: g->irq_cnt=0; g->irq_reload=1; break;
  case 0xE000: g->irq_on=0; g->irq&=(u8)~NES_IRQ_MAP; break;
  case 0xE001: g->irq_on=1; break; } }
static inline u8 chr_rd(const NES *g,u16 a){ return g->chr[g->chroff[a>>10&7]+(a&0x3FF)]; }
static inline u8 *nt_at(NES *g,u16 a){ return &g->nt[g->ntoff[a>>10&3]+(a&0x3FF)]; }

/* ---------------------------------------------------------------- picture */
static void bg_fetch(NES *g){
  u8 n=*nt_at(g,g->v),at=*nt_at(g,(u16)(0x3C0|(g->v&0xC00)|(g->v>>4&0x38)|(g->v>>2&7))); u16 a=(u16)((g->ctrl&0x10?0x1000:0)|n<<4|(g->v>>12&7));
  at>>=(g->v>>4&4)|(g->v&2); g->bg_lo=(u16)((g->bg_lo&0xFF00)|chr_rd(g,a)); g->bg_hi=(u16)((g->bg_hi&0xFF00)|chr_rd(g,(u16)(a+8)));
  g->at_lo=(u16)((g->at_lo&0xFF00)|(at&1?255:0)); g->at_hi=(u16)((g->at_hi&0xFF00)|(at&2?255:0));
  if((g->v&31)==31) g->v^=0x41F; else g->v++; }
static void inc_y(NES *g){ if((g->v&0x7000)!=0x7000) g->v+=0x1000; else { int y=g->v>>5&31; g->v&=0xFFF; if(y==29){ y=0; g->v^=0x800; } else y=(y+1)&31; g->v=(u16)((g->v&~0x3E0)|y<<5); } }
/* dot 257: which sprites the next line has, and when the board's counter will see its address line rise */
static void eval(NES *g){
  int i,h=g->ctrl&0x20?16:8,n=0; g->nspr=0; for(i=0;i<256;i++) g->sl[i]=0;
  if(g->line<240) for(i=0;i<64;i++){ int d=g->line-g->oam[i*4]; if(d<0||d>=h) continue; if(n==8){ g->status|=0x20; break; } g->sprn[n]=(u8)i; g->spry[n]=(u8)d; n++; }
  g->nspr=(u8)n; g->nmapdot=0;
  { int low=g->ctrl&0x10?0:200,high=g->ctrl&0x10?1:0;       /* the background's fetches leave the line low or high; between two sprites it goes low for the name table */
    for(i=0;i<8;i++){ int hi=h==16?(i<n?g->oam[g->sprn[i]*4+1]&1:1):g->ctrl>>3&1; low+=high?4:0; if(hi){ if(low>=10&&g->nmapdot<2) g->mapdot[g->nmapdot++]=(s16)(260+8*i); low=0; high=1; } else { low+=high?4:8; high=0; } }
    if((g->ctrl&0x10)&&!high&&low>=8&&g->nmapdot<2) g->mapdot[g->nmapdot++]=324; } }
static void spr_fetch(NES *g,int i){
  u8 tile,at,lo,hi; u16 a; int y,x,k,num; if(i>=g->nspr) return;
  num=g->sprn[i]; tile=g->oam[num*4+1]; at=g->oam[num*4+2]; y=g->spry[i]; if(at&0x80) y=(g->ctrl&0x20?15:7)-y;
  if(g->ctrl&0x20) a=(u16)((tile&1)<<12|(tile&0xFE)<<4|(y&8)<<1|(y&7)); else a=(u16)((g->ctrl&8)<<9|tile<<4|y);
  lo=chr_rd(g,a); hi=chr_rd(g,(u16)(a+8)); x=g->oam[num*4+3];
  for(k=0;k<8;k++,x++){ int b=at&0x40?k:7-k,c=(lo>>b&1)|(hi>>b&1)<<1; if(x>255) break; if(c&&!g->sl[x]){ g->sl[x]=(u8)(0x90|(at&3)<<2|c|(at&0x20)); g->sn[x]=(u8)num; } } }
static void pixels(NES *g,int d0,int d1){            /* dots d0..d1-1 of 1..256 */
  int d,ren=g->mask&0x18; u8 *fb=g->fb[g->line],*bg=g->bg[g->line],*ly=g->layer[g->line],gray=g->mask&1?0x30:0x3F;
  if(!ren){ if(!g->nopic){ u8 c=g->pal[(g->v&0x3F00)==0x3F00?((g->v&3)?g->v&31:g->v&15):0]&gray; for(d=d0;d<d1;d++){ fb[d-1]=c; bg[d-1]=c; ly[d-1]=0; } } return; }
  if(g->nopic&&((g->status&0x40)||!g->spr0now)){ int n=d1-d0; g->bg_lo<<=n; g->bg_hi<<=n; g->at_lo<<=n; g->at_hi<<=n; return; }
  for(d=d0;d<d1;d++){ int x=d-1,b=15-g->fx,c=0,s=0; u8 q;
    if((g->mask&8)&&(x>=8||(g->mask&2))){ c=(g->bg_lo>>b&1)|(g->bg_hi>>b&1)<<1; if(c) c|=(g->at_lo>>b&1)<<2|(g->at_hi>>b&1)<<3; }
    g->bg_lo<<=1; g->bg_hi<<=1; g->at_lo<<=1; g->at_hi<<=1;
    if((g->mask&0x10)&&(x>=8||(g->mask&4))) s=g->sl[x];
    if(s&&c&&!g->sn[x]&&x<255) g->status|=0x40;
    if(g->nopic) continue;
    q=g->pal[c]&gray; bg[x]=c?q|0x40:q;
    if(s&&(!c||!(s&0x20))){ fb[x]=g->pal[s&0x1F]&gray; ly[x]=(u8)(1+g->sn[x]); } else { fb[x]=q; ly[x]=0; } } }
static void ppu_next(NES *g){                         /* dots until something happens that the processor notices without asking */
  s32 e=(g->line<241||(g->line==241&&g->dot<=1)?(241-g->line):(262-g->line+241))*341+1-g->dot; int i;
  if((g->mask&0x18)&&(g->line<240||g->line==261)){ if(g->dot<=257){ s32 k=258-g->dot; if(k<e) e=k; } else { s32 k=341-g->dot+258; for(i=0;i<g->nmapdot;i++) if(g->mapdot[i]>=g->dot){ s32 q=g->mapdot[i]-g->dot+1; if(q<k) k=q; } if(k<e) e=k; } }
  else if(g->mask&0x18){ s32 k=(261-g->line)*341-g->dot+258; if(k<e) e=k; }
  g->ev=e<1?1:e; }
static void ppu_run(NES *g){
  s32 n=g->pend; g->pend=0;
  while(n>0){ int d=g->dot,ren=g->mask&0x18,k,i;
    if(g->line>=240&&g->line!=261){
      if(g->line==241&&d<=1){ if(d==1){ g->status|=0x80; g->vblank_seen=1; g->frame++; if(g->ctrl&0x80) g->nmi_edge=1; } k=1; } else k=341-d; if(k>n) k=n;
      g->dot+=k; n-=k; }
    else if(d==0){ if(g->line<240){ g->ln[g->line].v=g->v; g->ln[g->line].fx=g->fx; g->ln[g->line].ctrl=g->ctrl; g->ln[g->line].mask=g->mask; for(i=0;i<6;i++) g->ln[g->line].reg[i]=g->reg[i]; g->ln[g->line].sel=g->sel;
          g->spr0now=0; for(i=0;i<g->nspr;i++) if(!g->sprn[i]) g->spr0now=1; } g->dot=1; n--; }
    else if(d<=256){ if(g->line==261&&d==1){ g->status&=0x1F; g->nmi_edge=0; }
      k=8-((d-1)&7); if(k>n) k=n;
      if(g->line<240) pixels(g,d,d+k); else if(ren){ g->bg_lo<<=k; g->bg_hi<<=k; g->at_lo<<=k; g->at_hi<<=k; }
      g->dot+=k; n-=k; if(ren&&!((g->dot-1)&7)){ bg_fetch(g); if(g->dot==257) inc_y(g); } }
    else { if(!ren){ if(d==257){ g->nspr=0; g->nmapdot=0; for(i=0;i<256;i++) g->sl[i]=0; } k=340-d; if(k<1) k=1; if(k>n) k=n; g->dot+=k; n-=k; }
      else { if(d==257){ g->v=(u16)((g->v&~0x41F)|(g->t&0x41F)); eval(g); }
        else if(d>=264&&d<=320&&!(d&7)){ spr_fetch(g,(d-264)>>3); if(d==304&&g->line==261) g->v=(u16)((g->v&~0x7BE0)|(g->t&0x7BE0)); }      /* 304 is one of the sprites' dots too: the picture's vertical scroll is taken over here */
        else if(d==328||d==336){ if(d==336||d==328){ g->bg_lo<<=8; g->bg_hi<<=8; g->at_lo<<=8; g->at_hi<<=8; bg_fetch(g); } }
        for(i=0;i<g->nmapdot;i++) if(g->mapdot[i]==d) map_clock(g);
        g->dot++; n--;
        if(d==339&&g->line==261&&g->odd&&(g->mask&8)) g->dot=341; } }
    if(g->dot>=341){ g->dot=0; if(++g->line==262){ g->line=0; g->odd^=1; } } }
  ppu_next(g); }
static void a12_by_hand(NES *g){ u8 h=(g->v&0x1000)!=0; if(h&&!g->a12&&(!(g->mask&0x18)||(g->line>=240&&g->line<261))) map_clock(g); g->a12=h; }
static u8 ppu_read(NES *g,int r){
  u8 v; ppu_run(g);
  switch(r){
  case 2: v=(g->status&0xE0)|(g->iobus&0x1F); if(g->line==241&&g->dot==1) g->dot=2,v&=0x7F,g->vblank_seen=1,g->frame++; else if(g->line==241&&(g->dot==2||g->dot==3)) g->nmi_edge=0;
    g->status&=0x7F; g->w=0; ppu_next(g); break;
  case 4: v=g->oam[g->oamaddr]; if((g->oamaddr&3)==2) v&=0xE3; break;
  case 7: { u16 a=g->v&0x3FFF; if(a>=0x3F00){ v=(g->pal[(a&3)?a&31:a&15]&(g->mask&1?0x30:0x3F))|(g->iobus&0xC0); g->rdbuf=*nt_at(g,a); } else { v=g->rdbuf; g->rdbuf=a<0x2000?chr_rd(g,a):*nt_at(g,a); }
    g->v=(g->v+(g->ctrl&4?32:1))&0x7FFF; a12_by_hand(g); break; }
  default: v=g->iobus; }
  return g->iobus=v; }
static void ppu_write(NES *g,int r,u8 v){
  ppu_run(g); g->iobus=v;
  switch(r){
  case 0: if((v&0x80)&&!(g->ctrl&0x80)&&(g->status&0x80)) g->nmi_edge=1; if(!(v&0x80)&&g->line==241&&g->dot<=4) g->nmi_edge=0; g->ctrl=v; g->t=(u16)((g->t&~0xC00)|(v&3)<<10); break;
  case 1: g->mask=v; ppu_next(g); break;
  case 3: g->oamaddr=v; break;
  case 4: g->oam[g->oamaddr++]=v; break;
  case 5: if(!g->w){ g->fx=v&7; g->t=(u16)((g->t&~31)|v>>3); } else g->t=(u16)((g->t&~0x73E0)|(v&7)<<12|(v&0xF8)<<2); g->w^=1; break;
  case 6: if(!g->w) g->t=(u16)((g->t&0xFF)|(v&0x3F)<<8); else { g->t=(u16)((g->t&0xFF00)|v); g->v=g->t; a12_by_hand(g); } g->w^=1; break;
  case 7: { u16 a=g->v&0x3FFF; if(a>=0x3F00) g->pal[(a&3)?a&31:a&15]=v&0x3F; else if(a>=0x2000) *nt_at(g,a)=v; g->v=(g->v+(g->ctrl&4?32:1))&0x7FFF; a12_by_hand(g); break; } } }

/* ---------------------------------------------------------------- sound */
static const u8 kLen[32]={10,254,20,2,40,4,80,6,160,8,60,10,14,12,26,14,12,16,24,18,48,20,96,22,192,24,72,26,16,28,32,30};
static const u8 kDuty[4]={0x02,0x06,0x1E,0xF9};      /* bit n = step n */
static const u16 kNoise[16]={4,8,16,32,64,96,128,160,202,254,380,508,762,1016,2034,4068};
static const u16 kDmc[16]={428,380,340,320,286,254,226,214,190,160,142,128,106,84,72,54};
static const s32 kSeq4[4]={7457,7456,7458,7459},kSeq5[5]={7457,7456,7458,7458,7453};      /* cycles from step to step */
static int sweep_to(const NES *g,int c){ int d=g->per[c]>>(g->ar[c*4+1]&7); return (g->ar[c*4+1]&8)?g->per[c]-d-(c==0):g->per[c]+d; }
static int env_vol(const NES *g,int i){ static const u8 r[3]={0,4,12}; u8 q=g->ar[r[i]]; return (q&16)?q&15:g->env[i].decay; }
static int sq_level(const NES *g,int c){ if(!g->len[c]||g->per[c]<8||(!(g->ar[c*4+1]&8)&&sweep_to(g,c)>0x7FF)) return 0; return (kDuty[g->ar[c*4]>>6]>>g->seq[c]&1)?env_vol(g,c):0; }
static s32 mix(const NES *g){                         /* 0..32767: the chip's two resistor ladders, in whole numbers */
  int p=sq_level(g,0)+sq_level(g,1),q=g->seq[2],t=q<16?15-q:q-16,n=(g->len[3]&&!(g->lfsr&1))?env_vol(g,2):0,k; s32 o=0;
  if(p) o+=(s32)(32767ll*9588*p/(100ll*(8128+100*p)));
  /* triangle, noise, delta: 159.79/(1/(t/8227+n/12241+d/22638)+100); the sum in 1/2^24 */
  k=(int)(((s64)t<<24)/8227+((s64)n<<24)/12241+((s64)g->dmc_out<<24)/22638);
  if(k) o+=(s32)(32767ll*15979*k/(100ll*((1ll<<24)+100ll*k)));
  return o; }
static void quarter(NES *g){ static const u8 r[3]={0,4,12}; int i;
  for(i=0;i<3;i++){ NESenv *e=&g->env[i]; u8 q=g->ar[r[i]]; if(e->start){ e->start=0; e->decay=15; e->div=q&15; } else if(e->div) e->div--; else { e->div=q&15; if(e->decay) e->decay--; else if(q&32) e->decay=15; } }
  if(g->lin_reload) g->lin=g->ar[8]&127; else if(g->lin) g->lin--; if(!(g->ar[8]&128)) g->lin_reload=0; }
static void half(NES *g){ int c; static const u8 h[4]={0x20,0x20,0x80,0x20};
  for(c=0;c<4;c++) if(g->len[c]&&!(g->ar[c*4]&h[c])) g->len[c]--;
  for(c=0;c<2;c++){ u8 q=g->ar[c*4+1]; int t=sweep_to(g,c); if(!g->sw_div[c]&&(q&0x80)&&(q&7)&&g->per[c]>=8&&t<=0x7FF&&t>=0) g->per[c]=(u16)t; if(!g->sw_div[c]||g->sw_reload[c]){ g->sw_div[c]=q>>4&7; g->sw_reload[c]=0; } else g->sw_div[c]--; } }
static s32 dmc_need(const NES *g){                    /* cycles until the delta channel has to fetch (0 = now) */
  if(!g->dmc_left) return 1<<20; if(!g->dmc_full) return 0; return g->tm[4]+(g->dmc_bits-1)*kDmc[g->ar[0x10]&15]; }
static void dmc_fetch(NES *g){ if(g->dmc_full||!g->dmc_left) return;
  g->dmc_buf=g->prg[g->prgoff[g->dmc_addr>>13&3]+(g->dmc_addr&0x1FFF)]; g->dmc_full=1; g->stall+=4; g->dmc_n++; g->dmc_addr=g->dmc_addr==0xFFFF?0x8000:g->dmc_addr+1;
  if(!--g->dmc_left){ if(g->ar[0x10]&0x40){ g->dmc_addr=(u16)(0xC000|g->ar[0x12]<<6); g->dmc_left=(u16)(g->ar[0x13]*16+1); } else if(g->ar[0x10]&0x80) g->irq|=NES_IRQ_DMC; } }
static void dmc_clock(NES *g){
  if(!g->dmc_silent){ if(g->dmc_sh&1){ if(g->dmc_out<126) g->dmc_out+=2; } else if(g->dmc_out>1) g->dmc_out-=2; } g->dmc_sh>>=1;
  if(!--g->dmc_bits){ g->dmc_bits=8; if(g->dmc_full){ g->dmc_silent=0; g->dmc_sh=g->dmc_buf; g->dmc_full=0; dmc_fetch(g); } else g->dmc_silent=1; } }
static void sample(NES *g){                           /* mean over the sample's cycles, then the console's output: two capacitors (90 and 440 Hz) and a low pass at 14 kHz */
  s64 x=(g->acc<<8)/g->smp_len,y; g->hp1+=(x-g->hp1)*771/65536; y=x-g->hp1; g->hp2+=(y-g->hp2)*3667/65536; y-=g->hp2; g->lp+=(y-g->lp)*55050/65536; y=g->lp>>8;
  y=y*3/2; if(y>32767) y=32767; if(y<-32768) y=-32768;
  if(g->aw-g->rd>=NES_ABUF) g->rd++; g->abuf[g->aw++&(NES_ABUF-1)]=(s16)y;
  g->acc=0; g->smp_rem+=g->smp_num; g->smp_len=(s32)(g->smp_rem/g->smp_den); g->smp_rem%=g->smp_den; g->smp_left=g->smp_len; }
static void apu_next(NES *g){ s32 e=g->fc_t,d=dmc_need(g); if(d<e) e=d; g->apu_ev=e<1?1:e; }
static void apu_run(NES *g){
  s32 left=g->apu_pend; g->apu_pend=0;
  while(left>0){ s32 n=g->smp_left<left?g->smp_left:left; int c,tri=g->len[2]&&g->lin&&g->per[2]>1;
    if(g->fc_t<n) n=g->fc_t; for(c=0;c<5;c++) if((c!=2||tri)&&g->tm[c]<n) n=g->tm[c];
    if(n<1) n=1; g->acc+=(s64)g->last_in*n; left-=n; g->smp_left-=n;
    for(c=0;c<5;c++){ if(c==2&&!tri) continue; g->tm[c]-=n; if(g->tm[c]>0) continue;
      switch(c){ case 0: case 1: g->seq[c]=(g->seq[c]-1)&7; g->tm[c]=(g->per[c]+1)*2; break;
      case 2: g->seq[2]=(g->seq[2]+1)&31; g->tm[2]=g->per[2]+1; break;
      case 3: { u16 b=(g->lfsr^(g->lfsr>>((g->ar[14]&0x80)?6:1)))&1; g->lfsr=(u16)(g->lfsr>>1|b<<14); g->tm[3]=kNoise[g->ar[14]&15]; break; }
      case 4: dmc_clock(g); g->tm[4]=kDmc[g->ar[0x10]&15]; break; } }
    if(!(g->fc_t-=n)){ int st=g->fc_step; if(g->fc_mode){ if(st!=3) quarter(g); if(st==1||st==4) half(g); g->fc_step=(u8)((st+1)%5); g->fc_t=kSeq5[g->fc_step]; }
      else { quarter(g); if(st&1) half(g); if(st==3&&!(g->ar[0x17]&0x40)) g->irq|=NES_IRQ_FRAME; g->fc_step=(st+1)&3; g->fc_t=kSeq4[g->fc_step]; } }
    dmc_fetch(g); g->last_in=mix(g); if(!g->smp_left) sample(g); }
  apu_next(g); }
static u8 apu_status(NES *g){ u8 v=0; int c; apu_run(g); for(c=0;c<4;c++) v|=(g->len[c]!=0)<<c; v|=(g->dmc_left!=0)<<4|(g->irq&NES_IRQ_FRAME?0x40:0)|(g->irq&NES_IRQ_DMC?0x80:0); g->irq&=(u8)~NES_IRQ_FRAME; return v; }
static void apu_write(NES *g,int r,u8 v){ int c;
  apu_run(g); if(r<0x18) g->ar[r]=v;
  switch(r){
  case 0x01: case 0x05: g->sw_reload[r>>2]=1; break;
  case 0x02: case 0x06: case 0x0A: g->per[r>>2]=(u16)((g->per[r>>2]&0x700)|v); break;
  case 0x03: case 0x07: case 0x0B: case 0x0F: c=r>>2; if(c<3) g->per[c]=(u16)((g->per[c]&0xFF)|(v&7)<<8); if(g->apu_en>>c&1) g->len[c]=kLen[v>>3]; if(c<2){ g->seq[c]=0; g->env[c].start=1; } else if(c==2) g->lin_reload=1; else g->env[2].start=1; break;
  case 0x10: if(!(v&0x80)) g->irq&=(u8)~NES_IRQ_DMC; break;
  case 0x11: g->dmc_out=v&127; break;
  case 0x15: g->apu_en=v; for(c=0;c<4;c++) if(!(v>>c&1)) g->len[c]=0; g->irq&=(u8)~NES_IRQ_DMC; if(!(v&16)) g->dmc_left=0; else if(!g->dmc_left){ g->dmc_addr=(u16)(0xC000|g->ar[0x12]<<6); g->dmc_left=(u16)(g->ar[0x13]*16+1); dmc_fetch(g); } break;
  case 0x17: g->fc_mode=v>>7; if(v&0x40) g->irq&=(u8)~NES_IRQ_FRAME; g->fc_step=0; g->fc_t=7457+((g->cycles&1)?4:3); if(v&0x80){ quarter(g); half(g); } break; }
  g->last_in=mix(g); apu_next(g); }

/* ---------------------------------------------------------------- processor */
static inline void tick(NES *g){
  g->cycles++; g->int_prev=g->int_now; g->pend+=3; if(g->pend>=g->ev) ppu_run(g); if(++g->apu_pend>=g->apu_ev) apu_run(g);
  g->int_now=g->nmi_edge||(g->irq&&!(g->p&FI)); }
static u8 rd(NES *g,u16 a){
  while(g->stall){ g->stall--; tick(g); }
  tick(g);
#ifdef NES_LAB
  nes_lab_read(g,a);
#endif
  if(a<0x2000) return g->ram[a&0x7FF];
  if(a>=0x8000) return g->prg[g->prgoff[a>>13&3]+(a&0x1FFF)];
  if(a>=0x6000) return (g->ramprot&0x80)?g->wram[a&0x1FFF]:(u8)(a>>8);
  if(a<0x4000) return ppu_read(g,a&7);
  if(a==0x4015) return apu_status(g);
  if(a==0x4016){ u8 v; if(g->strobe) g->shift=g->buttons; v=g->shift&1; g->shift=(u8)(g->shift>>1|0x80); return v|0x40; }
  if(a==0x4017){ u8 v; if(g->strobe) g->shift2=g->buttons2; v=g->shift2&1; g->shift2=(u8)(g->shift2>>1|0x80); return v|0x40; }
  return (u8)(a>>8); }
static void wr(NES *g,u16 a,u8 v){
  tick(g);
#ifdef NES_LAB
  nes_lab_write(g,a,v);
#endif
  if(a<0x2000){ g->ram[a&0x7FF]=v; return; }
  if(a>=0x8000){ ppu_run(g); map_write(g,a,v); return; }
  if(a>=0x6000){ if((g->ramprot&0xC0)==0x80) g->wram[a&0x1FFF]=v; return; }
  if(a<0x4000){ ppu_write(g,a&7,v); return; }
  if(a==0x4014){ int i; g->dma_n++; tick(g); if(g->cycles&1) tick(g); for(i=0;i<256;i++){ u8 b=rd(g,(u16)(v<<8|i)); tick(g); ppu_write(g,4,b); } return; }
  if(a==0x4016){ if(g->strobe&&!(v&1)){ g->shift=g->buttons; g->shift2=g->buttons2; } g->strobe=v&1; return; }
  if(a<0x4018) apu_write(g,a&31,v); }
static inline u8 imm(NES *g){ return rd(g,g->pc++); }
static inline void push(NES *g,u8 v){ wr(g,(u16)(0x100|g->s--),v); }
static inline u8 pull(NES *g){ return rd(g,(u16)(0x100|++g->s)); }
static inline void nz(NES *g,u8 v){ g->p=(u8)((g->p&~(FN|FZ))|(v&FN)|(v?0:FZ)); }
enum { M_IMM, M_ZP, M_ZPX, M_ZPY, M_ABS, M_ABX, M_ABY, M_INX, M_INY };
static u16 ea(NES *g,int m,int store){                /* store: the extra read always happens */
  u16 a,b; u8 z;
  switch(m){
  case M_ZP: return imm(g);
  case M_ZPX: z=imm(g); rd(g,z); return (u8)(z+g->x);
  case M_ZPY: z=imm(g); rd(g,z); return (u8)(z+g->y);
  case M_ABS: a=imm(g); return (u16)(a|imm(g)<<8);
  case M_INX: z=imm(g); rd(g,z); z+=g->x; a=rd(g,z); return (u16)(a|rd(g,(u8)(z+1))<<8);
  case M_ABX: case M_ABY: a=imm(g); a|=(u16)(imm(g)<<8); b=(u16)(a+(m==M_ABX?g->x:g->y)); break;
  default: z=imm(g); a=rd(g,z); a|=(u16)(rd(g,(u8)(z+1))<<8); b=(u16)(a+g->y); }
  if(store||(a^b)&0xFF00) rd(g,(u16)((a&0xFF00)|(b&0xFF))); return b; }
static inline u8 load(NES *g,int m){ return m==M_IMM?imm(g):rd(g,ea(g,m,0)); }
static void adc(NES *g,u8 v){ int s=g->a+v+(g->p&1); g->p=(u8)((g->p&~(FC|FV))|(s>255?FC:0)|((~(g->a^v)&(g->a^s)&0x80)?FV:0)); g->a=(u8)s; nz(g,g->a); }
static void cmp(NES *g,u8 r,u8 v){ g->p=(u8)((g->p&~FC)|(r>=v?FC:0)); nz(g,(u8)(r-v)); }
static u8 rmw_op(NES *g,int o,u8 v){ u8 c=g->p&FC;
  switch(o){ case 0: g->p=(u8)((g->p&~FC)|v>>7); v<<=1; break; case 1: g->p=(u8)((g->p&~FC)|v>>7); v=(u8)(v<<1|c); break;
  case 2: g->p=(u8)((g->p&~FC)|(v&1)); v>>=1; break; case 3: g->p=(u8)((g->p&~FC)|(v&1)); v=(u8)(v>>1|c<<7); break; case 6: v--; break; case 7: v++; break; }
  nz(g,v); return v; }
static void rmw(NES *g,int o,int m){ u16 a=ea(g,m,1); u8 v=rd(g,a); wr(g,a,v); v=rmw_op(g,o,v); wr(g,a,v); }
static void alu(NES *g,int o,u8 v){ switch(o){ case 0: nz(g,g->a|=v); break; case 1: nz(g,g->a&=v); break; case 2: nz(g,g->a^=v); break; case 3: adc(g,v); break; case 5: nz(g,g->a=v); break; case 6: cmp(g,g->a,v); break; case 7: adc(g,(u8)~v); break; } }
static void branch(NES *g,int on){ s8 d=(s8)imm(g); u16 t; if(!on) return; { u8 k=g->int_prev; t=(u16)(g->pc+d); rd(g,g->pc); if((t^g->pc)&0xFF00) rd(g,(u16)((g->pc&0xFF00)|(t&0xFF))); else g->int_prev=k; } g->pc=t; }
static void interrupt(NES *g,int brk){ u16 a;
  if(!brk){ rd(g,g->pc); rd(g,g->pc); }
  push(g,(u8)(g->pc>>8)); push(g,(u8)g->pc); push(g,(u8)((g->p&~FB)|FU|(brk?FB:0)));
  if(g->nmi_edge){ g->nmi_edge=0; a=0xFFFA; } else a=0xFFFE; g->p|=FI; { u16 lo=rd(g,a); g->pc=(u16)(lo|rd(g,(u16)(a+1))<<8); } g->int_prev=g->int_now=0; }
void nes_step(NES *g){
  u8 op; static const u8 mA[8]={M_INX,M_ZP,M_IMM,M_ABS,M_INY,M_ZPX,M_ABY,M_ABX};
  if(g->locked){ tick(g); return; }
  if(g->int_prev){ interrupt(g,0); return; }
  if(g->watch&&(g->watch[g->pc>>3]>>(g->pc&7)&1)) g->watch_fn(g,g->pc,g->watch_user);
  op=imm(g);
  if((op&3)==1){ int o=op>>5,m=mA[op>>2&7]; if(o==4){ if(op==0x89){ imm(g); return; } wr(g,ea(g,m,1),g->a); } else alu(g,o,load(g,m)); return; }
  if((op&3)==2){ int o=op>>5,k=op>>2&7;
    if(o!=4&&o!=5&&(k&1)){ rmw(g,o,k==1?M_ZP:k==3?M_ABS:k==5?M_ZPX:M_ABX); return; }
    if(o<4&&k==2){ rd(g,g->pc); g->a=rmw_op(g,o,g->a); return; } }
  switch(op){
  case 0x00: imm(g); interrupt(g,1); return;
  case 0x20: { u16 a=imm(g); rd(g,(u16)(0x100|g->s)); push(g,(u8)(g->pc>>8)); push(g,(u8)g->pc); a|=(u16)(rd(g,g->pc)<<8); g->pc=a; return; }
  case 0x40: rd(g,g->pc); rd(g,(u16)(0x100|g->s)); g->p=(pull(g)&~FB)|FU; g->pc=pull(g); g->pc|=(u16)(pull(g)<<8); return;
  case 0x60: rd(g,g->pc); rd(g,(u16)(0x100|g->s)); g->pc=pull(g); g->pc|=(u16)(pull(g)<<8); rd(g,g->pc); g->pc++; return;
  case 0x4C: { u16 a=imm(g); g->pc=(u16)(a|imm(g)<<8); return; }
  case 0x6C: { u16 a=imm(g),b; a|=(u16)(imm(g)<<8); b=rd(g,a); g->pc=(u16)(b|rd(g,(u16)((a&0xFF00)|((a+1)&0xFF)))<<8); return; }
  case 0x08: rd(g,g->pc); push(g,g->p|FB|FU); return;
  case 0x28: rd(g,g->pc); rd(g,(u16)(0x100|g->s)); { u8 v=pull(g); g->p=(v&~FB)|FU; } return;
  case 0x48: rd(g,g->pc); push(g,g->a); return;
  case 0x68: rd(g,g->pc); rd(g,(u16)(0x100|g->s)); nz(g,g->a=pull(g)); return;
  case 0x10: branch(g,!(g->p&FN)); return; case 0x30: branch(g,g->p&FN); return; case 0x50: branch(g,!(g->p&FV)); return; case 0x70: branch(g,g->p&FV); return;
  case 0x90: branch(g,!(g->p&FC)); return; case 0xB0: branch(g,g->p&FC); return; case 0xD0: branch(g,!(g->p&FZ)); return; case 0xF0: branch(g,g->p&FZ); return;
  case 0x18: rd(g,g->pc); g->p&=(u8)~FC; return; case 0x38: rd(g,g->pc); g->p|=FC; return; case 0x58: rd(g,g->pc); g->p&=(u8)~FI; return; case 0x78: rd(g,g->pc); g->p|=FI; return;
  case 0xB8: rd(g,g->pc); g->p&=(u8)~FV; return; case 0xD8: rd(g,g->pc); g->p&=(u8)~FD; return; case 0xF8: rd(g,g->pc); g->p|=FD; return;
  case 0x24: case 0x2C: { u8 v=load(g,op==0x24?M_ZP:M_ABS); g->p=(u8)((g->p&~(FN|FV|FZ))|(v&0xC0)|((g->a&v)?0:FZ)); return; }
  case 0xAA: rd(g,g->pc); nz(g,g->x=g->a); return; case 0xA8: rd(g,g->pc); nz(g,g->y=g->a); return; case 0x8A: rd(g,g->pc); nz(g,g->a=g->x); return; case 0x98: rd(g,g->pc); nz(g,g->a=g->y); return;
  case 0xBA: rd(g,g->pc); nz(g,g->x=g->s); return; case 0x9A: rd(g,g->pc); g->s=g->x; return;
  case 0xE8: rd(g,g->pc); nz(g,++g->x); return; case 0xC8: rd(g,g->pc); nz(g,++g->y); return; case 0xCA: rd(g,g->pc); nz(g,--g->x); return; case 0x88: rd(g,g->pc); nz(g,--g->y); return;
  case 0xEA: rd(g,g->pc); return;
  case 0xA0: nz(g,g->y=imm(g)); return; case 0xA4: nz(g,g->y=load(g,M_ZP)); return; case 0xAC: nz(g,g->y=load(g,M_ABS)); return; case 0xB4: nz(g,g->y=load(g,M_ZPX)); return; case 0xBC: nz(g,g->y=load(g,M_ABX)); return;
  case 0xA2: nz(g,g->x=imm(g)); return; case 0xA6: nz(g,g->x=load(g,M_ZP)); return; case 0xAE: nz(g,g->x=load(g,M_ABS)); return; case 0xB6: nz(g,g->x=load(g,M_ZPY)); return; case 0xBE: nz(g,g->x=load(g,M_ABY)); return;
  case 0x84: wr(g,ea(g,M_ZP,1),g->y); return; case 0x8C: wr(g,ea(g,M_ABS,1),g->y); return; case 0x94: wr(g,ea(g,M_ZPX,1),g->y); return;
  case 0x86: wr(g,ea(g,M_ZP,1),g->x); return; case 0x8E: wr(g,ea(g,M_ABS,1),g->x); return; case 0x96: wr(g,ea(g,M_ZPY,1),g->x); return;
  case 0xC0: cmp(g,g->y,imm(g)); return; case 0xC4: cmp(g,g->y,load(g,M_ZP)); return; case 0xCC: cmp(g,g->y,load(g,M_ABS)); return;
  case 0xE0: cmp(g,g->x,imm(g)); return; case 0xE4: cmp(g,g->x,load(g,M_ZP)); return; case 0xEC: cmp(g,g->x,load(g,M_ABS)); return; }
  g->locked=1; g->badop=(u32)op<<16|(u16)(g->pc-1); }          /* an instruction MOS never documented: this game has none */

/* ---------------------------------------------------------------- outside */
void nes_reset(NES *g){ g->p|=FI|FU; g->s-=3; g->ctrl=g->mask=0; g->w=0; g->locked=0; g->stall=0; g->nmi_edge=0; g->irq=0; g->int_now=g->int_prev=0; ppu_next(g); apu_write(g,0x15,0); { int i; for(i=0;i<5;i++) tick(g); g->pc=rd(g,0xFFFC); g->pc|=(u16)(rd(g,0xFFFD)<<8); } }
int nes_init(NES *g,const u8 *f,u32 size){ u32 i;
  nes_zero(g,sizeof *g); if(size<16||f[0]!='N'||f[1]!='E'||f[2]!='S'||f[3]!=0x1A||((f[6]>>4)|(f[7]&0xF0))!=4) return 0;
  g->prg=f+16; g->prg_size=f[4]*0x4000u; g->chr=g->prg+g->prg_size; g->chr_size=f[5]*0x2000u; g->fourscreen=f[6]>>3&1; if(size<16+g->prg_size+g->chr_size||!g->chr_size) return 0;
  g->reg[7]=1; g->reg[1]=2; g->reg[2]=4; g->reg[3]=5; g->reg[4]=6; g->reg[5]=7; g->ramprot=0x80; map_banks(g); for(i=0;i<32;i++) g->pal[i]=0x0F;
  g->line=0; g->lfsr=1; g->dmc_bits=8; g->dmc_silent=1; for(i=0;i<5;i++) g->tm[i]=1; g->tm[4]=428; g->fc_t=7457;
  g->smp_num=59561; g->smp_den=1600; g->smp_len=g->smp_left=37;     /* 29780.5 cycles / 800 samples */
  g->apu_ev=1; g->s=0; nes_reset(g); return 1; }
void nes_frame(NES *g,u8 b){ g->buttons=b; g->vblank_seen=0; while(!g->vblank_seen) nes_step(g); apu_run(g); }
int nes_audio(NES *g,s16 *o,int max){ int n=0; apu_run(g); while(n<max&&g->rd!=g->aw){ s16 v=g->abuf[g->rd++&(NES_ABUF-1)]; if(o) o[n]=v; n++; } return n; }
u8 nes_peek(const NES *g,u16 a){ if(a<0x2000) return g->ram[a&0x7FF]; if(a>=0x8000) return g->prg[g->prgoff[a>>13&3]+(a&0x1FFF)]; if(a>=0x6000) return g->wram[a&0x1FFF]; return 0; }
void nes_poke(NES *g,u16 a,u8 v){ if(a<0x2000) g->ram[a&0x7FF]=v; else if(a>=0x6000&&a<0x8000) g->wram[a&0x1FFF]=v; }
int nes_call(NES *g,u16 addr,u32 maxcyc){
  u16 pc=g->pc; u8 s=g->s,p=g->p,in=g->int_now,ip=g->int_prev,ok=0; u64 end=g->cycles+maxcyc;
  g->ram[0x100|g->s--]=0xFF; g->ram[0x100|g->s--]=0xFE; g->pc=addr;      /* returns to FFFF: nothing of the program lies there */
  while(g->cycles<end){ if(g->pc==0xFFFF&&g->s==s){ ok=1; break; } g->int_prev=g->int_now=0; nes_step(g); }
  g->pc=pc; g->s=s; g->p=p; g->int_now=in|(g->nmi_edge!=0); g->int_prev=ip|(g->nmi_edge!=0); return ok; }
void nes_tile(const NES *g,u32 o,u8 out[64]){ int y,x; const u8 *t=g->chr+(o&(g->chr_size-1)); for(y=0;y<8;y++) for(x=0;x<8;x++) out[y*8+x]=(u8)((t[y]>>(7-x)&1)|(t[y+8]>>(7-x)&1)<<1); }
