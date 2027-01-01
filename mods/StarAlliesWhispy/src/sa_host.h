/* The engine side that Star Allies' boss scripts expect. Holds the fight's objects; the game (or the test) reads them each frame. */
#pragma once
#include "mint_vm.h"
#define HOWMANY(v) ((v) == 4 ? 2 : (v) > 1 ? (v) + 1 : 1)      /* how many numbers a shader value holds: 1 one, 2 three, 3 a colour, 4 two */
typedef struct { f32 x, y, z; } V3; typedef struct { f32 x, y; } V2; typedef struct { V2 lo, hi; } Box2; typedef struct { V3 lo, hi; } Box3; typedef struct { i32 cur, total; } Count;
typedef struct Obj Obj;
#define NMESH 32      /* parts of one model that can be hidden at a time (the last boss's circle: 24) */
typedef struct { Obj *o; f32 rate, cur, target; f32 rate0, target0, sign, off; } Rot;
typedef struct { Obj *o; int kind; } Fx;
typedef struct { Fiber *f; int live; f32 r, g, b, a, rate; } Hflash;      /* one of a hero's colourings */
/* a hit, as Scn.Step.CharaUtil.DamageInfo holds it: at = collidedPos, from = attackCenter; root counts as OColl.Owner.rootId does here (0 to 95 the things, 96 to 99 the players) */
typedef struct { int valid, elem, blow, stop, power, effect, atk, owner, root, frames; V3 at, from; f32 speed, angle, angle_r, rate, pass; int denude; } Dmg; _Static_assert(sizeof(Dmg) <= 128, "DamageInfo");
typedef struct { Obj *o; int is_hit, n, active; Box3 box[8]; int power; f32 blow_speed; int blow_type, blow_frames, elem, effect; int serial, stop1, stop2, set; f32 angle, angle_r; int e_op; u32 e_mask, e_value; int break_lv; u32 team_only, team_not; /* bits of OColl.TeamNo: only these, never these */ int round; /* bit per box: it is a circle, as wide as the box */ int poly; /* bit per box: it is the box around a polygon, quad[] has its corners */ V2 quad[8]; int nquad; int resist; /* how hard it is to move: 6 for a boss */ struct { Obj *o; int node, w, on; V3 off; Box3 box; } hang[8]; /* boxes that hang on a bone (1) or a place (2) */ f32 cr, cmin; /* a repeated hit of the same attack counts cr times the one before, never less than cmin of the first (0: always the whole) */ int combo; /* frames between two hits up to which they belong together (0: 90, 153230) */ f32 gbreak; int denude, of_body; /* guard.c: how much of it a guard lets through, whether it can cost the ability, and that it is a part of the body's own attack */ } Branch;
#define NSCRIPT 80
struct Obj {
    int hero, live, dying; char type[96];             /* "Scn.Step.Chara.Whispywoods.AirBall" */
    int kind, variation, model_kind, category, age, id;
    V3 pos, base, vel, center, view_off, moved; int right, air;
    int hp, hp_max, hp_min, invincible; f32 radius;
    char state[128]; u8 sbuf[2][1024]; int cur; char next[128]; int has_next, started; u64 state_age;
    char scr[NSCRIPT][128]; short sarg[NSCRIPT][2]; unsigned char nsarg[NSCRIPT];      /* a script by name, and the numbers it is started with */ char aname[48][32]; unsigned char ares[48]; const char *apath;      /* which of his motion files each animation is in, and the one of the present animation */ Fiber *sf, *bf; int script; int brain_on; char brain[64];
    char was_anim[64]; f32 was_frame, anim_age; int anim; f32 frame, rate; int anim_end, looped; int sub[4]; f32 anim_len; int anim_loop;
    Rot rh, rd, rv, rha, rva, rda; Fx fx[10]; f32 scale_base, scale_model, scale_state, scale; int visible, gfx, gfx0, gfx_set; V3 view_perm;
    Branch atk[8], hit[8], root, root0, sroot, sroot0; /* what every part of the body's attack begins with, of his strikes', and the defaults of both (guard.c) */ int body_hits, body_attacks, no_body; char on_dmg[128], on_atk[128];
    void *custom; char custom_cls[128]; int trig[16]; u32 signal; int eat_weight; f32 ache;      /* ache: Vacuum.Receiver.setDamageSource, what it costs to swallow it; Vacuum.Receiver.setEatWeight: 2 = he counts as two in the mouth */ int angry, angry_max;      /* Chara.AngryCtrl (1898e0): how angry he is, 0 not yet, and the last degree he has */ f32 angry_rate[6]; char angry_fn[6][96];
    const char *nname[24]; f32 se_less; V3 prev; int nocull; Box2 crect; /* CharaUtil.Culling: switched off, and the rectangle round him */ int hitstop, hs_by, hs_wait /* whose blow stopped him, and for how long nobody else may do it: HitStop.setStop */, swings, sf_new, placed, land, wall; char model_path[96], anim_path[96]; int inst, use_map, thru, shadow; struct { int off, def_off, y, n, i; } bb; struct { char def[3], on[3]; int set, mode, id, n; V3 off; f32 r; V2 sum, dir; } nu; struct { int on, n; struct { Box3 b; f32 f[4]; } a[4]; } hs;      /* Hero.NururiSender (sa_host.c: hero_push) */ int rot_off;      /* Chara.NururiCtrl (sa_host.c: nururi) */ V3 last, target_at; void *user; f32 rt[3][4]; int rt_on, rt_own; V3 gsc;      /* the model's own matrix set by a script, and whether the engine leaves it alone (setIsCallUpdateWorldMatrixCustom); GObj.Model.setScale */ f32 mtx[3][4]; int mtx_age; f32 mtx_sc;
    int can_capture, vac_res, vac_off, anim_mem, sub_slots, nplay; f32 blend; char anim_name[64], entry[32];                         /* what is played, which model of the file */
    Dmg dmg, kept, cand; int hurt_wait;      /* DamageInfoCtrl: the hit of this frame, the last one there was, and the strongest that has reached it and is still to be answered */
    struct { int hp, part; } corpse; struct { int on, prev; } sflag[2]; int no_change, no_burst, cap_ignore, only_seen, dead_asked;      /* hitPointCorpse; StateChecker damageState, iceCubeState; ObjCollReactor; Capture.Receiver; DeadEffectCtrl */
    V3 shk, shdir; Fiber *shf;                        /* shaken by a hit: his ShakeScript */
    struct { Fiber *f; int live; f32 r, g, b, a, rate; } flash;       /* coloured by a hit: his FlashScript */
    struct { int on, end, loop; f32 frame, len; char name[64]; int node[8], n; } eye;      /* an animation on some bones only */
    const char *no_mesh[NMESH]; f32 cage_x, cage_y; int cage_tv; f32 gp_deg, gp_deg_rate, gp_line, gp_to, gp_less, gp_eff; int gp_hold;      /* GuardCtrl: see guard_calc */ int guard_type, hp_part, pop_item;      /* tenths already taken off the next point */ int level, ability, brain_new, caged, corrected, bone_on, edited /* boss_host.c: BoneEdit */, mesh_off, through, ncoll, coll[8][3], coll_now[2], safe[22], safe_wait, safe_flash; Hflash hf[6]; V3 bone_t[9];                               /* from the one who made it; which ability it carries (Star Allies' number) */
    V3 st3, st3_was; f32 st_was; /* the state's scale by axis (0: 1, 1, 1) and the one of the state before */
    V3 nscale[2];                                     /* stretched bones 0 and 1 (0 = as it is) */
    struct { int on, end, loop; f32 frame, len, rate; char name[64]; int node[4], n; } eye2;      /* the same on the second place for part animations (the first is eye) */ f32 eye_rate;
    int dir_type; f32 hp_rate; V3 node_dir[2]; int node_dir_on;      /* node_dir: front and up of a bone a script turns by hand (G3D.NodeRef.editorSetRotate); node_dir_on = 1 + the bone */
    Obj *con_to; int con_id, con_node, con_w, con_on, stepped; V3 con_at, con_off; Obj *shake_of;      /* CharaUtil.ConstraintCtrl: drawn at another one's bone, or at a place */
    int gim, renewed; int aid, aid0, cid, cid0; /* the numbers of his attack: of the stroke and of the series, now and before (sa Attack +32..+44) */ void *gmod;      /* a thing of the room (Scn.Step.Gimmick) and its model */
    struct { int hide, big, all, tall, up, fix, no_check, upos_on, ni, nw, dn; Obj *no; f32 mr, mh, vr, r, fixy; V3 off; V2 upos; } sh;      /* its shadow on the ground (shade.c); 0 = as the original starts */
    int team;       /* OColl.TeamNo as its settings say; 0 = not said */
    int owner;      /* 1 + the player whose weapon this is, 0 for everything of the boss */ Obj *captor; V3 cap_off; u32 cap_sig, sets; f32 resist; int dead_fx, dead_se, dead_quake, chewed; V3 cap_at, cap_po; int cap_on, cap_set, cap_res, cap_try, uncaged; f32 sq_amt; int sq_n, sq_i; V2 cdiff; int can_capture0, no_death; int cap_kind, cap_next, cap_nset, cap_ix, cap_ndon; struct { Obj *o; int i, w; } cap_nd; f32 dead_fxs; V3 node_deg; int node_deg_on; Obj *flash_of; /* his colour flashes are another's (FlashCtrl.setParent) */ int cap_mon; f32 cap_mx[3][4]; int parent1; /* 1 + who made it (Owner.parentId) */ int root1; /* 1 + the thing at the root of who made it (OColl.Owner.rootId), 0: itself */ V3 rot_m[3]; int rot_age; const char *an_res[3]; u32 res_of[3]; int hp_full, retry_kind, handicap, lost, wait_more, no_count;                       /* swallowed: who holds this hero, where */
};
typedef struct { char cls[128]; u8 buf[1024]; int prio, live, started, ending, blend, seq, age, left; V3 target, front, up; f32 height, w, open, near, far; int adj; f32 rate; } Filter;
#define FILTS 24      /* five of them are the room's own (cam_base.c) */
typedef struct {
    f32 ground, left, right;                          /* arena floor and edges */
    Box2 view, cage; int scene, follow; V3 cam_target; f32 cam_height; int cam_blend, cam_prio, cam_seq, cam_set; V3 cam_front, cam_up, cam_base; f32 cam_base_h, cam_open, cam_near, cam_far; Filter filt[FILTS];
    int mode_arena, frame; u32 seed;
    /* what happened this frame, for the game to carry out */
    struct { int what; int a, b; f32 x, y, z, s; char name[64]; Obj *o; } ev[256]; int nev; V3 quake; int stop; f32 white, white_down; int blur; V3 blur_at;     /* everything stands still; white picture; blur at his defeat */
    V2 hero_push[4];      /* by falling rocks (sa_host.c: hero_push); the game moves its players by it */
} World;
enum { EV_SE = 1, EV_SE_STOP, EV_BGM, EV_BGM_FADE, EV_EFFECT, EV_EFFECT_END, EV_QUAKE, EV_LIGHT, EV_PANEL, EV_CREATE, EV_DEAD, EV_HITSTOP, EV_CLEAR, EV_CINEMA, EV_SHAKE, EV_ITEM, EV_CAPTURE, EV_RELEASE, EV_HURT, EV_STOP, EV_CHEW, EV_BGM_PITCH };
/* The camera keeps the view of every layer of its filters (sa 182f3c..182f80), and what holds the players, the stars and the bosses is the view up to layer 6 (sa 185150; Camera.Setup: setBeforeStabilizerLayerIndex(6)): the fight's
   own (5), without the scenes (8, 9). King Dedede's change is played 43 cells beside the ring, and nobody is pulled there: W.cage.
   And while a scene of layer 9 runs (not while it fades out) nobody is locked to a view at all (Camera.FilterScript.DemoFookFilter: setIsValidLockCameraView, sa 1af048, 1ae60c): the room's own limits count, W.scene */
