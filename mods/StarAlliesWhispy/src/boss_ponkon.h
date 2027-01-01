/* boss_ponkon.h : Pon & Con of Star Allies (map/Step/Etc/Arena/Boss09). See boss_kracko.h */
#define BOSS_ID "ponkon"
#define OX 17.0f                /* script world minus Deluxe room (which.py: at) */
#define OY 0.0f
#define VARIATION 1             /* 1 = the fight, 2 = the golden and the silver one */
#define MODEL 1                 /* 1 = Pon, 2 = Kon */
#define MODEL_INIT "Pon"
#define BOSS_CLASS "Scn.Step.Chara.PonKon.PonKon"
#define BOSS_CAT 85
#define BOSS_KIND 2
#define BOSS_BODY "PonKon.PonKon"
#define BOSS_FOLK {{"PonKon.PonKonJr", -1}, {"Waddledoo.Waddledoo", 7}, {0, 0}}      /* who walks in with them, as any small enemy (SettingUtil.InitEnemy: can be inhaled): their young give no ability, the Waddle Doo gives Beam */
#define BLOW_FULL 490           /* both together */
#define SECOND_BOSS {"Kon", 1, 2, 44, 6}      /* the room holds two of them: model, variation, number of the model, place */
#define ROOM_THING "PonKonGimmick", 672, 96, (const char *const[]){"variation", "Normal", "floortype", "Normal3", 0}      /* and the thing that leads the fight: floors, doors, bombs, who comes from where */
#define STAGE_W 192             /* the room file's own size (the room of Deluxe holds the first hall) */
#define STAGE_H 45
#define CAM_X 42.0f
#define CAM_Y 10.25f
#define CAM_H 13.5f
#define BG_PLACE {0 - 17, 0, 0}
#define FX_TABLE "fx_table_ponkon.h"
#define FX_ANIM "fx_anim_ponkon.h"
#define REAL_LAND               /* the floors and the roof can be stood on: land.c */
#define SOUND_LOOPS {2097, 2117, 2144, 2145, 0}
static const char *const SA_FILES[] = {"Step/Enemy/PonKon/ModelPon", "Step/Enemy/PonKon/MotionPon", "Step/Enemy/PonKon/ModelKon", "Step/Enemy/PonKon/MotionKon", "Step/Enemy/PonKonJr/ModelPonJr", "Step/Enemy/PonKonJr/Motion", "Step/Enemy/PonKonJr/ModelKonJr", "Step/Enemy/PonKonJr/Motion", "Step/Enemy/PonKon/ModelBombFire", "Step/Enemy/PonKon/MotionBomb", "Step/Enemy/PonKon/ModelBombIce", "Step/Enemy/PonKon/MotionBomb", "DemoExt/Common/Hero/Waddledoo/Model", "DemoExt/Common/Hero/Waddledoo/Motion", "Step/Enemy/PonkonBg/Ceiling01", "Step/Enemy/PonkonBg/Hansuri", "Step/Enemy/PonkonBg/Pillar01", "Step/Enemy/PonkonBg/Pillar02", "Step/Enemy/PonkonBg/Pillar03", "Step/Enemy/PonkonBg/Pillar04", "Step/Enemy/PonkonBg/Pillar05", "Step/Enemy/PonkonBg/Pillar06", "Step/Enemy/PonkonBg/PoleNomal01L", "Step/Enemy/PonkonBg/PoleNomal01LMotion", "Step/Enemy/PonkonBg/PoleNomal01R", "Step/Enemy/PonkonBg/PoleNomal01RMotion", "Step/Enemy/PonkonBg/PoleDamage01L", "Step/Enemy/PonkonBg/PoleDamage01LMotion", "Step/Enemy/PonkonBg/PoleDamage01R", "Step/Enemy/PonkonBg/PoleDamage01RMotion", "Step/Enemy/PonkonBg/PoleCrash01L", "Step/Enemy/PonkonBg/PoleCrash01LMotion", "Step/Enemy/PonkonBg/PoleCrash01R", "Step/Enemy/PonkonBg/PoleCrash01RMotion", "Step/Gimmick/PonkonBattle/Door01", "Step/Gimmick/PonkonBattle/Door01Motion", 0};
