/* adv.h - the bosses and midbosses of Kirby's Adventure (NES, 1993), played by the original program on nes.c.
   The renderer calls adv_step once per 60 Hz frame and draws what the View says. No C runtime (but the DLL must offer memcpy/memset), no floats, no globals
   that change: everything is in struct Adv (put it and the View in static memory, not on the stack).

   PLACES are ROOM PIXELS of the original, x to the right, y DOWN, in 1/256 pixel (s32, 8 bits fraction). A room is View.room_w x room_h pixels, made of blocks of 16 x 16.
   The picture above the status panel is 256 x 176 (the original keeps its left 8 columns blank in all rooms but the Wizard's: View.x0). Picture pixel = room pixel - View.cam_x/cam_y. */
#ifndef ADV_INCLUDED
#define ADV_INCLUDED
#include "nes.h"

#define ADV_PIC_W 256
#define ADV_PIC_H 176
#define ADV_SPR_H 175           /* rows that can hold sprites: the original switches them off for the last one, where its panel begins (that row can flicker by a tile, better leave it away) */
#define ADV_PIC_X0 8            /* first column that shows */
#define ADV_BW 17               /* blocks of View.solid */
#define ADV_BH 13
#define ADV_MAXCELL 64
#define ADV_MAXGROUP 24
#define ADV_SLOTS 18            /* the original's objects: 1 = Kirby, 2..5 what belongs to him, 6..8 his shots, 9..17 all others */
#define ADV_STAR 10             /* damage of one spat star in the original's points: what one "hit" of adv_hit_boss is worth */

/* what a sprite group is */
enum { ADV_K_KIRBY=1, ADV_K_BOSS, ADV_K_ENEMY /* can be inhaled; hurts if AdvHazard.damage */, ADV_K_HAZARD /* hurts, cannot be inhaled */, ADV_K_SHOT /* Kirby's own: star, air puff, what an ability fires */,
  ADV_K_ITEM /* things to take: the sword, stars with an ability, food, the warp star */, ADV_K_FX };

typedef struct AdvCell {        /* one 8x16 hardware sprite; px is already flipped the way it is shown */
  s16 dx, dy;                   /* its upper left corner, whole pixels from the group's anchor */
  u8 pal;                       /* 0..3: View.obj[pal] */
  u8 behind;                    /* 1: behind the background's colours 1-3 */
  u8 oam;                       /* its hardware sprite number; where two overlap the lower number is in front */
  u8 px[128];                   /* row by row, 0 = transparent, 1..3: colour = View.obj[pal][px] */
} AdvCell;
typedef struct AdvGroup {
  u8 kind, slot;                /* ADV_K_*; the original's object slot (18 = none: things its program draws by itself) */
  u8 type;                      /* the original's object number */
  u8 back;                      /* 1: the part of an object that the original draws behind everything else (it makes a group of its own) */
  u8 facing;                    /* 0 right, 1 left */
  u8 pal;                       /* palette of its first cell */
  u16 serial;                   /* changes when a slot gets a new object: (slot,serial) = one object's life */
  s32 x, y, vx, vy;             /* anchor (room, 1/256) and speed (1/256 per frame) */
  s16 minx, miny, maxx, maxy;   /* box of the non-transparent pixels relative to the anchor, max exclusive */
  u32 hash;                     /* of the composed picture (pixels, offsets, palette numbers; NOT the colours): key for cached meshes together with View.objhash */
  int ncell; AdvCell cell[ADV_MAXCELL];
} AdvGroup;
typedef struct AdvHazard {      /* a box that hurts: centre and half size, room 1/256 */
  u8 kind, slot, type, damage;  /* damage in health bars (Kirby has 6) */
  u8 inhalable, hittable, bursts /* touching Kirby takes 2 points from it: small things end */, ability /* the original's number of what it gives when swallowed, 0xFF nothing */; s32 x, y, hw, hh; int health; } AdvHazard;

/* the game's bosses in its own order */
enum { ADV_POPPY, ADV_FROSTY, ADV_WHISPY, ADV_WHEELIE, ADV_KNIGHTS1, ADV_TICKTOCK, ADV_PAINT, ADV_BUGZZY, ADV_KNIGHTS2, ADV_BONKERS, ADV_SHINE, ADV_TURTLE, ADV_KNIGHTS3, ADV_KRACKO,
  ADV_KNIGHTS4, ADV_LION, ADV_MOLE, ADV_KNIGHTS5, ADV_META, ADV_DEDEDE, ADV_ORB, ADV_WIZARD, ADV_BOSSES };
