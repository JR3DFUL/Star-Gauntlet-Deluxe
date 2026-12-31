/* boss_bknight.h : Morpho Knight of Star Allies (map/Step/Etc/Arena/Boss19). See boss_kracko.h */
#define BOSS_ID "bknight"
#define OX 0.0f                 /* script world minus Deluxe room (which.py: at) */
#define OY 1.0f
#define VARIATION 0
#define MODEL 0
#define MODEL_INIT ""
#define BOSS_CLASS "Scn.Step.Chara.BKnight.BKnight"
#define BOSS_CAT 30
#define BOSS_KIND 1
#define BOSS_BODY "BKnight.BKnight"
#define BLOW_FULL 700
#define STAGE_W 32
#define STAGE_H 18
#define CAM_X 16.0f
#define CAM_Y 9.0f
#define CAM_H 9.0f
#define BG_PLACE {16 - 0, 5 - 1, 0}
#define FX_TABLE "fx_table_bknight.h"
#define FX_ANIM "fx_anim_bknight.h"
#define SOUND_LOOPS {2477, 2484, 2487, 2496, 2500, 2505, 2507, 2508, 0}
static const char *const SA_FILES[] = {"Step/Enemy/Butterflyknight/Model", "Step/Enemy/Butterflyknight/Motion", "Step/Enemy/Butterflyknight/Sword", "Step/Enemy/Butterflyknight/Butterfly", "Step/Enemy/Butterflyknight/ButterflyMotion", 0};
