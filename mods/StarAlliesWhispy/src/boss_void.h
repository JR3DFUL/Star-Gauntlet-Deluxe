/* boss_void.h : Void Termina of Star Allies (LastBoss, map/Step/Etc/Arena/Boss20). See boss_kracko.h.
   One fight of four phases (Info/VolatileDataAccessor.SetLastBossPhase): 0 and 2 in the open sky, 1 (his first core) and 3 (his second core) on the ground of Step/Level5/Stage1/Step03 */
#define BOSS_ID "void"
#define OX 0.0f                 /* script world minus Deluxe room (which.py: at) */
#define OY 1.0f
#ifndef VARIATION
#define VARIATION 1
#define FX_TABLE "fx_table_void.h"
#define FX_ANIM "fx_anim_void.h"
#endif
#define MODEL 0
#define MODEL_INIT "Normal"
#define BOSS_CLASS "Scn.Step.Chara.LastBoss.LastBoss"
#define BOSS_CAT 75
#define BOSS_KIND 9
#define ARENA_ONLY      /* the story's fight waits for four vines to be pulled, which only Star Allies' players can do */
#define BOSS_BODY "LastBoss.Core"           /* Core1st, Core2nd */
#define IS_BODY(o) (has((o)->type, BOSS_BODY) || has((o)->type, "LastBoss.Spell"))      /* what of his has a body for blows */
#define LYT_PICS      /* sights and barrier: lytpic.c */
#define GRADES        /* graded.c */
#define SPACE_FIELD "Step/Decoration/FinalOutside/FinalOutsideBg/Bg01"      /* the map's own scenery: "FinalOutside", background and light 01 */
#define SPACE_FX {{"FinalOutside", {0, 0, 0}, 1}}
#define BLOW_FULL 700
#define STAGE_W 32
#define STAGE_H 18
#define CAM_X 16.0f
#define CAM_Y 10.0f
#define CAM_H 13.5f
#define BG_PLACE {15 - 0, 6 - 1, 8}
#define DOF_GATHER -1, 30, 100      /* @Dof of Step03: kind 2, "Near" */
#define SPACE_MIRROR 0      /* @PlaneReflection of Boss20 and Boss21: its height */
#define SPACE_LOWDEG -20, -90      /* @AmbientLightGeneral of the two light sets 01: ColorLowerMaxDeg, the angle at which the light from below is whole (all other angles are the same in both) */
#define SPACE_SHADOW -50, -200      /* @ShadowMap of Boss20 and Boss21: BgNearZ, BgFarZ (Step03, the ground: 0, -100, in the room file) */
#define SOUND_LOOPS {0}
#ifndef BOSS_FILES
static const char *const SA_FILES[] = {"Step/Decoration/FinalOutside/FinalOutsideLight/Light01", "Resident/SceneSwitchSfx/StageWipe", "Step/Enemy/LastBossCore/Model", "Step/Enemy/LastBossCore/Motion", "Step/Enemy/LastBossCoreSecond/Model", "Step/Enemy/LastBossCoreSecond/Motion", "Step/Enemy/LastBossCore/LongVineCutModel", "Step/Enemy/LastBossCore/LongVineModel", "Step/Enemy/LastBossCore/PeelModel", "Step/Enemy/LastBossCore/PeelModelMotion", "Step/Enemy/LastBossCore/VineSwitchModel", "Step/Enemy/LastBossCore/VineSwitchModelMotion", "Step/Enemy/LastBossCoreSecond/BeamNew", "Step/Enemy/LastBossCoreSecond/BeamNewMotion", "Step/Enemy/LastBossCoreSecond/SmallEnemyModel", "Step/Enemy/LastBossCoreSecond/SmallEnemyModelMotion", "Step/Enemy/LastBossCoreSecond/SpineModel", "Step/Enemy/LastBossCoreSecond/SpineModelMotion", "Step/Enemy/LastBossCore/CircleOfFriends", "Step/Enemy/LastBossCore/CircleOfFriendsMotion", "Step/Enemy/LastBossCore/TearModel", "Step/Enemy/LastBossCore/TearModelMotion", "Step/Enemy/LastBossCoreSecond/Acid", "Step/Enemy/LastBossCoreSecond/AcidBack", "Step/Enemy/LastBossCoreSecond/BeamCoreNew", "Step/Enemy/LastBossCoreSecond/BeamCoreNewMotion",
    "Step/Enemy/LastBoss/Model", "Step/Enemy/LastBoss/ArrowFire", "Step/Enemy/LastBoss/ArrowFireMotion", "Step/Enemy/LastBoss/ArrowIce", "Step/Enemy/LastBoss/ArrowIceMotion", "Step/Enemy/LastBoss/Axe", "Step/Enemy/LastBoss/AxeMotion", "Step/Enemy/LastBoss/Beam", "Step/Enemy/LastBoss/BeamMotion", "Step/Enemy/LastBoss/Bow", "Step/Enemy/LastBoss/BowMotion", "Step/Enemy/LastBoss/Crown", "Step/Enemy/LastBoss/CrownMotion", "Step/Enemy/LastBoss/SpearOfLove", "Step/Enemy/LastBoss/SpearOfLoveMotion", "Step/Enemy/LastBoss/SwordFire", "Step/Enemy/LastBoss/SwordFireMotion", "Step/Enemy/LastBoss/SwordIce", "Step/Enemy/LastBoss/SwordIceMotion", "Step/Enemy/LastBoss/SwordNormal", "Step/Enemy/LastBoss/SwordNormalMotion", "Step/Enemy/LastBoss/SwordPlasma", "Step/Enemy/LastBoss/SwordPlasmaMotion", "Step/Enemy/LastBoss/WeakPoint", "Step/Enemy/LastBoss/WeakPointMotion", "Step/Enemy/LastBoss/AxeRock", "Step/Enemy/LastBoss/BeamCore", "Step/Enemy/LastBoss/Motion", "Common/Twinklestar/TwinklestarLastBoss", "Common/Twinklestar/TwinklestarLastBossMotion", "Common/Twinklestar/MeteorTrail", "Common/Twinklestar/MeteorTrailMotion", "Common/Twinklestar/StarFinal", "Common/Twinklestar/TwinklestarFinalModeFriendsBeam", "Common/Hero/Hiness/Model", "Common/Hero/Hiness/Motion", "Step/Enemy/Executives/Model", "Step/Enemy/Executives/Motion", "Step/Gimmick/LastBoss/Bud", "Step/Gimmick/LastBoss/BudMotion", "Step/Decoration/FinalOutside/FinalOutsideBg/Bg01",
    "Step/Weapon/Normal/Star", "Step/Weapon/Normal/StrongStar", "Step/Weapon/Normal/StrongStarMotion", "Step/Weapon/Normal/BigStrongStar", "Step/Weapon/Normal/BigStrongStarMotion",      /* what a player spits when he gets on the ship with something in his mouth: eaten.c */
    0};
#endif