typedef struct AdvBoss { const char *name, *where; u8 mid, flying; u8 type /* its object number */, type2; u16 room; u8 screen, pos /* the way in: as in the original's door table */; s8 level /* 0..6 = started through the original's door to that level's boss, else -1 */;
  u8 fast /* this room holds the original's faster kind */; } AdvBoss;
extern const AdvBoss adv_bosses[ADV_BOSSES];

enum { ADV_KS_STAND, ADV_KS_WALK, ADV_KS_JUMP, ADV_KS_FALL, ADV_KS_DUCK, ADV_KS_FLY, ADV_KS_SLIDE, ADV_KS_CLIMB, ADV_KS_HURT, ADV_KS_DEAD, ADV_KS_OTHER };
enum { ADV_F_INTRO, ADV_F_RUN, ADV_F_WON /* his health is 0; the original goes on with its own ending */, ADV_F_WON_OVER /* it leaves the arena */, ADV_F_LOST, ADV_F_LOST_OVER };
enum { ADV_E_KIRBY_HURT=1, ADV_E_BOSS_HURT=2, ADV_E_SHOT=4 /* new shot of Kirby's */, ADV_E_ABILITY=8 /* View.ability has changed to an ability */, ADV_E_BOSS_DEAD=16, ADV_E_KIRBY_DEAD=32, ADV_E_NEW=64 /* a new thing that is not Kirby's */, ADV_E_STAR=128 /* the world only: he has spat */, ADV_E_INHALE=256 /* the world only: his mouth is full now */, ADV_E_SWALLOWED=512 /* the world only */ };

typedef struct AdvView {
  u32 frame; int fight; u32 events; u8 shown /* 0: the original shows a blank picture (loading) */;
  s32 cam_x, cam_y; int room, room_w, room_h /* pixels */;
  int ngroup; AdvGroup group[ADV_MAXGROUP];      /* back to front */
  /* the background exactly as the console draws it, all effects in it, without any sprite: the console's colour number 0..63, + 0x40 where it is one of a tile's colours 1-3 (these hide "behind" sprites) */
  u8 bg[ADV_PIC_H][ADV_PIC_W];
  u8 bg_dx, bg_dy;              /* 0..7: a tile's edge lies that many pixels left of/above the picture's corner */
  int bg_changed;               /* 0: the same as in the last step */
  u8 solid[ADV_BH][ADV_BW];     /* what the blocks are, from block (cam_x >> 12, cam_y >> 12) on; the original's numbers: 0xFF air, 0x0D solid, 0x0F carries from above only, below 0x0D slopes */
  u8 obj[4][4]; u32 objhash;    /* sprite colours: the console's colour numbers (nes_rgb[] = 0xRRGGBB) */
  u8 emphasis, x0;              /* x0: first column that shows: 8, in the Wizard's room 0 */
  /* Kirby */
  u8 kstate, kpose /* the original's own number (62C7) */, kfacing, kinvincible, kshown; s32 kx, ky, kvx, kvy;      /* ky = his middle, his feet are ADV_FEET lower */
  s32 kbox_y, kbox_hw, kbox_hh; /* the box the original tests for touches: middle at kx, kbox_y */
  int ability;                  /* the original's number 0..24, -1 = none */
  /* panel */
  u8 health, health_max /* bars: 6, in the Extra Game 3 */, lives; int points /* health in points, 8 to a bar */; int boss_health, boss_health_max; u32 score;
  u8 cost;                      /* outside player: bars the original has taken from its own Kirby in this step (being swallowed and the like) */
  u8 held;                      /* outside player: 1 = something of the original's has hold of Kirby and moves him (swallowed, thrown, a scene): put the character at kx, ky until it is 0 again */
  int nsfx; u8 sfx[4]; int nmusic; u8 music[4];
  u8 konground, kmouth /* he has something in it */, kthru /* he is dropping through a floor */, kladder;      /* the world only; kmouth in the fights too */
  u8 kbreath;                   /* he breathes in */
} AdvView;
#define ADV_FEET 7

