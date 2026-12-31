/* dl2.h - Kirby's Dream Land 2 (Game Boy, 1995): its boss and mid boss fights, played by the original program on gb.c. The same idea and the same names as dl1.h of Dream Land 1:
   the renderer calls dl2_step once per 60 Hz frame and draws what the View says. No C runtime (the DLL must offer memcpy/memset), no floats, no globals that change: everything is in struct Dl2.

   PLACES. The picture above the panel is 160 x 128 pixels. All places are given as if it always lay at x 0..159, y 256..383 (DL2_ARENA_Y), x to the right, y DOWN, in 1/256 pixel.
   Rooms that scroll (Efreeti a little, Sweet Stuff and Dark Matter much) move under that picture: View.cam_dx/cam_dy say by how much the picture went on in this step, View.room_x/room_y where it is.
   The ground is at DL2_GROUND_Y in all of them. */
#ifndef DL2_INCLUDED
#define DL2_INCLUDED
#include "gb.h"

#define DL2_ROOM_CW 21          /* cells of 8x8 of the picture; the 21st column and the 17th row only show while it scrolls (View.bg_dx, bg_dy) */
#define DL2_ROOM_CH 49          /* rows 0..31 are empty: the picture begins in row 32, as in dl1.h */
#define DL2_ARENA_Y 256
#define DL2_GROUND_Y 368        /* the ground of every fight: 7 blocks below the picture's top (Dark Matter's sky and what is above the ground aside) */
#define DL2_MAXCELL 40
#define DL2_MAXGROUP 20
#define DL2_SLOTS 19            /* the original's 19 objects (A000, A100, ... B200). Slot 0 = Kirby (A0), 1..11 = enemies and bosses (A8..B2), 12 = his friend (A1), 13..15 = his effects (A2..A4), 16..18 = his shots (A5..A7) */

enum { DL2_K_KIRBY=1,           /* the original Kirby (with a friend: both of them) */
  DL2_K_BOSS,                   /* the boss or mid boss; two groups with Shine & Bright */
  DL2_K_APPLE,                  /* a thing of the boss that hurts and can be inhaled (apples, his helpers) */
  DL2_K_GUST,                   /* one that hurts and cannot be inhaled */
  DL2_K_STAR,                   /* a star spat by Kirby */
  DL2_K_AIR,                    /* his air puff */
  DL2_K_SPARKLE,                /* what appears when the boss is beaten (Rainbow Drop) */
  DL2_K_COPY, DL2_K_FX,         /* effects */
  DL2_K_OTHER,
  DL2_K_ITEM,                   /* things that lie about: friend's bag, food, the star of a mid boss' ability */
  DL2_K_POWER,                  /* a shot of his copy ability (spark, cutter, ice breath, parasol ...) */
  DL2_K_FRIEND };               /* Rick, Kine, Coo or Gooey apart from Kirby */

typedef struct Dl2Cell { s16 dx, dy; u8 pal, behind, oam, tile; u8 px[64]; } Dl2Cell;       /* as Dl1Cell */
typedef struct Dl2Group {
  u8 kind, slot, facing /* 0 right, 1 left */, pal; u16 serial /* (slot,serial) = one object's life */; u16 pic /* object number << 8 | picture number */;
  s32 x, y; s32 vx, vy; s16 minx, miny, maxx, maxy; u32 hash; int ncell; Dl2Cell cell[DL2_MAXCELL]; } Dl2Group;

enum { DL2_KS_STAND, DL2_KS_WALK, DL2_KS_JUMP, DL2_KS_FALL, DL2_KS_DUCK, DL2_KS_FLY, DL2_KS_INHALE, DL2_KS_FULL, DL2_KS_FULLAIR, DL2_KS_SPIT, DL2_KS_HURT, DL2_KS_DEAD, DL2_KS_DANCE,
  DL2_KS_EXHALE, DL2_KS_SWALLOW, DL2_KS_POWER /* uses his ability */, DL2_KS_OTHER };
enum { DL2_F_INTRO, DL2_F_RUN, DL2_F_WON, DL2_F_WON_OVER, DL2_F_LOST, DL2_F_LOST_OVER };
enum { DL2_E_KIRBY_HURT=1, DL2_E_BOSS_HURT=2, DL2_E_STAR=4, DL2_E_AIR=8, DL2_E_JUMP=16, DL2_E_INHALE=32 /* the world only: his mouth is full now */, DL2_E_SWALLOWED=64 /* the world only */, DL2_E_BOSS_DEAD=128, DL2_E_KIRBY_DEAD=256,
  DL2_E_LAND=2048, DL2_E_POWER=4096 /* he has another ability than before */, DL2_E_PHASE=8192 /* the boss goes on in another form (Kracko, Dark Matter ...) */ };
