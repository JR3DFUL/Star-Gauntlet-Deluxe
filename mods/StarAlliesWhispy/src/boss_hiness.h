/* boss_hiness.h : Hyness (Hiness) of Star Allies (map/Step/Etc/Arena/Boss18), and the three he calls (Hiness.Executive). See boss_kracko.h */
#define BOSS_ID "hiness"
#define OX 0.0f                 /* script world minus Deluxe room (which.py: at) */
#define OY 1.0f
#define VARIATION 1
#define MODEL 0
#define MODEL_INIT ""
#define BOSS_CLASS "Scn.Step.Chara.Hiness.Hiness"
#define BOSS_CAT 68
#define BOSS_KIND 6
#define BOSS_BODY "Hiness.Hiness"
#define BLOW_FULL 700
#define STAGE_W 32
#define STAGE_H 18
#define CAM_X 16.0f
#define CAM_Y 9.0f
#define CAM_H 9.0f
#define BG_PLACE {16 - 0, 5 - 1, 0}
#define FX_TABLE "fx_table_hiness.h"
#define FX_ANIM "fx_anim_hiness.h"
#define SOUND_LOOPS {2015, 2025, 2033, 2035, 2036, 2040, 2068, 2069, 2070, 2071, 2079, 0}
static const char *const SA_FILES[] = {"Common/Hero/Hiness/Model", "Common/Hero/Hiness/Motion", "Step/Enemy/Executives/Model", "Step/Gimmick/HinessBattle/ExectivesMotion", "Step/Gimmick/HinessBattle/FlameRubble", "Step/Gimmick/HinessBattle/FlameRubbleMotion",
    "Step/Gimmick/HinessBattle/FreezeRubble", "Step/Gimmick/HinessBattle/ThunderRubble", "Step/Gimmick/HinessBattle/ThunderRubbleMotion", 0};
