/* gbrun.c: the bare core on the command line.  gbrun <script> [-hash]
   script, one order per line (# = remark):
     <frames> <keys>     runs so many frames with these keys held: A B S(elect) T(start) R L U D, - = none
     save <file> / load <file>        whole machine state (a local file: never pass it on, it holds what the ROM made)
     ram <hex from> <hex count>       prints memory as numbers
     oam / map <9800|9C00>            prints the sprites / the tile map
     regs / poke <hex adr> <hex val>
     until <hex adr> <hex val> <max frames>   runs with no keys until that byte has that value */
#include "../src/gb.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static GB g; static u8 rom[1<<21];
static u32 fh=2166136261u,sh=2166136261u;
static void one(u8 k){ int i,n; static s16 a[GB_ABUF][2]; gb_frame(&g,k); for(i=0;i<23040;i++) fh=(fh^g.fb[0][i])*16777619u; n=gb_audio(&g,a[0],GB_ABUF); for(i=0;i<n;i++) sh=(sh^(u16)a[i][0]^(u32)(u16)a[i][1]<<16)*16777619u; }
int main(int c,char**v){ FILE*f=fopen("C:/Games/DreamLand1/rom/dl1.gb","rb"); char l[300],w[200]; u32 n,a,b,m; int i;
  if(!f||c<2) return printf("gbrun <script>\n"),1; n=(u32)fread(rom,1,sizeof rom,f); fclose(f); gb_init(&g,rom,n); if(!(f=fopen(v[1],"r"))) return printf("no script\n"),1;
  while(fgets(l,sizeof l,f)){ if(l[0]=='#'||l[0]=='\n') continue;
    if(l[0]>='0'&&l[0]<='9'){ u8 k=0; const char*q; w[0]=0; sscanf(l,"%u %s",&n,w); for(q=w;*q;q++) k|=*q=='A'?1:*q=='B'?2:*q=='S'?4:*q=='T'?8:*q=='R'?16:*q=='L'?32:*q=='U'?64:*q=='D'?128:0; while(n--) one(k); }
    else if(sscanf(l,"save %s",w)==1){ FILE*o=fopen(w,"wb"); if(o){ fwrite(&g,1,sizeof g,o); fclose(o); } }
    else if(sscanf(l,"load %s",w)==1){ FILE*o=fopen(w,"rb"); const u8*r=g.rom; if(o){ fread(&g,1,sizeof g,o); fclose(o); g.rom=r; g.watch=0; } }
    else if(sscanf(l,"ram %x %x",&a,&n)==2){ for(i=0;i<(int)n;i++){ if(i%16==0) printf("%s%04x:",i?"\n":"",a+i); printf(" %02x",gb_peek(&g,(u16)(a+i))); } printf("\n"); }
    else if(!strncmp(l,"oam",3)){ for(i=0;i<40;i++) if(g.oam[i*4]) printf("%2d y%d x%d tile %02x attr %02x\n",i,g.oam[i*4],g.oam[i*4+1],g.oam[i*4+2],g.oam[i*4+3]); }
    else if(sscanf(l,"map %x",&a)==1){ for(i=0;i<1024;i++) printf("%02x%s",g.vram[(a+i)&0x1FFF],i%32==31?"\n":" "); }
    else if(!strncmp(l,"regs",4)) printf("pc %04x sp %04x af %02x%02x bc %02x%02x de %02x%02x hl %02x%02x bank %d ly %d frame %u\n",g.pc,g.sp,g.r[7],g.r[6],g.r[0],g.r[1],g.r[2],g.r[3],g.r[4],g.r[5],g.bank1,g.ly,g.frame);
    else if(sscanf(l,"poke %x %x",&a,&b)==2) gb_poke(&g,(u16)a,(u8)b);
    else if(sscanf(l,"until %x %x %u",&a,&b,&m)==3){ while(m--&&gb_peek(&g,(u16)a)!=b) one(0); printf("until %04x=%02x: %s at frame %u\n",a,b,gb_peek(&g,(u16)a)==b?"yes":"NO",g.frame); }
    else printf("? %s",l); }
  printf("frames %u picture hash %08x sound hash %08x lost writes %u/%u | stage %d room %d scroll %d,%d Kirby %d,%d health %d lives %d boss %d score %u\n",g.frame,fh,sh,g.lost_vram,g.lost_oam,gb_peek(&g,0xD03B),gb_peek(&g,0xD03E),gb_peek(&g,0xD051),gb_peek(&g,0xD052),gb_peek(&g,0xD05C),gb_peek(&g,0xD05D),gb_peek(&g,0xD086),gb_peek(&g,0xD089),gb_peek(&g,0xD093),(gb_peek(&g,0xD08B)|gb_peek(&g,0xD08C)<<8|gb_peek(&g,0xD08D)<<16)*10);
  return 0; }
