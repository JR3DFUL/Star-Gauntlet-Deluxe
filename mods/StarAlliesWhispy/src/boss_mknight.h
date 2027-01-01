/* boss_mknight.h : Meta Knight of Star Allies (map/Step/Etc/Arena/Boss08). See boss_kracko.h */
#define BOSS_ID "mknight"
#define ARENA_COUNT 1           /* the arena counts one lost try more in map 261, which is Arena/Boss08, his (17680c; 170ff0: fight number 2 is map 261; the maps by name: 253 is Arena/Boss01) */
#define OX 13.0f                /* script world minus Deluxe room (which.py: at) */
#define OY 5.0f
#define VARIATION 1             /* 1 = the master, 2 = his doubles, 3 = the one of the credits */
#define MODEL 0
#define MODEL_INIT ""
#define BOSS_CLASS "Scn.Step.Chara.MetaKnight.MetaKnight"
#define BOSS_CAT 80
#define BOSS_KIND 9
#define BOSS_BODY "MetaKnight.MetaKnight"
#define BLOW_FULL 700
#define STAGE_W 60              /* the size in the head of his room file (Boss08.dat) */
#define STAGE_H 30
#define CAM_X 29.5f
#define CAM_Y 14.5f
#define CAM_H 13.0f
#define BG_PLACE {2 - 13, 110 - 5, -100}
#define FX_TABLE "fx_table_mknight.h"
#define FX_ANIM "fx_anim_mknight.h"
#define REAL_LAND               /* his pillar and the rocks can be stood on: land.c */
#define SOUND_LOOPS {1666, 1668, 1675, 1677, 1681, 1683, 1685, 0}
static const char *const SA_FILES[] = {"Common/Hero/Metaknight/Model", "Common/Hero/Metaknight/Motion", "Common/Hero/Metaknight/Mant", "Common/Hero/Metaknight/MantMotion", "Common/Hero/Metaknight/Sword", "Common/Hero/Metaknight/SwordMotion",
    "Step/Gimmick/MetaknightBattle/EscapeMant", "Step/Gimmick/MetaknightBattle/EscapeMantMotion", "Step/Gimmick/MetaknightBattle/Tornado", "Step/Gimmick/MetaknightBattle/TornadoMotion", "Step/Gimmick/MetaknightBattle/Pillar",
    "Step/Gimmick/MetaknightBattle/RockBreak", "Step/Gimmick/MetaknightBattle/RockW2H2", "Step/Gimmick/MetaknightBattle/RockW2H2Motion", "Step/Gimmick/MetaknightBattle/RockW3H2", "Step/Gimmick/MetaknightBattle/RockW3H2Motion", 0};
