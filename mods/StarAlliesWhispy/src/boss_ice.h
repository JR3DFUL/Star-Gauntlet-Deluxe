/* boss_ice.h : Francisca (ExecutiveIce) of Star Allies (map/Step/Etc/Arena/Boss12). See boss_kracko.h */
#define DOF_GATHER -1, 30, 100      /* @Dof of Boss12: kind 2, "Near" */
#define BOSS_ID "ice"
#define OX 0.0f                 /* script world minus Deluxe room (which.py: at) */
#define OY 1.0f
#define VARIATION 1
#define MODEL 0
#define MODEL_INIT ""
#define BOSS_CLASS "Scn.Step.Chara.ExecutiveIce.ExecutiveIce"
#define BOSS_CAT 55
#define BOSS_KIND 1
#define BOSS_BODY "ExecutiveIce.ExecutiveIce"
#define BLOW_FULL 700
#define STAGE_W 32
#define STAGE_H 19
#define CAM_X 16.0f
#define CAM_Y 9.0f
#define CAM_H 9.0f
#define BG_PLACE {0 - 0, 0 - 1, 0}
#define FX_TABLE "fx_table_ice.h"
#define FX_ANIM "fx_anim_ice.h"
#define SOUND_LOOPS {1863, 1888, 0}
static const char *const SA_FILES[] = {"Step/Enemy/Executives/Model", "Step/Enemy/Executives/Motion", "Step/Enemy/Executives/SodaBeam", "Step/Enemy/Executives/IceGear", "Step/Enemy/Executives/IceGearMotion", "Step/Enemy/Executives/SodaGun", "Step/Enemy/Executives/SodaGunMotion", "Step/Enemy/Executives/SodaBeamIce", "Step/Enemy/Executives/FrozenDessert", 0};
