/* dl1bot.c: plays the fight through dl1.h only.  dl1bot <win|stand|random N> [-v]
   and checks every View against the picture the core really draws one frame later (pixel for pixel, the 128 lines above the panel) */
#include "../src/gb.c"
#include "../src/dl1.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static Dl1 d; static Dl1View v; static u8 rom[262144]; static u8 img[128][160];
static long cmp_px, cmp_bad, cmp_frames, cmp_badframes; static int bad_ex;
static void render(void){ int x,y,g,c,i; static u8 hasbg[128][160],ok10[128][40]; static int fr[128][160];
  for(y=0;y<128;y++) for(x=0;x<160;x++){ int rx=x+(v.cam_x>>8),ry=y+(v.cam_y>>8); u8 p=0; if(rx>=0&&rx<160&&ry>=0&&ry<384){ int bx=rx+v.bg_dx,by=ry+v.bg_dy; p=v.tile[v.cell[by>>3][bx>>3]][(by&7)*8+(bx&7)]; } img[y][x]=v.bgp[p]; hasbg[y][x]=p; fr[y][x]=1<<30; }
  { int cnt[128]; static u8 seen[40],top[40]; memset(seen,0,40); memset(ok10,0,sizeof ok10); memset(cnt,0,sizeof cnt);    /* the hardware shows the first 10 sprites of a line only */
    for(g=0;g<v.ngroup;g++) for(c=0;c<v.group[g].ncell;c++){ Dl1Cell*q=&v.group[g].cell[c]; int sy=(v.group[g].y>>8)-(v.cam_y>>8)+q->dy; if(!seen[q->oam]||sy+16<top[q->oam]){ seen[q->oam]=1; top[q->oam]=(u8)(sy+16); } }
    for(i=0;i<40;i++) if(seen[i]) for(y=0;y<128;y++) if(y+16>=top[i]&&y+16<top[i]+16&&cnt[y]<10){ cnt[y]++; ok10[y][i]=1; } }
  for(g=0;g<v.ngroup;g++) for(c=v.group[g].ncell-1;c>=0;c--){ Dl1Cell*q=&v.group[g].cell[c]; int sx=(v.group[g].x>>8)-(v.cam_x>>8)+q->dx, sy=(v.group[g].y>>8)-(v.cam_y>>8)+q->dy;
    for(i=0;i<64;i++){ int X=sx+(i&7),Y=sy+(i>>3); u8 p=q->px[i]; int key; if(!p||X<0||X>=160||Y<0||Y>=128||!ok10[Y][q->oam]) continue; key=(sx+8)*64+q->oam; if(key>=fr[Y][X]) continue; fr[Y][X]=key; img[Y][X]=(q->behind&&hasbg[Y][X])?v.bgp[hasbg[Y][X]]:v.obp[q->pal][p]; } } }
static int first=1; static long chg,sub_n,sub_bad; static int sub_max;
static int step(u8 b){ int have=v.lcd_on&&cmp_frames>=0,bad=0,x,y; s32 okx=v.kx,oky=v.ky; int ost=v.kstate,ofr=v.fight; if(!first&&have) render(); 
  { u8 keep[1]; keep[0]=0; dl1_step(&d,b,&v); }
  if(!first&&have&&d.gb.vblank_seen&&!d.gb.lcd_first){ for(y=0;y<128;y++) for(x=0;x<160;x++){ cmp_px++; if(d.gb.fb[y][x]!=img[y][x]){ bad++; if(bad_ex<6&&bad==1){ bad_ex++; printf("   differs: step %u (%d,%d) core %d layer %d, view %d, lcdc %02x scx %d,%d bgp %02x/%02x dma %d\n",v.frame,x,y,d.gb.fb[y][x],d.gb.layer[y][x],img[y][x],d.gb.line[y].lcdc,d.gb.line[y].scx,d.gb.line[y].scy,d.gb.line[y].bgp,v.bgp[0]|v.bgp[1]<<2|v.bgp[2]<<4|v.bgp[3]<<6,d.latched); } } } cmp_bad+=bad; cmp_frames++; cmp_badframes+=bad!=0; }
  if(!first&&v.any_cell_changed) chg++;
  if(!first&&d.latched&&ofr==DL1_F_RUN&&v.fight==DL1_F_RUN&&ost==v.kstate&&v.kstate!=DL1_KS_HURT){ int e=v.kx-okx,sp=d.shown.w[0x74]<<8|d.shown.w[0x75]; if(e<0)e=-e; e-=sp; if(e<0)e=-e; sub_n++; if(e>1){ sub_bad++; if(e>sub_max) sub_max=e; } }
  first=0; return v.fight; }
