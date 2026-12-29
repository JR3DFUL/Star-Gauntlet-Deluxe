"""Which Star Allies boss room the converters work on: the environment setting SA_BOSS, whispy (as before) or yggy."""
import os
BOSS = os.environ.get('SA_BOSS', 'whispy')
# room file; scenery set; background; light file; first tile kept (x, y); his place and the heroes' start in pixels; place of the background; his model
W = {'whispy': dict(room='Boss01', deco='Grass', bg='Bg04', light='LightBoss', at=(90, 2), boss=(1824, 96), start=(1624, 96), bgpos=(17, 6.5, -33), model='Model', zones=True),
     'yggy': dict(room='Boss04', deco='PlanetGrass', bg='Bg01', light='Light01', at=(74, 1), boss=(1568, 80), start=(1368, 80), bgpos=(-10, 6.5, -43), model='ModelEx', zones=False)}[BOSS]