/* the abilities, in the original's own numbers (A05B; FF = none) */
enum { DL2_P_NONE=-1, DL2_P_BURNING, DL2_P_PARASOL, DL2_P_STONE, DL2_P_CUTTER, DL2_P_NEEDLE, DL2_P_SPARK, DL2_P_ICE, DL2_POWERS };      /* told apart by what they do (tools/dl2cut.c, dl2fall.c) */
/* the friends, in the original's own numbers (A071) */
enum { DL2_A_NONE, DL2_A_RICK, DL2_A_KINE, DL2_A_COO, DL2_FRIENDS };

typedef struct Dl2Hazard { u8 kind, slot, damage /* of 12 */, inhalable; s32 x, y, hw, hh; u8 bursts, hittable; s8 power /* what swallowing it gives: DL2_P_*, -1 nothing */; u8 beaten /* a beaten mid boss that lies there: can be taken in for his ability, a touch costs nothing and bursts him */; } Dl2Hazard;

/* the seven bosses in the order of the levels, the true last one, then the seven mid bosses in the order in which the game brings them first */
enum { DL2_WHISPY, DL2_NRUFF, DL2_SWEET, DL2_DRAGON, DL2_SHINE, DL2_KRACKO, DL2_DEDEDE, DL2_DARK, DL2_EFREETI, DL2_JUMPER, DL2_GREEN, DL2_BLOCKY, DL2_FROSTY, DL2_WAIU, DL2_STITCH, DL2_BOSSES };
typedef struct Dl2Boss { const char *name; u8 mid, flying /* no ground: he flies or swims all the time */, scrolls /* bit 0 sideways, bit 1 up and down */, world, stage, room; u16 at /* the original's own door record in bank 8 */; u8 obj[4] /* object numbers of his forms */;
  u8 bars /* his health in the original's points, all forms together */, hits /* stars he takes */; } Dl2Boss;
extern const Dl2Boss dl2_bosses[DL2_BOSSES];

typedef struct Dl2View {
  u32 frame; int fight; u32 events;
  s32 cam_x, cam_y;             /* always 0, DL2_ARENA_Y * 256 */
  s16 shake_x, shake_y;
  int ngroup; Dl2Group group[DL2_MAXGROUP];
  s16 bg_dx, bg_dy;             /* 0..7: the background begins that many pixels further left / up */
  u8 taken, kshown, cost;       /* an outside player: cost = what the original's Kirby lost in this step by something else than a touch (always 0 up to now) */
  u8 cell[DL2_ROOM_CH][DL2_ROOM_CW], solid[DL2_ROOM_CH][DL2_ROOM_CW] /* 0 air, 1 carries from above, 2 solid, 3 slope, 6 water, 7 hurts */, cell_changed[DL2_ROOM_CH][DL2_ROOM_CW];
  int any_cell_changed;
  u8 tile[256][64], tile_changed[256];
  u8 bgp[4], obp[2][4]; u8 lcd_on;
  s32 room_x, room_y, cam_dx, cam_dy;      /* the picture's corner in the original's room, whole pixels; how far it went in this step */
  s16 room_w, room_h;           /* how far the picture can go, in pixels: least corner room_x0, room_y0 */ s16 room_x0, room_y0;
  u8 kanim /* the original's state number (A050) */, kstate, kfacing, kinvincible, konground, kwater;
  s32 kx, ky, kvx, kvy;         /* his place: 7 pixels above his feet (with a friend: the friend's middle) */
  s32 kbox_x, kbox_y, kbox_hw, kbox_hh;
  u8 health, health_max, lives, boss_health, boss_health_max, boss_bar, boss_reeling; u32 score;      /* health of 12 (his 6 bars in halves); with a friend the friend's, doubled */
  u8 boss_part[2];              /* the health of the two, Shine & Bright; else [0] = the boss' present form */
  int nsfx; u8 sfx[8]; int nmusic; u8 music[4];
  int power, friend_;           /* DL2_P_*, DL2_A_* */
  int power_left;               /* always 0: in this game an ability lasts until he loses it or drops it */
} Dl2View;

/* ---- WORLD: what the ground is (see dl2_world below). The same as in dl1.h */
typedef struct Dl2Ground { u8 solid /* from all sides */, oneway /* 1 carries only from above, 2 the same and DOWN drops him through it (the original's blocks 3 and 2) */, ladder /* not used */, water; s8 top_l, top_r, bot_l, bot_r; /* heights in pixels from the block's lower edge, 0..16; a full block is 16,16,0,0 */ } Dl2Ground;
typedef void (*Dl2Solid)(void *user, s32 bx, s32 by, Dl2Ground *g);   /* block numbers = world pixel >> 4, y DOWN; *g comes zeroed */
typedef struct Dl2GCache { s32 bx, by; int ok; Dl2Ground g; } Dl2GCache;
typedef struct Dl2Pull { int id; int state; s32 x, y; } Dl2Pull;      /* state 1: he is drawing it in, it is at x,y now; 2: it just went into his mouth (reported in one step) */
#define DL2_MAXOFFER 8
typedef struct Dl2Offer { int id, power; s32 px, py, sx, sy; u8 used, seen, page, state, told, hw, hh; } Dl2Offer;