#define CAGE_LAYER 6
#define CAGE_SIDE .8f
#define CAGE_TOP 1.2f
Box2 player_box(V3 at); extern f32 stage_w, stage_h;
typedef struct { int used; Box3 box; V3 v; } Wind; extern Wind winds[8]; extern World W; extern Obj pool_o[96]; extern Obj heroes[4]; extern int nhero; extern f32 sa_floor[4]; extern int sa_floors; extern int sa_ghosts; extern Fn *sa_thrown[4]; void sa_cams(const char *s, int size); int boss_hp(Obj *one); int boss_hp_max(Obj *one); void sa_thing(const char *kind, int x, int y, const char *const *kv); f32 ground_of(f32 y);      /* halls above one another (FLOORS): their grounds from the top one down; else there is one, W.ground */
void sa_register(void); void sp_set(int, int, V3);
Obj *sa_spawn(const char *type, const char *minit, int variation, int model_kind, V3 pos, int right);
void sa_reset(void);
void sa_anims(const char *text, int n);               /* "<motion path>\t<name>\t<frames>\t<loop>" lines */
void sa_frame(void); const char *sa_material(Obj *o, int i, f32 *v); void sa_damage(Obj *o, int power, V3 at); void sa_hit(Obj *o, int power, V3 at, V3 from, const Branch *q, int player); void sa_attacked(Obj *o); int sa_again(int who, Obj *by, const Branch *q, f32 *rate); f32 sa_tenth(int power, f32 rate); Dmg sa_dmg(const Branch *q, int power, V3 at);