static u32 rng=12345; static u32 rnd(void){ rng=rng*1103515245u+12345; return rng>>16; }
static const char*kn[]={"?","kirby","boss","apple","gust","star","air","sparkle","copy","fx","other"};
static const char*sn[]={"stand","walk","jump","fall","duck","fly","inhale","full","fullair","spit","hurt","dead","dance","exhale","swallow"};
static void line(void){ int j; printf("%5d f%d ev%04x K(%d,%d)%s%s%d inv%d hp%d boss%d score%u",v.frame,v.fight,v.events,v.kx>>8,v.ky>>8,sn[v.kstate],v.kfacing?"<":">",v.kanim,v.kinvincible,v.health,v.boss_health,v.score); if(v.nsfx){ printf(" sfx"); for(j=0;j<v.nsfx;j++) printf(" %02x",v.sfx[j]); } if(v.nmusic){ printf(" mus"); for(j=0;j<v.nmusic;j++) printf(" %02x",v.music[j]); }
  printf(" |"); for(j=0;j<v.ngroup;j++) if(v.group[j].kind!=DL1_K_FX||v.group[j].slot<2||getenv("FX")) printf(" %d:%s(%d,%d)n%d%s",v.group[j].slot,kn[v.group[j].kind],v.group[j].x>>8,v.group[j].y>>8,v.group[j].ncell,""); if(getenv("FX")) for(j=0;j<16;j++) if(d.shown.w[0x160+j]) printf(" {%d rec%04x pr%02x%02x pic%02x%02x}",j,d.rec[j],d.shown.w[0x1e1+2*j],d.shown.w[0x1e0+2*j],d.shown.w[0x1c1+2*j],d.shown.w[0x1c0+2*j]); if(getenv("FL")){ printf(" FL"); for(j=0x0b;j<0x18;j++) printf(" %02x",d.shown.h[j]); printf(" D094 %02x D066 %02x D414 %02x",d.shown.w[0x94],d.shown.w[0x66],d.shown.w[0x414]); } printf("\n"); }
/* a 3D character in Kirby's place: walks to and fro, hits the tree every 90 steps, checks the hazard boxes by itself */
static int outside(void){ int i,k,n,hp=6,inv=0,x=30,dir=1,hits=0,hurt=0,taken=0,ref=0; Dl1Hazard h[12]; 
  for(i=0;i<4000&&v.fight<DL1_F_WON;i++){ x+=dir; if(x>95||x<12) dir=-dir; dl1_outside(&d,1,x*256,368*256); step(0); 
    for(k=0;k<v.ngroup;k++) if(v.group[k].kind==DL1_K_KIRBY){ printf("original Kirby shows\n"); return 1; }
    if(v.events&DL1_E_KIRBY_HURT) printf("original Kirby hurt!\n"); if(v.events&DL1_E_BOSS_HURT){ hits++; printf("%5d boss hurt, health %d\n",v.frame,v.boss_health); }
    n=dl1_hazards(&d,h,12); if(inv) inv--; for(k=0;k<n;k++){ int dx=(h[k].x>>8)-x,dy=(h[k].y>>8)-358; if(dx<0)dx=-dx; if(dy<0)dy=-dy; if(dx<(h[k].hw>>8)+6&&dy<(h[k].hh>>8)+8){ if(h[k].kind==DL1_K_APPLE){ if(dl1_take(&d,h[k].slot,1)) taken++; } if(!inv){ hp-=h[k].damage; inv=90; hurt++; printf("%5d 3D character hurt by %s (%d)\n",v.frame,kn[h[k].kind],h[k].damage); } } }
    if(i%90==89){ int r=dl1_hit_boss(&d,i>400?2:1); if(!r) ref++; } }
  printf("outside: fight %d after %d steps, %d boss hits (%d refused), character hurt %d times, %d apples burst, boss %d, original's health %d\n",v.fight,i,hits,ref,hurt,taken,v.boss_health,v.health); return 0; }
