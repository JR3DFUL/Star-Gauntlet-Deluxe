"""port_weapons.py plus the dark heart that leaves him when he is beaten (Step/Enemy/DarkStar, under the name DarkStar), and the glow of the stars when asked.

    python port_weapons_extras.py <Star Allies romfs> <Deluxe romfs> <output romfs> [glow]

Input and output are game data: keep them on this PC."""
import os, sys
s = open(__import__('os').path.dirname(__import__('os').path.abspath(__file__)) + '/port_weapons.py', encoding='utf-8').read()
a = "'DropStar': SA + "; assert s.count(a) == 1; s = s.replace(a, "'DarkStar': SA + r'\\gfx\\Step\\Enemy\\DarkStar', 'DropStar': SA + ")
if 'glow' in sys.argv: b = " if p.mats[p.shape(i)['mat']] != 'LightC'"; assert s.count(b) == 1; s = s.replace(b, ''); sys.argv.remove('glow')
exec(compile(s, 'port_weapons', 'exec'))