/* ---- WORLD: what the ground is (see adv_start_world below) */
typedef struct AdvGround { u8 solid, oneway /* carries from above only: 1; 2 = he can drop through it with DOWN */, ladder /* 1; 2 = its uppermost block */, water; u8 top_l, top_r, bot_l, bot_r; /* height of the ground's upper and lower edge at the block's left and right side, 0..16 from the block's bottom */ } AdvGround;
typedef void (*AdvSolid)(void *user, s32 bx, s32 by, AdvGround *g);   /* block numbers = world pixel >> 4, y DOWN; *g comes zeroed */
#define ADV_MAXOFFER 6
#define ADV_POWERS 25
typedef struct AdvPull { int id, state /* 1 on its way into his mouth, at x, y; 2 told once: it is in his mouth */; s32 x, y; } AdvPull;
typedef struct AdvOffer { int used, id, seen, state, told, power, slot; u8 hw, hh; s32 px, py, sx, sy; } AdvOffer;
typedef struct AdvGCache { int ok; s32 bx, by; AdvGround g; } AdvGCache;
typedef struct AdvLatch { u8 r[0x600], w[0x700]; int n, nhz; struct { u8 o, a, b, back; } own[44]; AdvHazard hz[24]; } AdvLatch;      /* RAM 0000-05FF, 6000-66FF, who owns which sprites, the boxes tested */
typedef struct Adv {
  NES n;                        /* the machine */
  NES next;                     /* scratch: the machine one picture later */
  NES ready;                    /* the machine at the start of the fight, made at run time */
  u8 watch[0x2000]; int ok, boss, extra, lead, left, held, blind /* 1: adv_step gives no picture, only the fight's numbers and events (four times as fast) */, fight, over, main, slot, won_for, max, still, last, room;
  AdvLatch page[2], shown, work; AdvLatch ready_page[2]; /* as they were at the start of the fight */ u8 s68, s69; u16 serial[ADV_SLOTS]; u8 fresh; u8 known[ADV_SLOTS]; u16 knownser[ADV_SLOTS];
  u32 frame, ev; int nsfx, nmusic; u8 sfx[4], music[4]; int last_ability; u32 bghash; s32 lkx, lky;
  int asks /* in its last step his state came to the original's own question for a door: Up at one would take it */, whole /* the door action is shown to its end; else it stops where he goes in */; int leave /* the door action of the original runs, since so many steps */; int outside, oleft; s32 ox, oy; int hits[ADV_SLOTS]; u8 hitage[ADV_SLOTS]; u8 take[ADV_SLOTS]; int life_was; u8 hurtbar; int kept; int force;
  AdvBoss visit /* another room to go to than the boss' */; int world; s32 orgx, orgy, gorgx, gorgy /* the same for the ground: only another one while he rides */; int riding; AdvSolid solid; void *suser; int probe, pdx, pdy; s32 px, py; int hurt, hurt_right, give, give_wait, offering, making, spat, gone, thru, holds /* Back Drop, Throw: he has it in his arms */; u8 last_mouth, burst[ADV_SLOTS]; AdvGCache gc[64]; AdvOffer of[ADV_MAXOFFER];
} Adv;

/* From power on into the fight by the original's own program: title, new game, then its own door routine leads to the boss' room. ines = the player's own file
   (786448 bytes, the 1993 game Rev 1), must stay in memory. Returns 1, or 0 if this is not the known ROM. extra = 1: the original's Extra Game (Kirby has 3 bars of health instead of 6), + 2: with
   the way to the boss where the original has one (Whispy's upper screen, Kracko's climb of 11 screens); without it these two start right at the fight. */
int  adv_start_boss(Adv *d, const u8 *ines, u32 size, int boss, int extra);      /* extra: 1 Extra Game, 2 with the lead-in, + 256 * (the original's number of an ability + 1): he has it from the start */
int  adv_step(Adv *d, u8 buttons, AdvView *v);                      /* one frame; NES_* buttons; returns View.fight. The View is the picture the console is ABOUT to show */
int  adv_audio(Adv *d, s16 *out, int max);                          /* mono, 48000 Hz: 800 samples for every adv_step */
int  adv_retry(Adv *d);                                             /* back to the start of the fight */
int  adv_solid(const Adv *d, int bx, int by);                       /* any block of the room, numbers as in View.solid */

/* ---- an outside player (a 3D character) in Kirby's place: the original Kirby takes no buttons, cannot be touched and is not in the groups; he is only the point the original aims at.
   Give the character's place every frame: middle of the feet, room 1/256 pixel. He still takes what the original's Kirby has to take (Meta Knight's sword). */
