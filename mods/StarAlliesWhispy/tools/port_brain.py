"""Whispy's Star Allies attack order for Deluxe: python port_brain.py <Deluxe romfs> <output romfs>

Normal phase only (Brain.Exec). Order and waits are Star Allies'. Left out because Deluxe has no such move yet: the fruit bombs after
the vacuum (and their wait of 100). The angry phase (Brain.ExecAngry) is still Deluxe's.
"""
import os
import struct
import sys

import basil

OBJ = 'Scn.Step.Boss.Whispy.Brain'
d = bytearray(open(sys.argv[1] + r'\basil\ScnStep.bin', 'rb').read())
at = None
i = 0x10
while at is None:
    i = d.find(b'XBIN4\x12\x02\x00', i)
    o = basil.Obj(bytes(d[i:i + struct.unpack_from('<I', d, i + 8)[0] + 4]))
    if o.name == OBJ: at = i
    i += 16
H = {basil.crc('Scn.Step.Boss.Whispy.' + n): n.split('(')[0].split('.')[-1] for n in ('EnemyReqBuff.Add(int,int,int)', 'SetNextState.FallApple(int)', 'SetNextState.ShotAirBall(int,int,int)', 'SetNextState.FallEnemy(int)', 'SetNextState.Vacuum()', 'Brain.ChooseEnemyRand()')}
link = {H[h]: i for i, h in enumerate(o.xref) if h in H}
num = {struct.unpack_from('<i', o.data, k)[0]: k for k in range(0, len(o.data), 4)}
code = [0x00ffffb6, 0x00ffffbf]


def call(name, *args, op=0x12):
    for z, v in enumerate(args): code.append(0x0b | z << 8 | num[v] << 16)
    code.append(op | link[name] << 16)


def wait(n): code.extend([0x0b | num[n] << 16, 0xffff00c1])


top = len(code)
for _ in range(3): call('Add', 115, 0, 0)
call('FallApple', 60); wait(200)
call('ShotAirBall', 2, 30, 20); wait(120)
call('ShotAirBall', 4, 30, 2); wait(120)
call('Vacuum'); wait(120)
call('ChooseEnemyRand', op=0x10); call('FallEnemy', 50); wait(200)
call('ShotAirBall', 2, 30, 20); wait(120)
call('ShotAirBall', 4, 30, 2); wait(120)
_, F, rec = o.classes()[0]
start = {f: a for f, a, _ in F}; a = start['void Exec()']; old = [o.u(z) for z in range(a, a + 4 * 61, 4)]
assert old[60] & 0xffff == 0xff18, 'the loop jump is not where it was'      # a jump goes to its own place + the number in it
code.append(0xff18 | (top - len(code)) % 65536 << 16)
assert len(code) <= len(old), len(code)
struct.pack_into('<%dI' % len(code), d, at + a, *code)
p = sys.argv[2] + r'\basil\ScnStep.bin'; os.makedirs(os.path.dirname(p), exist_ok=True); open(p, 'wb').write(d); print('  wrote', p, len(code), 'of', len(old), 'words')
