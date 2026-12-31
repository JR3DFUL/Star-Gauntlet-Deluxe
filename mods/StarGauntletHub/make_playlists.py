"""make_playlists.py : writes playlists.json, the original games' boss rush line-ups (facts from wikirby.com/wiki/Boss_Endurance) for the later playlist screen.
A fight is a list of opponents in the original's order; "boss" is our id in bosses.json where that very version is tracked, else null (= not there yet)."""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
SA, DX = "Kirby Star Allies", "Kirby's Return to Dream Land Deluxe"
IDS = {(SA, 'Whispy Woods'): 'whispy', (SA, 'Yggy Woods'): 'yggy'}
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'bosses.json'), encoding='utf-8') as f:
    IDS.update({(DX, b['name']): b['id'] for b in json.load(f)['bosses'] if b['game'] == DX})
# id, name, game, order (fixed / random), how many at the end keep their place, things to heal, health of the player in percent, fights
L = []


def add(i, name, game, order, last, heal, health, fights):
    L.append(dict(id=i, name=name, game=game, order=order, fixed_last=last, healing=heal, health=health, fights=[dict(name=f.strip(), boss=IDS.get((game, f.strip()))) for f in fights.split(';')]))


A = 'Ambush Type A; Bonkers; Puppet Waddle Dee; Mr. Frosty; King Dedede'
B = 'Ambush Type B; Chef Kawasaki; Anger Masker x2; Vividria; Bugzzy'
K = 'Pon & Con; Kracko, Twin Kracko'
C = 'Yggy Woods; Ambush Type C; Bonkers; Blizzard Guard & Sizzle Guard; Twin Frosty; King Dedede; Ambush Type D; Bugzzy; Chef Kawasaki; Floaty the Cell Core x2; Twin Vividria; Meta Knight; Goldon & Silvox; Kracko, Twin Kracko; Francisca (2nd)'
C3 = C + '; Flamberge (2nd); Zan Partizanne (2nd); Hyness; Morpho Knight'
for i, n, heal, health, f in (
        ('sa-1', 'Sweet Breeze', '6 Maxim Tomatoes', 100, 'Whispy Woods; %s; Meta Knight' % A),
        ('sa-2', 'Mild Stroll', '5 Maxim Tomatoes, 1 Energy Drink', 100, 'Whispy Woods; King Dedede; %s; %s; Meta Knight' % (B, K)),
        ('sa-3', 'Zesty Expedition', '4 Maxim Tomatoes, 2 Energy Drinks', 100, 'Whispy Woods; King Dedede; %s; Meta Knight; %s; Francisca' % (B, K)),
        ('sa-4', 'Spicy Adventure', '3 Maxim Tomatoes, 3 Energy Drinks', 100, 'Whispy Woods; %s; %s; Meta Knight; %s; Flamberge' % (A, B, K)),
        ('sa-5', 'Sizzling Threat', '2 Maxim Tomatoes, 4 Energy Drinks', 80, 'Whispy Woods; %s; %s; Meta Knight; %s; Zan Partizanne; Hyness' % (A, B, K)),
        ('sa-6', 'Fiery Showdown', '1 Maxim Tomato, 5 Energy Drinks', 80, C + '; Hyness; Morpho Knight'),
        ('sa-7', 'Infernal Crisis', '6 Energy Drinks', 80, C3 + '; Void Termina (story)'),
        ('sa-8', 'Soul Melter', '6 small tomatoes', 70, C3 + '; Void Termina (Soul Melter), Void Soul'),
        ('sa-9', 'Soul Melter EX', '2 Maxim Tomatoes, 2 Energy Drinks, 2 small tomatoes', 100,
         'Parallel Woods; Ambush Type E; Mr. Frosty & Floaty the Cell Core x2; Anger Masker x2; Twin Bonkers; Goldon & Silvox; Parallel Twin Kracko, Parallel Big Kracko; Ambush Type F; Chef Kawasaki & Two Face x4; '
         'Vividria, Blizzard Guard & Sizzle Guard; Twin Bugzzy; Francisca (Soul Melter EX); Flamberge (Soul Melter EX); Zan Partizanne (Soul Melter EX); Parallel Meta Knight; Parallel Dedede; Corrupt Hyness; '
         'The Three Mage-Sisters; Morpho Knight EX; Void Termina (The True Destroyer of Worlds), Void')):
    add(i, n, SA, 'fixed', 0, heal, health, f)