static void outside_end(void){ printf("View against the core's picture: %ld frames, %ld frames differ, %ld of %ld pixels (Kirby is left out on purpose)\n",cmp_frames,cmp_badframes,cmp_bad,cmp_px); }
/* the winning player: only what the View shows */
static u8 think(void){ static int t,press; Dl1Hazard h[12]; int n=dl1_hazards(&d,h,12),i,best=-1,bd=9999,kx=v.kx>>8,ky=v.ky>>8; u8 b=0; t++;
  if(v.fight==DL1_F_WON){ for(i=0;i<v.ngroup;i++) if(v.group[i].kind==DL1_K_SPARKLE){ int dx=(v.group[i].x>>8)-kx; u8 m=dx<-6?GB_LEFT:dx>6?GB_RIGHT:0; if(dx<20&&dx>-20&&(t%60)<30) m|=GB_A; return m; } return 0; }
  if(v.fight!=DL1_F_RUN) return 0;
  if(press>0){ press--; return GB_B; }
  if(v.kstate==DL1_KS_FULL||v.kstate==DL1_KS_FULLAIR){ /* loaded: turn to the tree, shoot */
    if(v.kfacing||kx<24) return GB_RIGHT; if(t&1) return 0; press=2; return GB_B; }
  if(v.kstate==DL1_KS_HURT) return 0;
  for(i=0;i<n;i++) if(h[i].kind==DL1_K_GUST){ int dx=(h[i].x>>8)-kx; if(dx>0&&dx<34&&v.konground) return GB_A; }
  for(i=0;i<n;i++) if(h[i].kind==DL1_K_APPLE){ int dx=(h[i].x>>8)-kx,a=dx<0?-dx:dx; if(a<bd){ bd=a; best=i; } }
  if(best>=0){ int dx=(h[best].x>>8)-kx,dy=(h[best].y>>8)-ky,a=dx<0?-dx:dx; u8 to=dx<0?GB_LEFT:GB_RIGHT;
    if(v.kstate==DL1_KS_INHALE) return GB_B;
    if(a<10&&dy<-8) return dx<0&&kx<110?GB_RIGHT:GB_LEFT;          /* not under it */
    if(a<40&&a>=8&&dy>-20&&dy<20){ if(v.kfacing!=(dx<0)) return to; return GB_B; }
    if(a>=40) return to; if(a<26&&kx>12&&kx<100) return dx<0?GB_RIGHT:GB_LEFT; return 0; }
  if(kx>62) b=GB_LEFT; else if(kx<50) b=GB_RIGHT; return b; }
