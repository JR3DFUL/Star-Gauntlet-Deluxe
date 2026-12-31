"""The enemies Whispy Woods drops: Burning Leo, Blade Knight with his sword, and Chilly; for Yggy (SA_BOSS=yggy) Burning Leo and the water enemy. Models and the animations their scripts play, from the person's own Star Allies files:
python port_surface.py port_folk.py <SA romfs> <DX romfs> <out romfs>. Output is game data: keep it on this PC."""
import sys, os; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres, port_whispy as p; from port_weapons import motions; from convert_whispy import pack
S, D, O = sys.argv[1:4]; dx = D + r'\gfx\Step\Chara\WhispyWoods'; host = fres.load(dx + r'\Model.bfres.cmp'); mo = fres.load(dx + r'\Motion.bfres.cmp'); keep = dict(p.MATS)
def out(f, b): os.makedirs(os.path.dirname(O + f), exist_ok=True); open(O + f, 'wb').write(pack(b)); print(f, len(b))
p.SCALE = 1.; p.TURN = 0.; p.SHIFT = (0., 0., 0.); p.HELPERS = []; p.SEE_THROUGH = {'FaceC'}
BODY, PART, EYES = ('WhispyC', .9), ('WhispyC', .9, 'Whispy_partsC'), ('EyeC', .01)
EVERY = ('DamageEtc', 'Damage', 'Fall', 'Wait', 'Walk', 'Landing', 'Jump', 'JumpEnd', 'Death', 'DeathWait', 'LookAround', 'Faint')      # what every enemy may be asked for
FOLK = (('Burningleo', 'StarBurningleo', {'MainC': BODY, 'HairC': PART, 'FaceC': EYES}, ()),
        ('Bladeknight', 'StarBladeknight', {'BodyC': BODY}, ()),
        ('Chilly', 'StarChilly', {'BodyC': BODY, 'FaceC': EYES}, ('IceBlizzard', 'IceBlizzardEnd')))
YGGY = os.environ.get('SA_BOSS') == 'yggy'
if YGGY: FOLK = (FOLK[0], ('WaterEnemy', 'StarWaterEnemy', {'BodyC': BODY, 'FaceC': EYES}, ('SquatStart', 'WaterRide')))
for his, ours, mats, more in FOLK:
    H = S + r'\gfx\Common\Hero' + '\\' + his; p.MATS.clear(); p.MATS.update(keep); p.MATS.update(mats); out(r'\gfx\Step\Chara' + '\\' + ours + r'\Model.bfres.cmp', p.port(host, fres.load(H + r'\Model.bfres.cmp')))
    sa = fres.load(H + r'\Motion.bfres.cmp'); n = [a for a in fres.info(sa)['frames'] if a.startswith('Enemy') or a in EVERY or a in more]; m, l = motions(mo, [('SA_' + a, sa, a) for a in n]); out(r'\gfx\Step\Chara' + '\\' + ours + r'\Motion.bfres.cmp', m); print(ours, len(l), 'animations')
if YGGY: sys.exit()
# the sword in Blade Knight's hand: it has no moves of its own for his attacks, it only lies on the bone of the hand
p.MATS.clear(); p.MATS.update(keep); p.MATS.update({'SwordC': BODY, 'JewelC': PART}); sw = fres.load(S + r'\gfx\Common\Hero\Kirby\Sword\Sword.bfres.cmp')
out(r'\gfx\Step\Chara\StarSword\Model.bfres.cmp', p.port(host, sw)); m, l = motions(mo, [('SA_Carry', sw, 'Carry')]); out(r'\gfx\Step\Chara\StarSword\Motion.bfres.cmp', m)
