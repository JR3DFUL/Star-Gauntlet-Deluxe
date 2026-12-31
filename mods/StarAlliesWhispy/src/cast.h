/* The Star Allies characters player two can be. One line each; everything that differs between them stands here. A new one needs his model and motion in romfs,
   the lengths of his animations in anims.txt, and a line in cast[]. */
static const char *const dee_bone[] = {"TopL", "SgdAdjust", "BodyM", "FaceM", "ScaleL", "ControlL", "Rot1L", "C_HipJ", "C_BodyJ", "C_FaceJ", "HatRootL", "HatL", "FloaterL", "L_ShoulderJ", "L_ArmJ", "L_HandJ", "LHaveL", "PiggybackL", "R_ShoulderJ", "R_ArmJ", "R_HandJ", "RHaveL", "L_FootJ", "L_ToeJ", "R_FootJ", "R_ToeJ", 0};
static const char *const joe_bone[] = {"TopL", "SgdAdjust", "Mesh", "BodyM", "FaceM", "HatM", "LBandM", "RBandM", "ScaleL", "ControlL", "Rot1L", "C_HipJ", "C_BodyJ", "C_FaceJ", "C_LBandBaseDJ", "C_LBand2DJ", "C_LBand3DJ", "C_LBand4DJ", "C_LBandEndDJ", "C_RBandBaseDJ", "C_RBand2DJ", "C_RBand3DJ", "C_RBand4DJ", "C_RBandEndDJ", "HatRootL", "HatL", "FloaterL", "L_ShoulderJ", "L_ArmJ", "L_ElbowJ", "L_HandJ", "LHaveL", "L_ShoulderPadJ", "PiggybackL", "R_ShoulderJ", "R_ArmJ", "R_ElbowJ", "R_HandJ", "RHaveL", "R_ShoulderPadJ", "L_LegJ", "L_KneeJ", "L_FootJ", "L_ToeJ", "R_LegJ", "R_KneeJ", "R_FootJ", "R_ToeJ", 0};
static const char *const parasol_bone[] = {"TopL", "SgdAdjust", "ControlL", "HandControl_P", "AllL", "AllJ", "StickJ", "CotrolL_P", "Parasol1J", "Parasol2J", "group1", "ThrowL", "MeshG", "ParasolM", "ParasolSpM", "StickM", 0};
/* the bone before each of them */
static const signed char dee_up[] = {-1, 0, 1, 1, 1, 4, 5, 6, 7, 8, 9, 10, 8, 8, 13, 14, 15, 8, 8, 18, 19, 20, 7, 22, 7, 24};
static const signed char joe_up[] = {-1, 0, 1, 2, 2, 2, 2, 2, 1, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 13, 19, 20, 21, 22, 13, 24, 12, 12, 27, 28, 29, 30, 28, 12, 12, 34, 35, 36, 37, 35, 11, 40, 41, 42, 11, 44, 45, 46};
static const signed char parasol_up[] = {-1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 5, 10, 2, 12, 12, 12};
typedef struct {
    const char *word, *type, *title;            /* the starter's word (SA_FRIEND), his class, his name in the log */
    const char *model, *motion, *pool;          /* files, and the name his picture is kept under */
    const char *const *bone; int sub_slots;     /* bones in the order of the ported model; animations on top of the main one: the last is the blink */
    const char *hold;                           /* the animation of an arm that holds something, 0 none */
    const char *gear, *gear_model, *gear_motion, *gear_pool; const char *const *gear_bone; const signed char *up, *gear_up;      /* what he carries, 0 none */
} Cast;
static const Cast cast[] = {
    {"dee", "Scn.Step.Hero.ParasolWaddledee", "Parasol Waddle Dee", "Step/Chara/StarWaddledee/Model", "Step/Chara/StarWaddledee/Motion", "Dee", dee_bone, 2, "SA_HaveWait", "Parasol.Gear", "Step/Chara/StarParasol/Model", "Step/Chara/StarParasol/Motion", "ParasolFolk", parasol_bone, dee_up, parasol_up},
    {"joe", "Scn.Step.Hero.Knucklejoe", "Knuckle Joe", "Step/Chara/StarKnucklejoe/Model", "Step/Chara/StarKnucklejoe/Motion", "Joe", joe_bone, 1, 0, 0, 0, 0, 0, 0, joe_up, 0},
};
#define NCAST ((int)(sizeof cast / sizeof *cast))
static int friend_cast;                         /* which of them player two is */
/* SA_FRIEND: a word of the table; "1" or anything unknown is the first */
static int cast_of(const char *w) { for (int i = 0; i < NCAST; i++) if (s_eq(cast[i].word, w)) return i; return 0; }
