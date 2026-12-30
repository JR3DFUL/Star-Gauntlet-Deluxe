/* boss_kracko.h : Kracko of Star Allies (map/Step/Etc/Arena/Boss11). Everything the fight needs to know that is not in his scripts or in the converted files.
   A new boss = a file like this one, an entry in bosses.py, the converted files. Built with -DSA_BOSS="boss_kracko.h" */
#define BOSS_ID "kracko"
#define OX 6.0f                 /* script world minus Deluxe room (which.py: at) */
#define OY 9.0f
#define VARIATION 1
#define MODEL 0
#define BOSS_CLASS "Scn.Step.Chara.Kracko.Kracko"        /* the one who owns the fight and the health */
#define BOSS_CAT 74
#define BOSS_KIND 3
#define BOSS_BODY "Kracko.KrackoImpl"                    /* who is seen, touched and struck; may be several */
#define BLOW_FULL 700           /* a blow of Deluxe is worth the same as against Whispy Woods (his whole health there) */
#define STAGE_W 44              /* the room's size (grid of its file) */
#define STAGE_H 32
#define CAM_X 22.0f             /* the camera of the room, script world */
#define CAM_Y 18.5f
#define CAM_H 12.0f
#define BG_PLACE {41 - 6, -40 - 9, -80}
#define FX_TABLE "fx_table_kracko.h"
#define FX_ANIM "fx_anim_kracko.h"
#define BOSS_FOLK {{"Waddledoo.Waddledoo", 7}, {"Chilly.Chilly", 18}, {0, 0}}      /* the enemies he drops, and the number of the ability they give in Deluxe (Beam, Ice) */
#define SOUND_LOOPS {334, 1151, 1173, 1745, 1750, 1760, 0}
#define ROOM_FX {{"Fire_01", {8.9f, 19.9f, -13.7f}, -4, 1.26f}, {"Fire_01", {34.2f, 19.8f, -12}, 4, 1.26f}, {"Fire_01", {22, 19.4f, -9.5f}, 4, 1.84f}}
#define LIGHT_ANIMS 30          /* LightAnim01: from the room's light to the dark one in so many frames, LightAnim02: back (Light01.bfres: @WaitFrame1) */
static const char *const SA_FILES[] = {"Step/Enemy/Kracko/Model", "Step/Enemy/Kracko/Motion", "Step/Enemy/Kracko/Weapon/IcePilar", "Step/Enemy/Kracko/Weapon/IcePilarMotion", "Step/Enemy/Kracko/Weapon/Water", "Step/Enemy/Kracko/Weapon/WaterMotion",
    "Step/Enemy/Kracko/Weapon/WaterFall", "Step/Enemy/Kracko/Weapon/WaterFallMotion", "Step/Gimmick/FuseWater/WaterMist", "Step/Gimmick/FuseWater/WaterMistMotion", "Step/Gimmick/FuseWater/WaterSideSplash", "Step/Gimmick/FuseWater/WaterSideSplashMotion",
    "DemoExt/Common/Hero/Waddledoo/Model", "DemoExt/Common/Hero/Waddledoo/Motion", "Common/Hero/Chilly/Model", "Common/Hero/Chilly/Motion", 0};