add('dx-arena', 'The Arena', DX, 'random', 3, None, 100, 'Whispy Woods; Mr. Dooter; Fatty Puffer; Goriath; Grand Doomer; Metal General; Landia; Sphere Doomers; Mid-Boss All Stars 1; '
    'Mid-Boss All Stars 2; Lor & Magolor; Magolor; Magolor (second form)')
add('dx-true', 'The True Arena', DX, 'random within its three groups', 6, None, 100, 'Whispy Woods EX; Mr. Dooter EX; Fatty Puffer EX; Goriath EX; Metal General EX; Sphere Doomers EX; Mid-Boss All Stars 1 EX; Mid-Boss All Stars 2 EX; '
    'Grand Doomer EX; Landia EX; Electricky Dooter; Fiery Puffer; Hydriath; Rampaging Doomers; Crowned Doomer; HR-D3; Lor EX & Magolor; Magolor EX; Galacta Knight; Master Crown; Magolor Soul')
SU, T, R = 'Kirby Super Star Ultra', 'Kirby: Triple Deluxe', 'Kirby: Planet Robobot'
add('nes', 'V.S. BOSS!', "Kirby's Adventure", 'fixed', 0, None, 100, 'Whispy Woods; Paint Roller; Mr. Shine & Mr. Bright; Kracko Jr., Kracko; Heavy Mole; Meta Knight; King Dedede; Nightmare')
add('dl2', 'BOSS', "Kirby's Dream Land 2", 'fixed', 0, None, 100, 'Whispy Woods; Nruff and Nelly; Sweet Stuff; Ice Dragon; Mr. Shine & Mr. Bright; Kracko; King Dedede; Dark Matter')
add('dl3', 'Boss Butch', "Kirby's Dream Land 3", 'fixed', 0, 'none', 100, 'Whispy Woods; Acro; Pon & Con; Ado; King Dedede; Dark Matter & Zero')
add('k64', 'Boss Battles', 'Kirby 64: The Crystal Shards', 'fixed', 0, 'none', 100, 'Whispy Woods; Pix; Acro; Magman; HR-H & HR-E; Miracle Matter; 0\u00b2')
add('ssu-arena', 'The Arena', SU, 'random', 1, None, 100, 'Whispy Woods; Lololo & Lalala; Kracko; King Dedede; Dyna Blade; Fatty Whale; Chameleo Arm; Computer Virus; Wham Bam Rock; Twin Woods; Combo Cannon; Heavy Lobster; Reactor; Meta Knight; '
    'Galactic Nova Nucleus; Mid-Boss All Stars 1 (Chef Kawasaki, Bonkers, Bugzzy); Mid-Boss All Stars 2 (Poppy Bros. Sr., Mr. Frosty, Iron Mam, Jukid); Bandana Waddle Dee; Marx')
add('ssu-helper', 'Helper to Hero', SU, 'fixed', 0, None, 100, 'Whispy Woods; Mid-Boss All Stars 1; Kracko (alt.); King Dedede; Dyna Blade; Fatty Whale (alt.); Chameleo Arm (alt.); Mid-Boss All Stars 2; Twin Woods (alt.); Heavy Lobster (alt.); '
    'Computer Virus (alt.); Meta Knight; Wham Bam Rock (alt.), Wham Bam Jewel')
add('ssu-true', 'The True Arena', SU, 'random', 4, None, 100, "Whispy's Revenge; Lololo & Lalala's Revenge; Kracko Jr.'s Revenge; Kracko's Revenge; Kabula; True Mid-Boss All Stars (Mr. Tick-Tock, Grand Wheelie, Phan Phan, Fire Lion); Masked Dedede; Wham Bam Jewel; "
    'Galacta Knight; Marx Soul')
add('mirror', 'Boss Endurance', 'Kirby & The Amazing Mirror', 'random', 2, '4 Maxim Tomatoes', 100, 'Mid-Bosses 1 (Mr. Frosty, Bonkers, Phan Phan); Mid-Bosses 2 (Waddle Dee, Bombar, Box Boxer); Mid-Bosses 3 (Batafire, Boxy, Master Hand); King Golem; Moley; Kracko; '
    'Mega Titan; Gobbler; Wiz; Dark Meta Knight (first battle); Master Hand & Crazy Hand; Dark Meta Knight (second battle); Dark Mind')
