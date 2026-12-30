/* adv_portrait.c - the bosses of Kirby's Adventure in their stages, for the "up next" display of the rest rooms, and the original Kirby's faces. The original program plays the
   fight from the player's own ROM; taken is a real moment of it: the pose the boss shows most often, near the middle, with the stage around him and without Kirby and the things
   that fly about. Pictures are 0xAARRGGBB with the console's colours (nes_rgb), alpha 0 = nothing there. */
#include "adv.h"
static Adv pd; static AdvView pv; static struct { u32 h; int n, cost, at; } pose[128];
#define PH 175
/* everything that belongs to the boss: what the original marks as one with his hit record, and what it draws glued to him from another slot (Kracko's rim, the Wizard's cloak) */
static int figure(const AdvGroup *g){ int t=adv_bosses[pd.boss].type; if(t==0x30) return g->kind==ADV_K_BOSS; return g->kind==ADV_K_BOSS&&(g->type==t||(t==0x4E&&g->type==0x62)); }
static int boss_box(int *b,u32 *hash){ int n=0,i; b[0]=b[1]=9999; b[2]=b[3]=-9999; *hash=0;
  for(i=0;i<pv.ngroup;i++){ AdvGroup *g=&pv.group[i]; int x,y; if(!figure(g)) continue; x=(g->x>>8)-(pv.cam_x>>8); y=(g->y>>8)-(pv.cam_y>>8); n++; *hash+=g->hash*(2u*g->back+1);
    if(x+g->minx<b[0]) b[0]=x+g->minx; if(y+g->miny<b[1]) b[1]=y+g->miny; if(x+g->maxx>b[2]) b[2]=x+g->maxx; if(y+g->maxy>b[3]) b[3]=y+g->maxy; } return n; }
static int ab_(int v){ return v<0?-v:v; }
/* draws the groups that pass, the lower hardware number in front */
static void paint(u32 *out,int w,int h,int ox,int oy,int (*want)(const AdvGroup*),u8 *top){ int i,m,p; for(i=0;i<w*h;i++) top[i]=255;
  for(i=0;i<pv.ngroup;i++){ AdvGroup *g=&pv.group[i]; if(!want(g)) continue; for(m=0;m<g->ncell;m++){ AdvCell *l=&g->cell[m]; for(p=0;p<128;p++) if(l->px[p]){ int x=(g->x>>8)-ox+l->dx+p%8,y=(g->y>>8)-oy+l->dy+p/8; if(x<0||y<0||x>=w||y>=h||top[y*w+x]<=l->oam) continue;
      top[y*w+x]=l->oam; out[y*w+x]=0xFF000000u|nes_rgb[pv.obj[l->pal][l->px[p]]&63]; } } } }
static u8 top_[PH*256];
/* out: 256 x 175 pixels; box = the boss in it: left, top, right, bottom (right and bottom exclusive). 1 = done, 0 = not the known ROM or no figure */
static int go(int i){ u8 b=0; int j; pd.n.ram[0x597]=pd.n.ram[0x596]; (void)i; if(pd.boss==ADV_META&&pv.fight==ADV_F_INTRO) for(j=9;j<18;j++) if(pd.n.wram[0x128+j]==5) b=(pd.n.wram[0x74+j]|pd.n.wram[0x86+j]<<8)>(pd.n.wram[0x75]|pd.n.wram[0x87]<<8)?NES_RIGHT:NES_LEFT;      /* he waits until Kirby has taken the sword */
  adv_step(&pd,b,&pv); return pv.fight; }