typedef struct Dl2Latch { u8 a[DL2_SLOTS][0x72]; u8 w[0x200] /* DA00..DBFF */, h[0x80]; u8 own_slot[48], own_at[48]; int nown; } Dl2Latch;
typedef struct Dl2 {
  GB gb, next, ready; u8 watch[0x2000];
  int ok, fight, over, fresh, boss, setup, booting; u32 frame, ev, evout, tilehash[256];
  Dl2Latch cur, pend, shown; int latched, moved; s32 lkx, lky, lcx, lcy;
  u16 serial[DL2_SLOTS]; u8 newobj[DL2_SLOTS];
  int nsfx, nmusic; u8 sfx[8], music[4]; u8 last_health, last_boss, last_ground, last_mouth, last_state; u8 life[DL2_SLOTS]; int kills, last_power, reel, won_for, bar_max, dead_mask;
  u8 cell[DL2_ROOM_CH][DL2_ROOM_CW];
  int outside; s32 ox, oy; int hits, hit_at, hit_age, hurtt, grab; u8 take[DL2_SLOTS],eaten; u16 seed;
  int asks /* in its last step his state came to the original's own question for a door: Up at one would take it */, whole /* the door action is shown to its end; else it stops where he goes in */; int leave /* the door action of the original runs, since so many steps */; int world; s32 orgx, orgy; Dl2Solid solid; void *suser; int drop; s32 dropy; int hurt, hurt_right, give, give_wait, offering, making, spat, gone, thru /* he is dropping through a floor that carries only from above */; int fr_id, fr_took, mute, todo /* a routine of the original, to be called where its objects are through */; s32 fr_x, fr_y; u8 fr_page; s32 thruy; Dl2GCache gc[64]; Dl2Offer of[DL2_MAXOFFER];
} Dl2;

/* From power on into the fight by running the original: boot, title, file 1, new game (its own routines), then its own "enter the room" routine with the door record of the boss' room.
   rom = the user's own file (524288 bytes, CRC32 8DC07C35), must stay in memory. Returns 1, or 0. extra is not used: this game has no harder mode. */
int  dl2_start_boss(Dl2 *d, const u8 *rom, u32 size, int boss, int extra);
int  dl2_step(Dl2 *d, u8 buttons, Dl2View *v);                       /* one frame; returns v->fight */
int  dl2_audio(Dl2 *d, s16 *out, int max);                           /* 800 stereo samples (48000 Hz) for every step */
int  dl2_retry(Dl2 *d);                                              /* back to the start of the fight */
/* the original's own ability or friend for its Kirby, as the game sets them when he enters a stage with one (needs its own pictures: only between fights). Call before dl2_start_boss's fight begins: see dl2_start_with */
int  dl2_start_with(Dl2 *d, const u8 *rom, u32 size, int boss, int power, int friend_);
int  dl2_power(const Dl2 *d);
int  dl2_friend(const Dl2 *d);                                       /* the friend he has now, DL2_A_* */
int  dl2_friend_health(const Dl2 *d);                                /* 0..6 */
int  dl2_own_health(const Dl2 *d);                                   /* Kirby's own, 0..12, also while a friend is with him */
void dl2_friend_begin(Dl2 *d, int health, int own);                  /* after dl2_start_with, before the first step: how well the friend is, and Kirby himself */
/* an outside player in Kirby's place, see dl1.h: x,y = the middle of his feet, the picture's places 1/256 */
void dl2_outside(Dl2 *d, int on, s32 x, s32 y);
void dl2_place(const Dl2 *d, s32 *x, s32 *y);                         /* where the original has put its own Kirby (his feet), for the start of a fight: ask before dl2_outside */
int  dl2_hit_boss(Dl2 *d, int power);                                /* as many stars' worth of damage, through the original's own hit routine (0:2696) in the next step */
int  dl2_hit_slot(Dl2 *d, int slot, int power);
int  dl2_hit_points(Dl2 *d, int slot, int points);                   /* the same in the original's points, 10 to a star */
int  dl2_hazards(const Dl2 *d, Dl2Hazard *h, int max);
int  dl2_take(Dl2 *d, int slot, int how);                            /* 0 = gone (swallowed), 1 = destroyed by a blow, with the original's own burst */

