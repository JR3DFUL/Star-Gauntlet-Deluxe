/* boss_thunderex.h : Zan Partizanne (ExecutiveThunder) of Star Allies (map/Step/Etc/Arena/Boss17). See boss_kracko.h */
#define BOSS_ID "thunderex"
#define OX 0.0f                 /* script world minus Deluxe room (which.py: at) */
#define OY 1.0f
#define VARIATION 2
#define MODEL 0
#define MODEL_INIT ""
#define BOSS_CLASS "Scn.Step.Chara.ExecutiveThunder.ExecutiveThunder"
#define BOSS_CAT 56
#define BOSS_KIND 4
#define BOSS_BODY "ExecutiveThunder.ExecutiveThunder"
#define BLOW_FULL 700
#define STAGE_W 32
#define STAGE_H 18
#define CAM_X 16.0f
#define CAM_Y 9.0f
#define CAM_H 9.0f
#define BG_PLACE {16 - 0, 5 - 1, 0}
#define FX_TABLE "fx_table_thunderex.h"
#define FX_ANIM "fx_anim_thunderex.h"
#define SOUND_LOOPS {1973, 1974, 2005, 0}
static const char *const SA_FILES[] = {"Step/Enemy/Executives/Model", "Step/Enemy/Executives/Motion", "Step/Enemy/Executives/ThunderGear", "Step/Enemy/Executives/ThunderGearMotion", "Step/Enemy/Executives/ThunderDrum", "Step/Enemy/Executives/ThunderDrumMotion", "Step/Enemy/Executives/ThunderDrumParts", "Step/Enemy/Executives/ThunderDrumPartsMotion", 0};