__declspec(dllexport) int adv_portrait(const u8 *rom,u32 size,int boss,u32 *out,int *box){ int best=-1,i,j,q,x,y,run=0,two=boss==ADV_SHINE,many; for(j=0;j<128;j++) pose[j].n=0;
  if(boss<0||boss>=ADV_BOSSES||!adv_start_boss(&pd,rom,size,boss,0)) return 0; many=adv_bosses[boss].type==0x30;
  for(i=0;i<(int)sizeof pv;i++) ((u8*)&pv)[i]=0;
  for(i=0;i<5000&&run<1000;i++){ int b[4],n,c; u32 k; if(go(i)>ADV_F_RUN) break; if(pv.fight!=ADV_F_RUN||!pv.shown) continue; run++; n=boss_box(b,&k); if(!n||(two&&n<2)||(pv.events&ADV_E_BOSS_HURT)) continue; if(b[0]<8||b[1]<0||b[2]>256||b[3]>PH) continue;
    c=many?-n*400:two?ab_(b[2]-b[0]-90)+ab_(b[3]-b[1]-60)/2:0; c+=ab_((b[0]+b[2])/2-(boss==ADV_WHISPY?(b[0]+b[2])/2:152))+ab_((b[1]+b[3])/2-100)/2; if(two||many) k=0;
    j=0; while(j<127&&pose[j].n&&pose[j].h!=k) j++; if(!pose[j].n){ pose[j].h=k; pose[j].cost=1<<30; } if(pose[j].h!=k) continue; pose[j].n++; if(c<pose[j].cost){ pose[j].cost=c; pose[j].at=i; } }
  for(j=0;j<128;j++) if(pose[j].n&&(best<0||pose[j].n>pose[best].n)) best=j; if(best<0) return 0;
  adv_retry(&pd); for(i=0;i<(int)sizeof pv;i++) ((u8*)&pv)[i]=0; pd.blind=1; for(i=0;i<pose[best].at;i++) go(i); pd.blind=0; go(i); { u32 k; if(!boss_box(box,&k)||(!two&&!many&&k!=pose[best].h)) return 0; }
  for(y=0;y<PH;y++) for(x=0;x<256;x++) out[y*256+x]=0xFF000000u|nes_rgb[pv.bg[y][x<pv.x0?pv.x0:x]&63]; q=0; paint(out,256,PH,pv.cam_x>>8,pv.cam_y>>8,figure,top_); return 1; }
static int is_kirby(const AdvGroup *g){ return g->kind==ADV_K_KIRBY; }
/* The original Kirby himself (1993), for the player's face in the health display and in the character select. out: 4 pictures of 32 x 32: well (standing), tired (ducking), hurt, beaten;
   each the picture of that state seen longest. box: 4 x left, top, right, bottom. 1 = all four found */
__declspec(dllexport) int adv_kirby(const u8 *rom,u32 size,u32 *out,int *box){ static struct { u32 h; int n; u32 px[32*32]; } f[4][24]; static u8 tp[32*32]; int i,s,j,q,x,y,all=1,down=0,hurt=0,stood=0; u8 *z=(u8*)f; for(i=0;i<(int)sizeof f;i++) z[i]=0;
  if(!adv_start_boss(&pd,rom,size,ADV_PAINT,0)) return 0; for(i=0;i<(int)sizeof pv;i++) ((u8*)&pv)[i]=0;
  for(i=0;i<4000&&pv.fight!=ADV_F_LOST_OVER;i++){ u8 b=i%400>250&&i%400<360?NES_DOWN:0; int g; down=b?down+1:0; stood=b?0:stood+1; adv_step(&pd,b,&pv); hurt=pv.kstate==ADV_KS_HURT; if(i==1200) pd.n.ram[0x597]=0;
    s=pv.fight==ADV_F_LOST?3:hurt?2:down>12?1:!pv.kinvincible&&stood>40&&!pv.kvx&&!pv.kvy?0:-1; if(s<0||pv.fight==ADV_F_LOST_OVER) continue; for(g=0;g<pv.ngroup;g++) if(is_kirby(&pv.group[g])) break; if(g==pv.ngroup) continue;
    j=0; while(j<23&&f[s][j].n&&f[s][j].h!=pv.group[g].hash) j++; if(f[s][j].n++&&f[s][j].h==pv.group[g].hash) continue; if(f[s][j].n>1) continue; f[s][j].h=pv.group[g].hash; paint(f[s][j].px,32,32,(pv.kx>>8)-16,(pv.ky>>8)-16,is_kirby,tp); }
  for(s=0;s<4;s++){ int best=0,*b=box+s*4; for(j=1;j<24;j++) if(f[s][j].n>f[s][best].n) best=j; if(!f[s][best].n) all=0; b[0]=b[1]=32; b[2]=b[3]=0;
    for(y=0;y<32;y++) for(x=0;x<32;x++){ q=f[s][best].px[y*32+x]!=0; out[s*1024+y*32+x]=f[s][best].px[y*32+x]; if(q){ if(x<b[0]) b[0]=x; if(y<b[1]) b[1]=y; if(x>=b[2]) b[2]=x+1; if(y>=b[3]) b[3]=y+1; } } }
  return all; }
