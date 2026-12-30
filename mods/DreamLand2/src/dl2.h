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
enum { DL2_E_KIRBY_HURT=1, DL2_E_BOSS_HURT=2, DL2_E_STAR=4, DL2_E_AIR=8, DL2_E_JUMP=16, DL2_E_INHALE=32, DL2_E_SWALLOWED=64, DL2_E_BOSS_DEAD=128, DL2_E_KIRBY_DEAD=256,
  DL2_E_LAND=2048, DL2_E_POWER=4096 /* he has another ability than before */, DL2_E_PHASE=8192 /* the boss goes on in another form (Kracko, Dark Matter ...) */ };
/* the abilities, in the original's own numbers (A05B; FF = none) */
enum { DL2_P_NONE=-1, DL2_P_BURNING, DL2_P_STONE, DL2_P_ICE, DL2_P_NEEDLE, DL2_P_SPARK, DL2_P_PARASOL, DL2_P_CUTTER, DL2_POWERS };
/* the friends, in the original's own numbers (A071) */
enum { DL2_A_NONE, DL2_A_RICK, DL2_A_KINE, DL2_A_COO, DL2_FRIENDS };

typedef struct Dl2Hazard { u8 kind, slot, damage /* of 12 */, inhalable; s32 x, y, hw, hh; u8 bursts, hittable; } Dl2Hazard;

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

typedef struct Dl2Latch { u8 a[DL2_SLOTS][0x70]; u8 w[0x200] /* DA00..DBFF */, h[0x80]; u8 own_slot[48], own_at[48]; int nown; } Dl2Latch;
typedef struct Dl2 {
  GB gb, next, ready; u8 watch[0x2000];
  int ok, fight, over, fresh, boss, setup, booting; u32 frame, ev, evout, tilehash[256];
  Dl2Latch cur, pend, shown; int latched, moved; s32 lkx, lky, lcx, lcy;
  u16 serial[DL2_SLOTS]; u8 newobj[DL2_SLOTS];
  int nsfx, nmusic; u8 sfx[8], music[4]; u8 last_health, last_boss, last_ground, last_mouth, last_state; u8 life[DL2_SLOTS]; int kills, last_power, reel, won_for, bar_max, dead_mask;
  u8 cell[DL2_ROOM_CH][DL2_ROOM_CW];
  int outside; s32 ox, oy; int hits, hit_at, hit_age, hurtt, grab; u8 take[DL2_SLOTS]; u16 seed;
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
/* an outside player in Kirby's place, see dl1.h: x,y = the middle of his feet, the picture's places 1/256 */
void dl2_outside(Dl2 *d, int on, s32 x, s32 y);
int  dl2_hit_boss(Dl2 *d, int power);                                /* as many stars' worth of damage, through the original's own hit routine (0:2696) in the next step */
int  dl2_hit_slot(Dl2 *d, int slot, int power);
int  dl2_hazards(const Dl2 *d, Dl2Hazard *h, int max);
int  dl2_take(Dl2 *d, int slot, int how);                            /* 0 = gone (swallowed), 1 = destroyed by a blow, with the original's own burst */
#endif