/* the mini boss of the stage: same idea, but he walks about */
static u8 think2(void){ static int t,press; Dl1Hazard h[12]; const GB*g=&d.gb; int n=dl1_hazards(&d,h,12),i,best=-1,bd=9999,bs=boss_slot(g),kx=v.kx>>8,ky=v.ky>>8,bx=0,by=0,dx,a; t++;
  for(i=0;i<n;i++){ if(h[i].slot==bs){ bx=h[i].x>>8; by=h[i].y>>8; } else if(h[i].inhalable||h[i].damage){ int q=(h[i].x>>8)-kx; if(q<0) q=-q; if(q<bd){ bd=q; best=i; } } }
  if(press>0){ press--; return GB_B; }
  dx=bx-kx; a=dx<0?-dx:dx;
  if(v.kstate==DL1_KS_FULL||v.kstate==DL1_KS_FULLAIR){ if(v.kfacing!=(dx<0)) return dx<0?GB_LEFT:GB_RIGHT; if(a<30) return dx<0?GB_RIGHT:GB_LEFT; if(by<ky-24) return 0; if(t&1) return 0; press=2; return GB_B; }
  if(best>=0){ int ex=(h[best].x>>8)-kx,ey=(h[best].y>>8)-ky,e=ex<0?-ex:ex; if(v.kstate==DL1_KS_INHALE) return GB_B; if(e<40&&ey>-20&&ey<20){ if(v.kfacing!=(ex<0)) return ex<0?GB_LEFT:GB_RIGHT; return GB_B; } }
  if(a<56) { if(kx<v.cam_x/256+16||kx>v.cam_x/256+144) return (u8)((dx<0?GB_LEFT:GB_RIGHT)|((t%40)<20?GB_A:0)); return dx<0?GB_RIGHT:GB_LEFT; }
  if(v.kfacing!=(dx<0)) return dx<0?GB_LEFT:GB_RIGHT; return 0; }
/* plays the whole first stage from power on with buttons only and writes them down as a script for gbrun */
static u8 path(int*tx,int*ty){ GB*g=&d.gb; int w=W(0xD03F),h=W(0xD040),room=W(0xD03E),x,y,i,n,cx,cy; static int q[8192]; static s16 from[8192]; const u8*p=rom+0x3B3D; int gx=-1,gy=-1;
  cx=((W(0xD05C)+(W(0xD053)&15))>>4)+W(0xD051); cy=((W(0xD05D)+(W(0xD055)&15)+10)>>4)+W(0xD052); cx--; cy-=2; if(cx<0)cx=0; if(cy<0) cy=0; if(cx>=w)cx=w-1; if(cy>=h)cy=h-1;
  if(room==4){ gx=2; gy=21; } else if(room==0){ gx=78; gy=3; } else for(;*p!=0xFF;p+=9) if(p[0]==0&&p[1]==room&&p[4]==room+1){ gx=p[2]-1; gy=p[3]-2; }
  if(gx<0) return 0; for(i=0;i<w*h;i++) from[i]=-1; n=0; q[n++]=gy*w+gx; from[gy*w+gx]=(s16)(gy*w+gx);
  for(i=0;i<n;i++){ static const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1}; int k; x=q[i]%w; y=q[i]/w; for(k=0;k<4;k++){ int X=x+dx[k],Y=y+dy[k],s; if(X<0||Y<0||X>=w||Y>=h||from[Y*w+X]>=0) continue; s=g->wram[0xA00+g->wram[0x100+Y*w+X]]; if(s==2||s==4||s==5||s==3) continue; from[Y*w+X]=(s16)q[i]; q[n++]=Y*w+X; } }
  i=cy*w+cx; if(from[i]<0&&cy>0) i-=w; if(from[i]<0) { *tx=gx; *ty=gy; return 2; } for(n=0;n<2;n++) i=from[i]; *tx=i%w; *ty=i/w; return (u8)(1+(cx==gx&&cy==gy)*2); }
