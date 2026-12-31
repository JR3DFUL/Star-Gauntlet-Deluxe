/* boss_fire.h : Flamberge (ExecutiveFire) of Star Allies (map/Step/Etc/Arena/Boss13). See boss_kracko.h */
#define DOF_PLANE 10, 220      /* @Dof of Boss13: kind 1, "FortWallStrength" */
#define BOSS_ID "fire"
#define OX 0.0f                 /* script world minus Deluxe room (which.py: at) */
#define OY 1.0f
#define VARIATION 1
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
#define BG_PLACE {20 - 0, -70 - 1, -30}
#define FX_TABLE "fx_table_fire.h"
#define FX_ANIM "fx_anim_fire.h"
#define SOUND_LOOPS {1918, 1928, 1936, 1944, 1948, 0}
static const char *const SA_FILES[] = {"Step/Enemy/Executives/Model", "Step/Enemy/Executives/Motion", "Step/Enemy/Executives/FireGear", "Step/Enemy/Executives/FireGearMotion", "Step/Enemy/Executives/FireCannon", "Step/Enemy/Executives/FireCannonMotion", "Step/Enemy/Executives/GroundRock", 0};
