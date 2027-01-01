"""Which Star Allies boss room the converters work on: the environment setting SA_BOSS, whispy (as before) or yggy."""
import os
BOSS = os.environ.get('SA_BOSS', 'whispy')
# room file; scenery set; background; light file; first tile kept (x, y); his place and the heroes' start in pixels; place of the background; his model
W = {'whispy': dict(room='Boss01', deco='Grass', bg='Bg04', light='LightBoss', at=(90, 2), boss=(1824, 96), start=(1624, 96), bgpos=(17, 6.5, -33), model='Model', zones=True),
     'yggy': dict(room='Boss04', deco='PlanetGrass', bg='Bg01', light='Light01', at=(74, 1), boss=(1568, 80), start=(1368, 80), bgpos=(-10, 6.5, -43), model='ModelEx', zones=False),
     'bknight': dict(room='Boss19', deco='Altar', bg='Bg03', light='Light03', at=(0, 1), boss=(256, 80), start=(152, 80), bgpos=(16, 5, 0), model='Model', zones=False,
                     pose={'Altar01': ('Altar01__Main', -1)}),      # BGAltarCtrl with isInitOpenFlower: the altar stands at the last frame of its opening (Gimmick.BGAltarCtrl.Master, phase 2)
     'fire': dict(room='Boss13', deco='FortWall', bg='Bg01', light='Light02', at=(0, 1), boss=(256, 80), start=(152, 80), bgpos=(20, -70, -30), model='Model', zones=False),
     'ice': dict(room='Boss12', deco='FortInternal', bg='Bg02', light='Light02', at=(0, 1), boss=(256, 80), start=(152, 80), bgpos=(0, 0, 0), model='Model', zones=False),
     'thunder': dict(room='Boss14', deco='FortCore', bg='Bg01', light='Light01', at=(0, 1), boss=(264, 80), start=(200, 80), bgpos=(16.5, 5, -0.3), model='Model', zones=False),
     'iceex': dict(room='Boss15', deco='PlanetSnow', bg='Bg01', light='Light01', at=(0, 1), boss=(256, 80), start=(152, 80), bgpos=(0, 0, 0), model='Model', zones=False),
     'fireex': dict(room='Boss16', deco='PlanetVolcano', bg='Bg01', light='Light02', at=(0, 1), boss=(256, 80), start=(152, 80), bgpos=(0, 0, 0), model='Model', zones=False),
     'thunderex': dict(room='Boss17', deco='Altar', bg='Bg01', light='Light01', at=(0, 1), boss=(256, 80), start=(152, 80), bgpos=(16, 5, 0), model='Model', zones=False),
     'hiness': dict(room='Boss18', deco='Altar', bg='Bg01', light='Light01', at=(0, 1), boss=(256, 80), start=(152, 80), bgpos=(16, 5, 0), model='Model', zones=False),
     'mknight': dict(room='Boss08', deco='Remains', bg='Bg02', light='Light02', at=(13, 5), boss=(472, 144), start=(376, 144), bgpos=(2, 110, -100), model='Model', zones=False),
     'dedede': dict(room='Boss05', deco='DededeCastle', bg='Bg05', light='Light01', at=(69, 0), size=(34, 60), boss=(1360, 752), start=(1288, 752), bgpos=(80, 0, 0), model='Model', zones=False),
     'ponkon': dict(room='Boss09', deco='FortEntrance', bg='Bg01', light='Light01', at=(17, 0), size=(50, 28), boss=(640, 96), start=(608, 96), bgpos=(0, 0, 0), model='Model', zones=False, lamps=[('Step\\Gimmick\\PonkonBattle\\Door01', (42, 6, 0))]),
     'void': dict(room='Boss20', deco='FinalInside', bg='Bg01', light='Light01', at=(0, 1), boss=(256, 80), start=(168, 80), bgpos=(15, 6, 8), model='Model', zones=False, scene='Level5\\Stage1\\Step03'),      # the flat phases stand in the scenery of another room (Gimmick.LastBattleField: addDecoExt(251), the game's list of rooms 4d17b0); start: the way in number 1 of the four, one for every phase
     'voidex': dict(room='Boss21', deco='FinalInside', bg='Bg01', light='Light01', at=(0, 1), boss=(256, 80), start=(168, 80), bgpos=(15, 6, 8), model='Model', zones=False, scene='Level5\\Stage1\\Step03'),
     'kracko': dict(room='Boss11', deco='PlanetRemains', bg='Bg01', light='Light01', at=(6, 9), boss=(352, 208), start=(280, 208), bgpos=(41, -40, -80), model='Model', zones=False)}[BOSS]
