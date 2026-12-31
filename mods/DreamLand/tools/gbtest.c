/* gbtest.c: hand-made self-tests of the core (CPU flags, cycle counts, interrupts, timer, HALT, DMA, PPU timing) */
#include "../src/gb.c"
#include <stdio.h>
#include <string.h>
static u8 rom[0x8000]; static GB g; static int bad,ran;
#define CK(c,...) do{ ran++; if(!(c)){ if(bad++<30){ printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } }while(0)
static void prog(const u8*p,int n){ memset(rom,0,sizeof rom); memcpy(rom+0x200,p,n); gb_init(&g,rom,sizeof rom); g.lcdc=0; g.ime=0; g.ie=0; g.iflag=0; g.pc=0x200; g.sp=0xDFF0; }
#define PR(...) do{ static const u8 p_[]={__VA_ARGS__}; prog(p_,sizeof p_); }while(0)
static int bitadd(int a,int b,int c,int*h,int*cy){ int i,s=0; for(i=0;i<8;i++){ int x=(a>>i&1)+(b>>i&1)+c; s|=(x&1)<<i; c=x>>1; if(i==3)*h=c; } *cy=c; return s; }
/* clocks/4 of every opcode, condition not met; E = with condition met */
static const u8 T0[256]={1,3,2,2,1,1,2,1,5,2,2,2,1,1,2,1, 1,3,2,2,1,1,2,1,3,2,2,2,1,1,2,1, 2,3,2,2,1,1,2,1,2,2,2,2,1,1,2,1, 2,3,2,2,3,3,3,1,2,2,2,2,1,1,2,1,
 1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1, 1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1, 1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1, 2,2,2,2,2,2,1,2,1,1,1,1,1,1,2,1,
 1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1, 1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1, 1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1, 1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1,
 2,3,3,4,3,4,2,4,2,4,3,0,3,6,2,4, 2,3,3,0,3,4,2,4,2,4,3,0,3,0,2,4, 3,3,2,0,0,4,2,4,4,1,4,0,0,0,2,4, 3,3,2,1,0,4,2,4,3,2,4,1,0,0,2,4};
