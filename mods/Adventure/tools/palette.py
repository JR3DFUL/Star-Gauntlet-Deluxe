"""palette.py: works out the 64 colours of the 2C02 from the levels of its picture signal and writes src/nes_rgb.h.
The chip sends no colours but a square wave between two of its voltage levels at one of 12 phases; a television turns that into brightness and two colour differences.
Levels (volts, black = 0.518, white = 1.962) are the known measured ones of the chip."""
import math,sys
LO=[0.350,0.518,0.962,1.550]; HI=[1.094,1.506,1.962,1.962]; B,W=0.518,1.962
SAT=float(sys.argv[1]) if len(sys.argv)>1 else 0.75; HUE=math.radians(float(sys.argv[2]) if len(sys.argv)>2 else 120)
def col(n):
    h=n&15; l=n>>4; lo,hi=LO[l],HI[l]
    if h>13: lo=hi=B
    elif h==0: lo=hi
    elif h==13: hi=lo
    y=i=q=0
    for p in range(12):
        v=((hi if (h+p)%12<6 else lo)-B)/(W-B); a=math.pi*p/6+HUE; y+=v/12; i+=v*math.cos(a)/6; q+=v*math.sin(a)/6
    i*=SAT; q*=SAT; o=[y+0.956*i+0.621*q,y-0.272*i-0.647*q,y-1.106*i+1.703*q]
    return [max(0,min(255,round(255*max(0,c)**(2.2/2.2)))) for c in o]
if __name__=='__main__':
    c=[col(n) for n in range(64)]
    open('C:/Games/Adventure/src/nes_rgb.h','w').write('/* made by tools/palette.py */\nconst u32 nes_rgb[64]={\n'+''.join('  '+','.join('0x%02X%02X%02X'%tuple(x) for x in c[r:r+16])+',\n' for r in range(0,64,16))+'};\n')
    for n in (0x01,0x11,0x21,0x31,0x05,0x15,0x25,0x35,0x16,0x26,0x27,0x28,0x29,0x2A,0x2C,0x00,0x10,0x20,0x30,0x0D,0x0F): print(hex(n),c[n])