/* ---- WORLD: the original Kirby on ground from outside, as in dl1.h ----
   The original program moves him (walk, run up and down slopes, jump, fly, inhale, spit, swallow, duck, swim, his seven abilities, hurt); the ground is asked from the callback. No boss, enemies, doors, music.
   Use: dl2_start_world, dl2_world, dl2_world_put, then once per frame: dl2_world_offer for each thing he may inhale, dl2_step, draw the View.
   In the View kx/ky and all groups' x/y are WORLD pixels (1/256, y down). ky and Kirby's group y are 7 pixels above his feet. View.cell/solid/tile are not filled.
   View.fight: DL2_F_RUN; DL2_F_LOST when his health is 0, then DL2_F_LOST_OVER: call dl2_world_put. SELECT drops his ability as in the original (a star that he can inhale again); START does nothing.
   His body for the ground is the original's: 14 wide (x-7..x+6), 14 high. Slopes of 45 degrees are the original's own; gentler ones and steps of up to 7 pixels are ours: he walks over them without a jump, and the original is told "slope". */
int  dl2_start_world(Dl2 *d, const u8 *rom, u32 size);               /* 0 = not the known ROM */
void dl2_world(Dl2 *d, Dl2Solid f, void *user);
int dl2_world_door(Dl2 *d);                                             /* he goes through a door: the original's own door action, up to where he only goes in: puffed up he breathes out, with a full mouth he spits it out; then he stands. Whatever else he does ends too, as there. 0 = not now (no health). As long as d->leave is not 0 it runs (no buttons); a dl2_world_put before that brings it to its end first */
void dl2_world_shift(Dl2 *d, s32 x, s32 y);                          /* pixels, y down: he is somewhere else and goes on with what he does */
void dl2_world_put(Dl2 *d, s32 x, s32 y);                            /* x = his middle, y = his feet. Speeds 0; he keeps mouth, ability and health, unless he is dead: then everything starts anew */
int  dl2_world_hurt(Dl2 *d, int power, int from_right);              /* power in his points (12 = all) through the original's own hurt routine, in the next step. Returns 0 while he cannot be hurt */
void dl2_world_health(Dl2 *d, int n);                                /* 0..12 */
/* a thing he may inhale: id = yours, middle and half size; power = the ability it gives when swallowed (DL2_P_*, -1 none). Returns 0 not caught, 1 being drawn in, 2 in his mouth, -1 no room. Keep offering it once caught; stop after 2. */
int  dl2_world_offer(Dl2 *d, int id, s32 x, s32 y, s32 hw, s32 hh, int power);
int  dl2_world_pulls(const Dl2 *d, Dl2Pull *p, int max);
/* after dl2_step: what of his can strike: slots 16..18 his shots (star, air puff, shots of his abilities), slot 0 his body while an ability makes it a weapon. damage in the original's points (a star 10).
   When a shot has hit: dl2_take(d, slot, 1), it bursts as in the original (those that go through things do not). bursts = the original's kind of shot (A5+5A) or of blow (A05D). */
int  dl2_world_shots(const Dl2 *d, Dl2Hazard *h, int max);
int  dl2_world_breath(const Dl2 *d);                                 /* 1: he breathes in right now */
int  dl2_world_guard(const Dl2 *d);                                  /* 1: a touch does nothing to him now (Burning, Stone, or he blinks), as in 0:27AD */
/* a friend who waits in a room, by the original's own object 1E (who comes out of the bag), without the bag.
   show: a second Dl2 (a copy of `from`, which has been started as a world) in which only he is: he stands at x, on the ground y, idles by his own program and is seen however far away the player is. Step it with dl2_step and draw only the group for which dl2_friend_group is not 0.
   meet: before each dl2_step of the player's own Dl2, with the friend's group place: the original's own question whether he is touched (1A:453C), and its own way onto him. 1 = he has him now (once; then stop showing him) */
int  dl2_friend_show(Dl2 *f, const Dl2 *from, int friend_, s32 x, s32 y);
int  dl2_friend_group(const Dl2 *f, const Dl2Group *q);
int  dl2_friend_meet(Dl2 *d, int friend_, s32 x, s32 y);
void dl2_friend_set(Dl2 *d, int friend_, int health, int own);       /* world only: he has this friend (0 none) from another room; nothing of it is seen or heard */
int  dl2_friend_lose(Dl2 *d, int from_right);                        /* world: the last blow for the friend, in the next step and whatever protects them: he runs away by the original's own rule. 0 = there is none, or his way onto him is not over */
int  dl2_give(Dl2 *d, int power);                                    /* he gets this ability in the original's own way (swallows it) as soon as he stands on the ground with an empty mouth. 1 = will be done */
#endif