static int stage(void){ FILE*o=fopen("C:/Games/DreamLand1/work/greens.txt","w"); GB*g=&d.gb; int i,on=0,run=0,last=-1,lr=-1,stuck=0,lx=0,ly=0; u8 b=0,lb=0; 
  dl1_start_fight(&d,rom,sizeof rom); gb_init(g,rom,sizeof rom); g->watch=d.watch; g->watch_fn=on_pc; g->watch_user=&d; d.fight=0; d.over=0; d.fresh=1; d.dance=0; fprintf(o,"# Green Greens from power on, made by dl1bot stage\n");
  for(i=0;i<40000;i++){ int kx=W(0xD05C),ky=W(0xD05D),tx,ty,r; u8 play=g->pc>=0x01F2&&g->pc<0x0205;
    if(W(0xD086)==0&&W(0xD03C)==0) b=(i&8)?GB_START:0;
    else if(!on){ if(play&&W(0xD086)==6){ on=1; b=0; } else b=(i&8)?0:GB_START; }
    else if(W(0xD03E)==2&&boss_slot(g)) b=think2();
    else if(W(0xD03E)==4&&(d.fight>=DL1_F_RUN||W(0xD093))) b=think();
    else { r=path(&tx,&ty); b=0; if(r){ int px=(tx-(W(0xD051)-1))*16+8-(W(0xD053)&15),py=(ty-(W(0xD052)-1))*16+8-(W(0xD055)&15); if(kx<px-5) b|=GB_RIGHT; else if(kx>px+5) b|=GB_LEFT; if(ky-8>py+3&&(i%12)<8) b|=GB_UP; if(r==3&&W(0xD03E)) b=(i%16)<6?GB_UP:0; }
      { Dl1Hazard h[12]; int j,n=dl1_hazards(&d,h,12),f=v.kfacing?-1:1; static int hold; for(j=0;j<n;j++){ int ex=((h[j].x>>8)-(v.kx>>8))*f,ey=(h[j].y>>8)-(v.ky>>8); if(!h[j].damage||ey<-34||ey>26) continue;
          if(ex>-6&&ex<52){ if(ey>-15&&ey<15){ if(v.kstate==DL1_KS_FLY){ b=hold?0:GB_B; hold=!hold; } else b=(u8)((b&~(GB_LEFT|GB_RIGHT))|(i%4<2?GB_UP:0)); } else if(ex>20) b&=(u8)~(f>0?GB_RIGHT:GB_LEFT); break; } } }
      if(kx==lx&&ky==ly) stuck++; else stuck=0; lx=kx; ly=ky; if(stuck>90){ b=(u8)(rnd()&(GB_LEFT|GB_RIGHT|GB_UP|GB_A)); if(stuck>130) stuck=0; } }
    if(b!=lb&&run){ static const char kc[]="ABSTRLUD"; int j; fprintf(o,"%d ",run); for(j=0;j<8;j++) if(lb>>j&1) fputc(kc[j],o); fprintf(o,"%s\n",lb?"":"-"); run=0; } lb=b; run++;
    dl1_step(&d,b,&v); if(W(0xD03E)!=lr||i%1500==0){ lr=W(0xD03E); printf("%6d stage %d room %d scroll %d,%d K %d,%d hp %d lives %d score %u\n",i,W(0xD03B),lr,W(0xD051),W(0xD052),W(0xD05C),W(0xD05D),W(0xD086),W(0xD089),v.score); }
    if(getenv("T0")&&i>=atoi(getenv("T0"))&&i<atoi(getenv("T1"))&&i%atoi(getenv("TS"))==0){ Dl1Hazard h[12]; int j,n=dl1_hazards(&d,h,12); printf("%6d b%02x K %d,%d %s%s bs%d",i,b,v.kx>>8,v.ky>>8,sn[v.kstate],v.kfacing?"<":">",boss_slot(g)); for(j=0;j<n;j++) printf(" [%d %d,%d dm%d inh%d t%02x hp%d]",h[j].slot,h[j].x>>8,h[j].y>>8,h[j].damage,h[j].inhalable,props(g,h[j].slot)[5],W(0xD39A+h[j].slot)); printf("\n"); }
    if(getenv("MAP")&&i==atoi(getenv("MAP"))){ int x,y,w=W(0xD03F),h=W(0xD040); for(y=0;y<h;y++){ printf("%2d ",y); for(x=0;x<w;x++){ int q=g->wram[0xA00+g->wram[0x100+y*w+x]]; putchar(q?q<10?'0'+q:'a'+q-10:'.'); } printf("\n"); } }
    if(v.fight!=last){ last=v.fight; printf("%6d fight %d boss %d hp %d\n",i,last,W(0xD093),W(0xD086)); }
    if(d.fight==DL1_F_LOST_OVER) d.fight=0,d.over=0; if(W(0xD03B)==1&&i>300) { printf("%6d STAGE 2 REACHED\n",i); break; } }
  { static const char kc[]="ABSTRLUD"; int j; fprintf(o,"%d ",run); for(j=0;j<8;j++) if(lb>>j&1) fputc(kc[j],o); fprintf(o,"%s\nregs\n",lb?"":"-"); } fclose(o); return 0; }
