"""gbdis.py: SM83 disassembler.
 gbdis.py <bank> <start hex> <count or end hex>   linear listing of a piece
 gbdis.py refs <hex addr>                         every instruction-like reference (3-byte absolute) to an address, all banks
 gbdis.py func <bank> <hex>                       follows the code from an entry (jumps inside), prints it sorted
"""
import sys
R='b c d e h l (hl) a'.split(); RR='bc de hl sp'.split(); RP='bc de hl af'.split(); CC='nz z nc c'.split()
AL=['add a,','adc a,','sub ','sbc a,','and ','xor ','or ','cp ']; RO='rlc rrc rl rr sla sra swap srl'.split()
rom=open('C:/Games/DreamLand1/rom/dl1.gb','rb').read()
def at(b,a,n=1): o=a if a<0x4000 else b*0x4000+(a&0x3fff); return rom[o:o+n]
def dis(b,a):
    """(text, length, target, kind)  kind: ''/jp/jr/call/ret/jpc/callc/retc"""
    d=at(b,a,3); o=d[0]; d=d+b'\0\0\0'; x,y,z=o>>6,o>>3&7,o&7; p,q=y>>1,y&1; n=d[1]; nn=d[1]|d[2]<<8; rel=(a+2+(n-256 if n>127 else n))&0xffff
    H=lambda v:'$%04X'%v; h=lambda v:'$%02X'%v
    if x==1: return ('halt',1,None,'') if o==0x76 else ('ld %s,%s'%(R[y],R[z]),1,None,'')
    if x==2: return AL[y]+R[z],1,None,''
    if x==0:
        if z==0:
            if y==0: return 'nop',1,None,''
            if y==1: return 'ld (%s),sp'%H(nn),3,None,''
            if y==2: return 'stop',2,None,''
            if y==3: return 'jr '+H(rel),2,rel,'jp'
            return 'jr %s,%s'%(CC[y-4],H(rel)),2,rel,'jpc'
        if z==1: return ('add hl,'+RR[p],1,None,'') if q else ('ld %s,%s'%(RR[p],H(nn)),3,None,'')
        if z==2: m=['(bc)','(de)','(hl+)','(hl-)'][p]; return ('ld a,'+m if q else 'ld %s,a'%m),1,None,''
        if z==3: return ('dec ' if q else 'inc ')+RR[p],1,None,''
        if z==4: return 'inc '+R[y],1,None,''
        if z==5: return 'dec '+R[y],1,None,''
        if z==6: return 'ld %s,%s'%(R[y],h(n)),2,None,''
        return 'rlca rrca rla rra daa cpl scf ccf'.split()[y],1,None,''
    if z==0:
        if y<4: return 'ret '+CC[y],1,None,'retc'
        return [('ldh ($FF%02X),a'%n),('add sp,'+h(n)),('ldh a,($FF%02X)'%n),('ld hl,sp+'+h(n))][y-4],2,None,''
    if z==1:
        if not q: return 'pop '+RP[p],1,None,''
        return [('ret',1,None,'ret'),('reti',1,None,'ret'),('jp (hl)',1,None,'ret'),('ld sp,hl',1,None,'')][p]
    if z==2:
        if y<4: return 'jp %s,%s'%(CC[y],H(nn)),3,nn,'jpc'
        return [('ld ($FF00+c),a',1,None,''),('ld (%s),a'%H(nn),3,None,''),('ld a,($FF00+c)',1,None,''),('ld a,(%s)'%H(nn),3,None,'')][y-4]
    if z==3:
        if y==0: return 'jp '+H(nn),3,nn,'jp'
        if y==1:
            c=n; k=c>>3&7; r=R[c&7]; return ('%s %s'%(RO[k],r) if c<64 else '%s %d,%s'%(['','bit','res','set'][c>>6],k,r)),2,None,''
        if y==6: return 'di',1,None,''
        if y==7: return 'ei',1,None,''
    if z==4 and y<4: return 'call %s,%s'%(CC[y],H(nn)),3,nn,'callc'
    if z==5:
        if not q: return 'push '+RP[p],1,None,''
        if p==0: return 'call '+H(nn),3,nn,'call'
    if z==6: return AL[y]+h(n),2,None,''
    if z==7: return 'rst $%02X'%(y*8),1,y*8,'call'
    return 'db '+h(o),1,None,'ret'
BR=1
def line(b,a):
    t,n,g,k=dis(b,a); return '%d:%04X %-9s %s'%(b if a>=0x4000 else 0,a,at(b,a,n).hex(),t),n,g,k
def func(b,a,lim=600):
    seen={}; todo=[a]
    while todo and len(seen)<lim:
        a=todo.pop()
        while a not in seen and a<0x8000:
            l,n,g,k=line(b,a); seen[a]=(l,n)
            if k in('jp','jpc') and g is not None and (g<0x4000 or b): todo.append(g)
            if k in('jp','ret'): break
            a+=n
    return seen
if __name__=='__main__':
    v=sys.argv
    if v[1]=='refs':
        t=int(v[2],16)
        for o in range(len(rom)-2):
            if rom[o+1]==t&255 and rom[o+2]==t>>8 and rom[o] in(0xea,0xfa,0x21,0x11,0x01,0xcd,0xc3,0xca,0xc2,0xda,0xd2,0xc4,0xcc,0xd4,0xdc,0x08):
                b=o>>14; print(line(b,(o&0x3fff)+(0x4000 if b else 0))[0])
    elif v[1]=='func':
        s=func(int(v[2]),int(v[3],16)); pr=None
        for a in sorted(s):
            if pr is not None and a!=pr: print('   ...')
            print(s[a][0]); pr=a+s[a][1]
    else:
        b=int(v[1]); a=int(v[2],16); e=int(v[3],16); 
        if e<a: e=a+e
        while a<e: l,n,g,k=line(b,a); print(l); a+=n