int main(void){
  int a,b,c,op,i; 
  /* 1. ALU: 8 operations x 256 x 256 x carry, against a bit by bit adder */
  PR(0); for(op=0;op<8;op++) for(a=0;a<256;a++) for(b=0;b<256;b++) for(c=0;c<2;c++){ int h=0,cy=0,r=0,f=0,cin=0;
    if(op<2){ cin=op==1?c:0; r=bitadd(a,b,cin,&h,&cy); f=(h?FH:0)|(cy?FC:0); }
    else if(op==2||op==3||op==7){ cin=op==3?c:0; r=bitadd(a,b^255,1-cin,&h,&cy); f=FN|(h?0:FH)|(cy?0:FC); }
    else if(op==4){ r=a&b; f=FH; } else if(op==5) r=a^b; else r=a|b; if(!r) f|=FZ; if(op==7) r=a;
    g.r[rA]=a; g.r[rF]=c?FC:0; alu(&g,op,b); CK(g.r[rA]==r&&g.r[rF]==f,"alu%d %02x %02x c%d -> %02x %02x want %02x %02x",op,a,b,c,g.r[rA],g.r[rF],r,f); }
  /* 2. DAA after real decimal sums and differences */
  for(a=0;a<100;a++) for(b=0;b<100;b++) for(c=0;c<2;c++){ int A=a/10*16+a%10,B=b/10*16+b%10,s=a+b+c,d=a-b-c;
    PR(0x88,0x27); g.r[rA]=A; g.r[rB]=B; g.r[rF]=c?FC:0; gb_step(&g); gb_step(&g); CK(g.r[rA]==(s%100)/10*16+s%10&&!!(g.r[rF]&FC)==(s>99)&&!!(g.r[rF]&FZ)==(s%100==0)&&!(g.r[rF]&(FH|FN)),"daa + %d %d %d",a,b,c);
    PR(0x98,0x27); g.r[rA]=A; g.r[rB]=B; g.r[rF]=c?FC:0; gb_step(&g); gb_step(&g); { int dd=(d+200)%100; CK(g.r[rA]==dd/10*16+dd%10&&!!(g.r[rF]&FC)==(d<0),"daa - %d %d %d",a,b,c); } }
  /* 3. rotates/shifts CB 00-3F and the A forms, from the definition by bit lists */
  for(op=0;op<8;op++) for(a=0;a<256;a++) for(c=0;c<2;c++){ int bt[8],o[8],cy=0,r=0; for(i=0;i<8;i++) bt[i]=a>>i&1;
    for(i=0;i<8;i++) switch(op){ case 0:o[i]=bt[(i+7)&7];cy=bt[7];break; case 1:o[i]=bt[(i+1)&7];cy=bt[0];break; case 2:o[i]=i?bt[i-1]:c;cy=bt[7];break; case 3:o[i]=i<7?bt[i+1]:c;cy=bt[0];break;
      case 4:o[i]=i?bt[i-1]:0;cy=bt[7];break; case 5:o[i]=i<7?bt[i+1]:bt[7];cy=bt[0];break; case 6:o[i]=bt[i^4];cy=0;break; case 7:o[i]=i<7?bt[i+1]:0;cy=bt[0];break; }
    for(i=0;i<8;i++) r|=o[i]<<i;
    for(b=0;b<8;b++){ memset(rom,0,sizeof rom); rom[0x200]=0xCB; rom[0x201]=op*8+b; g.pc=0x200; g.r[rH]=0xC0; g.r[rL]=0x40; if(b==6) g.wram[0x40]=a; else g.r[b]=a; if(b==4||b==5) g.r[b]=a; g.r[rF]=c?FC:0; { u64 t=g.cycles; gb_step(&g); CK(g.cycles-t==(b==6?16:8),"cb cyc"); }
      CK((b==6?g.wram[0x40]:g.r[b])==r&&g.r[rF]==((r?0:FZ)|(cy?FC:0)),"cb%d r%d %02x",op,b,a); }
    if(op<4){ PR(0); rom[0x200]=op*8+7; g.r[rA]=a; g.r[rF]=c?FC:0; gb_step(&g); CK(g.r[rA]==r&&g.r[rF]==(cy?FC:0),"rota%d",op); } }
  /* 4. INC/DEC, BIT/RES/SET, ADD HL, ADD SP, CPL/SCF/CCF, 16 bit */
  for(a=0;a<256;a++) for(c=0;c<2;c++){ PR(0x04,0x05); g.r[rB]=a; g.r[rF]=c?FC:0; gb_step(&g); CK(g.r[rB]==((a+1)&255)&&g.r[rF]==((c?FC:0)|((a&15)==15?FH:0)|(a==255?FZ:0)),"inc %x",a);
    g.r[rB]=a; g.r[rF]=c?FC:0; gb_step(&g); CK(g.r[rB]==((a-1)&255)&&g.r[rF]==((c?FC:0)|FN|((a&15)==0?FH:0)|(a==1?FZ:0)),"dec %x",a);
    for(i=0;i<8;i++){ PR(0); rom[0x200]=0xCB; rom[0x201]=0x41+i*8; rom[0x202]=0xCB; rom[0x203]=0x81+i*8; rom[0x204]=0xCB; rom[0x205]=0xC1+i*8; g.r[rC]=a; g.r[rF]=c?FC:0; gb_step(&g); CK(g.r[rF]==((c?FC:0)|FH|((a&1<<i)?0:FZ)),"bit"); gb_step(&g); CK(g.r[rC]==(a&~(1<<i)),"res"); gb_step(&g); CK(g.r[rC]==(a|1<<i),"set"); }
    for(b=0;b<256;b+=5){ u16 s=0xDF00+b,w=(u16)(s+(s8)a); int h,cy; bitadd(b,a,0,&h,&cy); PR(0); rom[0x200]=0xF8; rom[0x201]=a; rom[0x202]=0xE8; rom[0x203]=a; g.sp=s; gb_step(&g); CK(rr(&g,2)==w&&g.r[rF]==((h?FH:0)|(cy?FC:0)),"ldhl"); gb_step(&g); CK(g.sp==w&&g.r[rF]==((h?FH:0)|(cy?FC:0)),"addsp"); } }
  for(a=0;a<65536;a+=77) for(b=0;b<65536;b+=991){ PR(0x09); srr(&g,2,(u16)a); srr(&g,0,(u16)b); g.r[rF]=FZ|FN; gb_step(&g); CK(rr(&g,2)==(u16)(a+b)&&g.r[rF]==(FZ|(((a%4096)+(b%4096))/4096?FH:0)|((a+b)/65536?FC:0)),"addhl"); }
  PR(0x2F,0x37,0x3F,0x3F); g.r[rA]=0x35; g.r[rF]=FZ; gb_step(&g); CK(g.r[rA]==0xCA&&g.r[rF]==(FZ|FN|FH),"cpl"); gb_step(&g); CK(g.r[rF]==(FZ|FC),"scf"); gb_step(&g); CK(g.r[rF]==FZ,"ccf"); gb_step(&g); CK(g.r[rF]==(FZ|FC),"ccf2");
  PR(0xF5,0xC1,0xC5,0xF1); g.r[rA]=0x12; g.r[rF]=0xF0; gb_step(&g);gb_step(&g); CK(rr(&g,0)==0x12F0,"push/pop"); g.r[rC]=0xFF; gb_step(&g);gb_step(&g); CK(g.r[rF]==0xF0,"pop af low bits"); CK(g.sp==0xDFF0,"sp");
  /* 5. clocks of every opcode, flags chosen so that conditions fail, then hold */
  for(c=0;c<2;c++) for(op=0;op<256;op++){ int want=T0[op],cc=(op>>3)&3,isc=(op&0xE7)==0x20||(op&0xE7)==0xC0||(op&0xE7)==0xC2||(op&0xE7)==0xC4; u64 t; if(!want||op==0xCB||op==0x10||op==0x76) continue;
    PR(0); rom[0x200]=op; rom[0x201]=0x80; rom[0x202]=0xC1; g.r[rH]=0xC1; g.r[rB]=g.r[rD]=0xC2; g.r[rF]=0; if(isc){ int met=c; g.r[rF]=(cc==0||cc==2)?(met?0:0xF0):(met?0xF0:0); if(met) want+=(op&0xE7)==0x20?1:(op&0xE7)==0xC0?3:(op&0xE7)==0xC2?1:3; }
    t=g.cycles; gb_step(&g); CK(g.cycles-t==(u64)want*4,"op %02x met%d: %d clocks, want %d",op,c,(int)(g.cycles-t),want*4); }
  for(op=0x40;op<256;op++){ u64 t; PR(0); rom[0x200]=0xCB; rom[0x201]=op; g.r[rH]=0xC1; t=g.cycles; gb_step(&g); CK(g.cycles-t==((op&7)==6?(op<0x80?12:16):8),"cb %02x clocks",op); }
  /* 6. interrupts: order, 5 cycles, EI one instruction late, RETI, HALT, HALT bug */
  PR(0xFB,0x00,0x00); g.ie=0x1F; g.iflag=0x14; gb_step(&g); CK(g.pc==0x201&&!g.ime,"ei late"); gb_step(&g); CK(g.pc==0x202&&g.ime,"after ei"); { u64 t=g.cycles; gb_step(&g); CK(g.pc==0x50&&g.cycles-t==20&&g.iflag==0x10&&!g.ime&&g.wram[0x1FEE]==0x02&&g.wram[0x1FEF]==0x02,"timer int first"); }
  rom[0x50]=0xD9; gb_step(&g); CK(g.pc==0x202&&g.ime,"reti"); gb_step(&g); CK(g.pc==0x60,"joypad int next");
  PR(0xFB,0xF3,0x00); g.ie=1; g.iflag=1; gb_step(&g);gb_step(&g);gb_step(&g); CK(g.pc==0x203,"ei di: no interrupt");
  PR(0x76,0x04); g.ie=4; for(i=0;i<20;i++) gb_step(&g); CK(g.halted&&g.pc==0x201,"halt waits"); g.iflag=4; gb_step(&g); CK(!g.halted&&g.pc==0x202&&g.r[rB]==1&&g.iflag==4,"halt with ime=0 goes on without the interrupt");
  PR(0x76,0x04,0x00); g.ie=4; g.iflag=4; g.r[rB]=0; gb_step(&g);gb_step(&g);gb_step(&g); CK(g.r[rB]==2&&g.pc==0x202,"halt bug: next byte twice (B=%d pc=%x)",g.r[rB],g.pc);
  /* 7. timer: rates, reload and interrupt, DIV */
  { static const int per[4]={1024,16,64,256}; for(a=0;a<4;a++){ PR(0); g.div=0; g.tac=4|a; g.tima=0; for(i=0;i<per[a]*10/4;i++) tick(&g); CK(g.tima==10,"timer rate %d: %d",a,g.tima); g.tma=0xF0; g.tima=0xFF; g.iflag=0; for(i=0;i<per[a]/4;i++) tick(&g); CK(g.tima==0&&!g.iflag,"overflow shows 0 first"); tick(&g); CK(g.tima==0xF0&&g.iflag==4,"reload+int"); } }
  PR(0); g.div=0; for(i=0;i<64*5;i++) tick(&g); CK(g.div>>8==5,"div rate"); io_write(&g,4,9); CK(g.div==0,"div reset");
  /* 8. DMA: 160 cycles; joypad; PPU: line and frame length, LYC, mode times */
  PR(0); for(i=0;i<160;i++) g.wram[0x300+i]=i^0x5A; bus_write(&g,0xFF46,0xC3); for(i=0;i<160;i++) tick(&g); CK(g.dma_on,"dma still on"); tick(&g); CK(!g.dma_on&&!memcmp(g.oam,g.wram+0x300,160),"dma data");
  PR(0); joy_set(&g,0x10,GB_A|GB_START|GB_LEFT); CK(joy_read(&g)==(0xD0|(15&~9)),"joy buttons %x",joy_read(&g)); joy_set(&g,0x20,GB_A|GB_START|GB_LEFT); CK(joy_read(&g)==(0xE0|(15&~2)),"joy pad"); CK(g.iflag&16,"joy int");
  PR(0x18,0xFE); g.r[rA]=0; io_write(&g,0x45,100); io_write(&g,0x41,0x40); io_write(&g,0x40,0x91); { int m[4]={0},t,ly100=0,st=0,vb=0; for(t=0;t<17556;t++){ int o=g.iflag; tick(&g); m[g.mode]+=4; if((g.iflag&~o)&2){ st++; ly100=g.ly; g.iflag&=~2; } if((g.iflag&~o)&1) vb++; } CK(st==1&&ly100==100,"lyc int once at 100 (%d,%d)",st,ly100); CK(vb==1,"one vblank a frame"); CK(m[1]==4560&&m[2]==144*80&&m[3]==144*172&&m[0]==144*204,"mode times %d %d %d %d",m[0],m[1],m[2],m[3]); }
  { u64 t; gb_frame(&g,0); t=g.cycles; gb_frame(&g,0); CK(g.cycles-t<=70224+12&&g.cycles-t>=70224-12,"frame length %d",(int)(g.cycles-t)); while(gb_audio(&g,0,4096)); for(i=0,a=0;i<100;i++){ gb_frame(&g,0); a+=gb_audio(&g,0,4096); } CK(a>=79999&&a<=80001,"100 frames = 80000 samples: %d",a); }
  /* 9. PPU picture: sprites priority, 10 a line, 8x16, window */
  PR(0x18,0xFE); for(i=0;i<16;i++){ g.vram[16+i]=0xFF; g.vram[32+i]=(i&1)?0:0xFF; g.vram[48+i]=(i&1)?0xFF:0; } g.bgp=g.obp0=0xE4; g.obp1=0x1B; g.wx=87; g.wy=40; for(i=0;i<1024;i++) g.vram[0x1C00+i]=2;
  for(i=0;i<12;i++){ g.oam[i*4]=16; g.oam[i*4+1]=8+i*10; g.oam[i*4+2]=1; } 
  g.oam[48]=26; g.oam[49]=20; g.oam[50]=1; g.oam[52]=26; g.oam[53]=18; g.oam[54]=2; g.oam[56]=60; g.oam[57]=100; g.oam[58]=3; g.oam[59]=0x80; g.oam[60]=60; g.oam[61]=20; g.oam[62]=3; g.oam[63]=0x10;
  io_write(&g,0x40,0xF3); gb_frame(&g,0); gb_frame(&g,0); 
  CK(g.fb[0][0]==3&&g.layer[0][0]==2&&g.fb[0][8]==0&&g.fb[0][95]==3&&g.fb[0][100]==0&&g.fb[0][110]==0,"10 sprites a line"); CK(g.fb[10][10]==1&&g.fb[10][17]==1&&g.layer[10][13]==2+13&&g.fb[10][18]==3&&g.layer[10][18]==2+12,"smaller X in front"); 
  CK(g.fb[39][100]==0&&g.fb[40][79]==0&&g.fb[40][80]==1&&g.layer[40][80]==1&&g.fb[143][159]==1,"window place"); CK(g.fb[50][95]==1&&g.layer[50][95]==1,"sprite behind"); CK(g.fb[50][12]==1&&g.layer[50][12]==2+15,"palette 1: %d %d",g.fb[50][12],g.layer[50][12]);
  printf("%d checks, %d failed\n",ran,bad); return bad!=0; }
