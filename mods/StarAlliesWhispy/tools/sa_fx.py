"""sa_fx.py <recipes.txt> <Star Allies romfs> <Deluxe romfs> <out romfs or -> <out folder for the tables> [whispy | yggy] : Star Allies' effects for the fights against Whispy and Yggy: his files converted, and the tables number -> file and set.
Of each file only the sets the fight uses; '*' = all. The bosses with an entry in bosses.py have boss_fx.py, which takes the common ones over from here."""
import sys, os, subprocess
H = os.path.dirname(os.path.abspath(__file__))
SETS = {'Attribute': ('Step/Common/Attribute', 'NormalLanding NormalRun NormalRunStart'), 'Damage': ('Step/Common/Damage', 'EneHit HitLightCombo WindHit'), 'DarkStar': ('Step/Enemy/DarkStar', 'DarkStarAuraExplosion DarkStarMoveAura'),
        'EnemyCommon': ('Step/Enemy/Common', 'EnemyDeath EnemyDeathS SleepBubble Smoke WakeupSplash'), 'Farewell': ('Step/Enemy/Whispywoods', 'HelperBirth HelperBirthAfterHeart HelperBirthSingleHeart'), 'Fighter': ('Common/Hero/Fighter', '*'), 'Parasol': ('Common/Hero/Parasol', '*'),
        'HeroCommon': ('Common/Hero/Common', 'AbilityGet CombinationAttackChargeMaxWait DeadStar DeadTailStar FuttobashiSmoke HelperBirth HelperBirthAfterHeart HelperBirthSingleHeart HelperDying HelperDyingEnd HelperDyingStart HelperDyingVanish HelperHelp HelperInfoNotice HelperJump InvalidSpark ItemGet Kibidango KibidangoAura KibidangoBreak KibidangoBreakAura KibidangoStart KibidangoTail PointStarGetShine RecoveryMax SpaceJump ThrowBackLine'),
        'Whispy': ('Step/Enemy/Whispywoods', 'AirBallBreak AirBallSpit AirBallTail Appear Burn BurnedSmoke BurnedSmokeMouth BurstFruitCooling BurstFruitExplosion BurstFruitFire BurstFruitItemAppear BurstFruitRelease DarkAirBallBreak DarkAirBallSpit DarkAirBallTail DarkAura DarkAuraBody DarkAuraBodyAppear DarkStarAppear DarkStarAura DeathExplosionL DeathExplosionS FireDamageSmoke GrowthSmoke JumpSmoke LandingDecoupling LandingSmoke LeafFall LeafFallAppleFall LeafFallDeath Vacuum VacuumSpit VacuumSweat')}
FOLK = {'Burningleo': ('Step/Enemy/Burningleo', 'BurningLeoAttack BurningLeoBall'), 'Bladeknight': ('Step/Enemy/Bladeknight', 'Attack'), 'Chilly': ('Step/Enemy/Chilly', 'IceChillyAttack')}      # the enemies only Whispy drops
YGGY = {**SETS, 'Whispy': (SETS['Whispy'][0], SETS['Whispy'][1] + ' BladoGroundHit BladoRolling BladoRollingGround BurnEx LandingSmokeEx LeafFallAppleFallEx VacuumEx'), 'Como': ('Step/Enemy/Como', '*'), 'StickEnemy': ('Step/Enemy/StickEnemy', 'StickSpearAttackLine'), 'Burningleo': ('Step/Enemy/Burningleo', 'BurningLeoAttack BurningLeoBall'),
        'WaterEnemy': ('Step/Enemy/WaterEnemy', 'Attack AttackStart Bubble CeilingWait JumpBigStart JumpEnd JumpStart Move'), 'Block': ('Step/Block/Common', 'ChainBreak')}
def rows(sets, R):
    out = []
    for f, (path, st) in sets.items():
        for q in ([r[2] for r in R if r[1] == path] if st == '*' else st.split()): out += [(int(r[0]), 'StarAllies/' + f, q, q) for r in R if r[1] == path and r[2] == q] or [(-1, 'StarAllies/' + f, q, q)]
    return sorted(set(out))
def main(rec, S, D, out, to, who='whispy'):
    R = [l.rstrip('\n').split('\t') for l in open(rec)]; sets = YGGY if who == 'yggy' else {**SETS, **FOLK}; line = lambda L: ''.join('    {%d, "%s", "%s", "%s"},\n' % r for r in L)
    if to != '-':
        for n, s in (('fx_table.h', {**SETS, **FOLK}), ('fx_table_yggy.h', YGGY)):
            with open(to + '/' + n, 'w', newline='\n') as f: f.write("/* made by tools/sa_fx.py: his effect number, the converted file (romfs ptcl/<file>.ptcl.cmp), the set in it */\nstatic const struct { int id; const char *file, *set, *his; } fx_tab[] = {\n" + line(rows(s, R)) + '};\n')
        with open(to + '/fx_rows_ability.h', 'w', newline='\n') as f: f.write('/* made by tools/sa_fx.py: what every fight needs: the abilities of those who can be player two, Fighter and Parasol */\n' + line(rows({k: SETS[k] for k in ('Fighter', 'Parasol')}, R)))
    if out != '-':
        for f, (path, st) in sets.items():
            r = subprocess.run([sys.executable, H + '/port_effects.py', S + '\\ptcl\\' + path.replace('/', '\\') + '.ptcl.cmp', D, out + '\\ptcl\\StarAllies\\' + f + '.ptcl.cmp', *([] if st == '*' else st.split())], capture_output=True, text=True, errors='replace')
            if r.returncode: sys.exit('%s: %s' % (f, r.stderr[-600:]))
        print(len(sets), 'files of effects')
if __name__ == '__main__': main(*sys.argv[1:7])