void adv_outside_side(Adv *d, int left);      /* where he looks: the Star Rod of the last two fights is swung by the original (his own shots), a player outside presses B in adv_step */
void adv_outside(Adv *d, int on, s32 x, s32 y);
void adv_kirby_at(const Adv *d, s32 *x, s32 *y);                      /* where the original has its Kirby now (feet), also before the first adv_step */
void adv_put(Adv *d, int slot, s32 x, s32 y);                       /* moves one of its things there (middle, room 1/256) and stops it: while an outside player inhales it */
/* hits the boss through the original's own hit routine, as `stars` spat stars would, in the next adv_step (event BOSS_HURT). 0 = not now. slot = -1: the boss (of two: the first that still stands) */
int  adv_hit_boss(Adv *d, int stars);
int  adv_hit_points(Adv *d, int slot, int points);                  /* the same for any object that can be hit, in the original's points (star 10) */
int  adv_can_hit(const Adv *d, int slot);                          /* 1 while the original lets that object be hit; after each hit he has a pause (30 to 100 frames) in which nothing counts */
int  adv_hazards(const Adv *d, AdvHazard *h, int max);              /* everything that hurts right now, that can be inhaled, and the bosses that can be hit; damage 0 = touching it does nothing */
int  adv_take(Adv *d, int slot, int how);                           /* takes a thing away: 0 = just gone (inhaled), 1 = destroyed as by a hit of the original's */

/* ---- WORLD: the original Kirby without a room of the original's: he walks, flies, inhales and uses his abilities on ground that comes from a callback. Places are world pixels, y DOWN, 1/256.
   Use: adv_start_world, adv_world, adv_world_put, then once per frame: adv_world_offer for each thing he may inhale, adv_step, draw the View (all groups; there is no background of his).
   View.fight: ADV_F_RUN; ADV_F_LOST when his health is gone, then ADV_F_LOST_OVER: call adv_world_put. SELECT drops his ability as in the original (a star that he can inhale again); START does nothing. */
int  adv_start_world(Adv *d, const u8 *ines, u32 size);
void adv_world(Adv *d, AdvSolid f, void *user);
void adv_world_put(Adv *d, s32 x, s32 y);                            /* x = his middle, y = his feet. Speeds 0; he keeps mouth, ability and health, unless he is dead: then everything starts anew */
void adv_world_ride(Adv *d, s32 x, s32 y);                           /* every step while Deluxe carries him on something: his feet are there, he stands. adv_world_put ends it */
int adv_world_door(Adv *d);                                             /* he goes through a door: the original's own door action, up to where he only goes in: puffed up he breathes out, with a full mouth he spits it out; then he stands. Whatever else he does ends too, as there. 0 = not now (no health). As long as d->leave is not 0 it runs (no buttons); a adv_world_put before that brings it to its end first */
void adv_world_shift(Adv *d, s32 x, s32 y);                          /* moves him by whole pixels and leaves everything else as it is: something that is not in the ground (the edge of the picture) holds him back */
int  adv_world_hurt(Adv *d, int points, int from_right);             /* points: 48 = all, 8 = one bar, through the original's own routine, in the next step. 0 while he cannot be hurt */
void adv_world_health(Adv *d, int points);                           /* 0..48; 0 = he dies */
/* One of the original's creatures as it is when nobody disturbs it, for a room of somebody else's: d starts the game (a second Adv, about half a second), goes to a room where the original has such a creature and
   writes down what its own program draws there, step by step, until it comes round again. The one that gives Throw is the beaten Rolling Turtle, as he lies there after his fight. power = the number of the ability it gives. 0 = there is none. */
#define ADV_IDLE_POSES 24
#define ADV_IDLE_STEPS 256
typedef struct AdvIdle { int power, poses, steps, low /* its lowest pixel under its middle */, floats /* it keeps so many pixels above the ground */; u8 obj[4][4]; u8 pose[ADV_IDLE_STEPS]; s8 up[ADV_IDLE_STEPS] /* it bobs: so many pixels lower */; AdvGroup g[ADV_IDLE_POSES]; } AdvIdle;
int  adv_idle(Adv *d, const u8 *ines, u32 size, int power, AdvIdle *out);
int  adv_give(Adv *d, int power);                                    /* he gets this ability (0..24) by swallowing it */
/* a thing he may inhale, every frame anew: its middle, its half size, what it gives (-1 nothing). Returns 0 = free, 1 = on its way into his mouth, 2 = in it, -1 = no place */
int  adv_world_offer(Adv *d, int id, s32 x, s32 y, s32 hw, s32 hh, int power);
int  adv_world_pulls(const Adv *d, AdvPull *p, int max);
/* his blows right now: slot 6..8 a shot (type = the original's kind), slot 1 what he has in his hand or is himself (type 1..7); damage in the original's points (star 10). bursts: tell adv_world_shot_gone when it has hit */
int  adv_world_shots(const Adv *d, AdvHazard *h, int max);
int  adv_world_shot_gone(Adv *d, int slot);
int  adv_world_breath(const Adv *d);                                 /* 1: he breathes in right now */
int  adv_world_guard(const Adv *d);                                  /* 1: a touch does nothing to him now */
#endif