add('squeak', 'Boss Endurance', 'Kirby: Squeak Squad', 'fixed', 0, None, 100, 'King Dedede; Mrs. Moley; Mecha-Kracko; Yadgaine; Bohboh; Daroach; Meta Knight; Dark Daroach & Dark Nebula')
add('td-arena', 'The Arena', T, 'random', 3, None, 100, "Flowery Woods; Paintra; Kracko; Coily Rattler; Pyribbit; Mid-Boss All Stars 1 (Grand Wheelie, Bonkers, Hornhead); Mid-Boss All Stars 2 (Mr. Frosty, Flame Galboros, Gigant Edge, Blocky); "
    "Masked Dedede, Masked Dedede's Revenge; Queen Sectonia; Flowered Sectonia")
add('td-true', 'The True Arena', T, 'random', 4, None, 100, "Flowery Woods DX; Paintra DX; Kracko DX; Coily Rattler DX; Pyribbit DX; Mid-Boss All Stars 1 DX; Mid-Boss All Stars 2 DX; Queen Sectonia DX; Shadow Dedede; Dark Meta Knight's Revenge; Soul of Sectonia")
add('pr-arena', 'The Arena', R, 'fixed', 0, 'one thing after every fight', 100, 'Clanky Woods; Holo Defense API; Susie; Mid-Boss All Stars 1 (Kibble Blade, Blocky, King Doo, Dubior); Mecha Knight; Dedede Clone, Dedede Clones & D3; C.O.G.S.; '
    'Mid-Boss All Stars 2 (Security Force, Miasmoros, Bonkers, Telepathos); Mecha Knight+; President Haltmann; Star Dream')
add('pr-true', 'The True Arena', R, 'fixed', 0, 'one thing after most fights', 100, 'Clanky Woods 2.0; Holo Defense API 2.0; Susie 2.0; Mid-Boss All Stars 1 2.0; Stock Mecha Knight; Dedede Clone 2.0, Dedede Clones & D3 2.0; C.O.G.S., Core Kabula; Mid-Boss All Stars 2 2.0; '
    'President Haltmann 2.0; Dark Matter Blade, Sectonia Clone; Galacta Knight Returns; Star Dream Soul OS')
F = 'Kirby and the Forgotten Land'
add('fl-meta', 'Meta Knight Cup', F, 'random', 1, '6 Maxim Tomatoes, 1 Energy Drink', 100, 'Wild Frosty & Wild Bonkers; Wild Edge & Fleurina; Gorimondo; Tropic Woods; Clawroline; Meta Knight')
add('fl-ultimate', 'The Ultimate Cup', F, 'random', 4, '6 Tomatoes, 1 Energy Drink', 100, 'Wild Frosty & Wild Bonkers; Wild Edge & Fleurina; Gorimondo; Tropic Woods; Clawroline; Meta Knight; King Dedede; Sillydillo; Forgo Dedede; Leongar; Fecto Forgo; Fecto Elfilis')
add('fl-z', 'The Ultimate Cup Z', F, 'random', 5, '6 Tomatoes, 1 Cherry', 100, 'Wild Frosty & Wild Edge; Wild Bonkers & Fleurina; Phantom Gorimondo; Phantom Tropic Woods; Phantom Clawroline; Phantom King Dedede; Phantom Sillydillo; Phantom Meta Knight; Phantom Forgo Dedede; Forgo Leon; '
    'Morpho Knight; Chaos Elfilis')
known = {b['id'] for b in json.load(open(os.path.join(HERE, 'bosses.json'), encoding='utf-8'))['bosses']}
assert all(f['boss'] is None or f['boss'] in known for p in L for f in p['fights'])
with open(os.path.join(HERE, 'playlists.json'), 'w', encoding='utf-8', newline='\n') as o:
    o.write('{"about": "Boss rush line-ups of the original games for the later playlist screen; made by make_playlists.py. boss: id in bosses.json, null = not there yet. No screen uses this file yet.",\n "playlists": [\n')
    o.write(',\n'.join('  ' + json.dumps(p, ensure_ascii=False) for p in L) + '\n]}\n')
print(len(L), 'line-ups,', sum(len(p['fights']) for p in L), 'fights,', sum(f['boss'] is not None for p in L for f in p['fights']), 'with a boss of ours')
