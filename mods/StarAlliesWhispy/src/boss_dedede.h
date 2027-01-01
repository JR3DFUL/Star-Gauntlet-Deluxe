/* boss_dedede.h : King Dedede of Star Allies (map/Step/Etc/Arena/Boss05). See boss_kracko.h */
#define DOF_GATHER -1, 30, 2000      /* @Dof of Boss05: kind 2, "MaxFar" */
#define BOSS_ID "dedede"
#define OX 69.0f                /* script world minus Deluxe room (which.py: at) */
#define OY 0.0f
#define VARIATION 1             /* 1 = the fight, 2 = the one of the credits */
#define MODEL 0
#define MODEL_INIT ""
#define BOSS_CLASS "Scn.Step.Chara.Kingdedede.Kingdedede"
#define BOSS_CAT 72
#define BOSS_KIND 12
#define BOSS_BODY "Kingdedede.Dedede1st|Kingdedede.Dedede2nd"
#define BLOW_FULL 700
#define STAGE_W 105             /* the room file's own size (the room of Deluxe holds the 34 columns that are seen) */
#define STAGE_H 60
#define CAM_X 85.0f
#define CAM_Y 50.5f
#define CAM_H 12.0f
#define BG_PLACE {80 - 69, 0, 0}
#define FX_TABLE "fx_table_dedede.h"
#define FX_ANIM "fx_anim_dedede.h"
#define REAL_LAND
#define FLOORS {47, 26, 5}      /* three halls, one above the other (Boss05.dat); he breaks through twice */
#define LIGHT_ANIMS 30          /* LightAnim01 when the first hall breaks, LightAnim02 for the second one (DededeCastleLight/Light01.bfres: @WaitFrame1) */
#define SOUND_LOOPS {1788, 0}
static const char *const SA_FILES[] = {"Common/Hero/Dedede/Model", "Common/Hero/Dedede/Motion", "Step/Enemy/DededeMuscle/Model", "Step/Enemy/DededeMuscle/Motion", "Common/Hero/Waddledee/Model", "Common/Hero/Waddledee/Motion", "Step/Gimmick/DededeBattle/DededeFloor01", "Step/Gimmick/DededeBattle/DededeFloor01Motion", "Step/Gimmick/DededeBattle/DededeFloor02", "Step/Gimmick/DededeBattle/DededeFloor02Motion", "Step/Gimmick/DededeBattle/DededeFloor03", "Step/Gimmick/DededeBattle/DededePole01", "Step/Gimmick/DededeBattle/DededePole01Motion", "Step/Gimmick/DededeBattle/FallGareki01", "Step/Gimmick/DededeBattle/FallGareki01Motion", "Step/Gimmick/DededeBattle/FallGareki02", "Step/Gimmick/DededeBattle/FallGareki02Motion", "Step/Gimmick/DededeBattle/FloorMark", "Step/Gimmick/DededeBattle/FloorMarkMotion", "Step/Gimmick/DededeBattle/FoodStock", "Step/Gimmick/DededeBattle/FoodBall", "Step/Gimmick/DededeBattle/FoodBallDust", "Step/Gimmick/DededeBattle/FoodBallDustMotion", "Step/Gimmick/DededeBattle/Rubble", "Step/Gimmick/DededeBattle/Food/Banana", "Step/Gimmick/DededeBattle/Food/Cherry", "Step/Gimmick/DededeBattle/Food/Pine", "Step/Gimmick/DededeBattle/Food/Peach", "Step/Gimmick/DededeBattle/Food/WaterMelon", "Common/Hero/Dedede/Hammer", "Common/Hero/Dedede/HammerMotion", "Step/Weapon/Common/AirBall", "Step/Weapon/Common/AirBallMotion", "Step/Weapon/Normal/Star", 0};
