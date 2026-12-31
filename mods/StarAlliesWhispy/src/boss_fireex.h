/* boss_fireex.h : Flamberge (ExecutiveFire) of Star Allies (map/Step/Etc/Arena/Boss16). See boss_kracko.h */
#define BOSS_ID "fireex"
#define OX 0.0f                 /* script world minus Deluxe room (which.py: at) */
#define OY 1.0f
#define VARIATION 2
#define MODEL 0
#define MODEL_INIT ""
#define BOSS_CLASS "Scn.Step.Chara.ExecutiveFire.ExecutiveFire"
#define BOSS_CAT 54
#define BOSS_KIND 3
#define BOSS_BODY "ExecutiveFire.ExecutiveFire"
#define BLOW_FULL 700
#define STAGE_W 32
#define STAGE_H 19
#define CAM_X 16.0f
#define CAM_Y 9.0f
#define CAM_H 9.0f
#define BG_PLACE {0 - 0, 0 - 1, 0}
#define FX_TABLE "fx_table_fireex.h"
#define FX_ANIM "fx_anim_fireex.h"
#define ROOM_FX {{"PlanetMagmaField", {0, 0, 0}, 0, 1}}
#define SOUND_LOOPS {1918, 1928, 1936, 1944, 1948, 0}
static const char *const SA_FILES[] = {"Step/Enemy/Executives/Model", "Step/Enemy/Executives/Motion", "Step/Enemy/Executives/FireGear", "Step/Enemy/Executives/FireGearMotion", "Step/Enemy/Executives/FireCannon", "Step/Enemy/Executives/FireCannonMotion", "Step/Enemy/Executives/GroundRock", 0};