int main(int c,char**a){ FILE*f=fopen("C:/Games/DreamLand1/rom/dl1.gb","rb"); int i,win=c>1&&!strcmp(a[1],"win"),ran=c>1&&!strcmp(a[1],"random"),vb=c>2&&!strcmp(a[c-1],"-v"),last=-1,n=6000; u32 h=0; u8 b=0; u32 evs=0; static u8 aud[4096*4]; u32 ah=0;
  if(!f) return 1; fread(rom,1,sizeof rom,f); fclose(f); if(ran&&c>2){ rng=atoi(a[2]); n=3000; }
  { int bs=getenv("BOSS")?atoi(getenv("BOSS")):0; clock_t t=clock(); if(!dl1_start_boss(&d,rom,sizeof rom,bs,getenv("EXTRA")!=0)){ printf("no start\n"); return 1; } printf("%s%s: started in %ld ms, room %d\n",dl1_bosses[bs].name,d.gb.wram[0x1039]?" (Extra)":"",(long)(clock()-t),d.gb.wram[0x103E]); }
  if(c>1&&!strcmp(a[1],"beat")){ int k,won=0,max=0; u32 kinds=0; for(i=0;i<9000&&v.fight<DL1_F_WON_OVER;i++){ GB*g=&d.gb; if(!won) W(0xD086)=6; if(v.fight==DL1_F_RUN&&i%90==0) dl1_hit_boss(&d,1); if(!(i&7)) b=(u8)(rnd()&(rnd()|0x33)&~(GB_START|GB_SELECT)); if(won) b=0; step(b);
      if(d.gb.locked){ printf("locked at %d\n",i); break; } for(k=0;k<v.ngroup;k++) kinds|=1u<<v.group[k].kind; if(v.ngroup>max) max=v.ngroup; if(v.fight!=last){ last=v.fight; printf("  %5d fight %d bar %d of %d Kirby %d at %d,%d groups %d room %d\n",i,last,v.boss_health,v.boss_health_max,v.health,v.kx>>8,v.ky>>8,v.ngroup,W(0xD03E)); if(last==DL1_F_WON) won=i; } }
    printf("  end %d after %d frames of ending, kinds %x, most groups %d; background changed in %ld steps; %ld frames, %ld differ, %ld of %ld pixels\n",i,won?i-won:0,kinds,max,chg,cmp_frames,cmp_badframes,cmp_bad,cmp_px); return 0; }
  if(c>1&&!strcmp(a[1],"outside")){ outside(); outside_end(); return 0; }
  if(c>1&&!strcmp(a[1],"hammer")){ GB*g=&d.gb; int ok=0,last=0,gap=9999,ev=0; for(i=0;i<3000&&v.fight<DL1_F_WON;i++){ int k,b0=v.boss_health; if(dl1_hit_boss(&d,1)) ok++; dl1_outside(&d,1,30*256,368*256); step(0); if(v.boss_health==6&&i<3||(ok&&i<75)){ int q; if(getenv("HV")){ printf("%d slot %d:",i,boss_slot(&d.gb)); for(q=1;q<4;q++) printf(" [act %02x fl %02x st %02x hit %02x pr %02x%02x hp %d rec %04x]",W(0xD160+q),W(0xD190+q),W(0xD1A0+q),W(0xD1B0+q),W(0xD1E1+2*q),W(0xD1E0+2*q),W(0xD39A+q),d.rec[q]); printf("\n"); } } if(v.events&DL1_E_BOSS_HURT){ ev++; if(last&&i-last<gap) gap=i-last; last=i; } }
    printf("hit asked every step: accepted %d, boss hurt %d, smallest gap %d steps, fight %d at step %d\n",ok,ev,gap,v.fight,i); dl1_outside(&d,0,0,0); dl1_retry(&d); 
    { int hits=0; for(i=0;i<3000&&v.fight!=DL1_F_RUN;i++) step(0); ok=0; for(i=0;i<60;i++){ if(i==0||i==10||i==20||i==80){ /* a star of the original's own, laid on him by hand; its own pass 5:43A4 finds the hit */ int bs=boss_slot(g); W(0xD16E)=1; W(0xD1AE)=0x80; W(0xD1BE)=0; W(0xD14E)=W(0xD140+bs); W(0xD15E)=W(0xD150+bs); W(0xD19E)=0; W(0xD1FC)=0xA7; W(0xD1FD)=0x35; W(0xD17E)=W(0xD18E)=200; ok++; } step(0); if(v.events&DL1_E_BOSS_HURT){ hits++; printf("  star laid on him: hurt at %d, reeling %d, health %d\n",i,v.boss_reeling,v.boss_health); } } printf("stars laid %d, hits %d\n",ok,hits); }
    dl1_retry(&d); for(i=0;i<400;i++) step(0); printf("after dl1_retry: fight %d boss %d health %d\n",v.fight,v.boss_health,v.health); return 0; }
  if(c>1&&!strcmp(a[1],"stage")) return stage();
  if(c>1&&!strcmp(a[1],"speed")){ clock_t t=clock(); for(i=0;i<6000;i++) dl1_step(&d,0,&v); printf("%.3f ms per dl1_step\n",(clock()-t)*1000.0/CLOCKS_PER_SEC/6000); t=clock(); for(i=0;i<10;i++) dl1_start_fight(&d,rom,sizeof rom); printf("%.1f ms per dl1_start_fight\n",(clock()-t)*1000.0/CLOCKS_PER_SEC/10); return 0; }
  for(i=0;i<n;i++){ int m; if(win) b=think(); else if(ran){ if(!(i&7)) b=(u8)(rnd()&(rnd()|0x33)&~(GB_START|GB_SELECT)); } else b=0;
    step(b); evs|=v.events; m=dl1_audio(&d,(s16*)aud,4096); { int k; for(k=0;k<m*4;k++) ah=ah*31+aud[k]; if(m<790||m>810) if(v.lcd_on) printf("   audio %d samples\n",m); }
    if(vb?(v.events||v.fight!=last||i%4==0):(v.fight!=last||(v.events&(DL1_E_KIRBY_HURT|DL1_E_BOSS_HURT|DL1_E_STAR|DL1_E_SWALLOWED|DL1_E_BOSS_DEAD|DL1_E_KIRBY_DEAD)&&!ran))) line();
    last=v.fight; h=h*31+dl_crc(&d.gb.fb[0][0],23040); if(!ran&&(v.fight==DL1_F_WON_OVER||v.fight==DL1_F_LOST_OVER)) break; if(ran&&v.fight==DL1_F_LOST_OVER) { dl1_retry(&d); first=1; } }
  printf("background cells changed in %ld steps; Kirby's |dx| = the original's own speed (D074/75) except in %ld of %ld steps (largest gap %d/256)\n",chg,sub_bad,sub_n,sub_max);
  printf("end: step %u fight %d hp %d boss %d; picture hash %08x sound hash %08x events seen %04x\n",v.frame,v.fight,v.health,v.boss_health,h,ah,evs);
  printf("View against the core's picture: %ld frames, %ld frames differ, %ld of %ld pixels; lost VRAM/OAM writes %u/%u\n",cmp_frames,cmp_badframes,cmp_bad,cmp_px,d.gb.lost_vram,d.gb.lost_oam);
  return 0; }
