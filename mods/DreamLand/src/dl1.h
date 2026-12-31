/* dl1.h - Kirby's Dream Land 1 (Game Boy), Whispy Woods fight, played by the original program on gb.c.
   The renderer calls dl1_step once per 60 Hz frame and draws what the View says. No C runtime (but the DLL must offer a memcpy, clang makes calls to it), no floats, no globals
   that change: everything is in struct Dl1 (about 255 KB, a View about 76 KB: put them in static memory, not on the stack).

   PLACES. All places are ROOM PIXELS of the original, x to the right, y DOWN, in 1/256 pixel (s32, 8 bits fraction).
   The room (stage 0, room 4) is 160 wide and 384 high; Kirby falls through the upper part, the fight takes place in the
   ARENA = the lowest screen: x 0..159, y 256..383. The ground's surface is y = 368, the tree's trunk begins at x = 112.
   Picture pixel = room pixel - View.cam_x/cam_y.
   THE OTHER BOSSES fight on one fixed picture too. Their places are given as if it lay where Whispy's does: the picture is x 0..159, y 256..383, its ground 368 (Kabula: no ground, the sky scrolls by). */
#ifndef DL1_INCLUDED
#define DL1_INCLUDED
#include "gb.h"

#define DL1_ROOM_CW 21          /* cells of 8x8; the 21st column only shows while the picture scrolls (View.bg_dx) */
#define DL1_SIDE_C 26
#define DL1_ROOM_CH 49
#define DL1_ARENA_Y 256         /* room pixels */
#define DL1_GROUND_Y 368
#define DL1_TREE_X 112
#define DL1_MAXCELL 48
#define DL1_MAXGROUP 17

/* what a sprite group is */
enum { DL1_K_KIRBY=1,           /* the original Kirby */
  DL1_K_BOSS,                   /* Whispy's face (eyes and mouth are sprites laid over the tree's background tiles) */
  DL1_K_APPLE,                  /* falling / rolling apple (can be inhaled, hurts) */
  DL1_K_GUST,                   /* Whispy's air puff (hurts) */
  DL1_K_STAR,                   /* star spat by Kirby */
  DL1_K_AIR,                    /* Kirby's own air puff */
  DL1_K_SPARKLE,                /* the Sparkling Star that flies out of the beaten Whispy: touching it starts the original's ending */
  DL1_K_COPY,                   /* the two extra Kirbys of the original's victory dance */
  DL1_K_FX,                     /* effects: dust, inhale lines, small stars, bursts, tears */
  DL1_K_OTHER,
  DL1_K_ITEM,                   /* an item of the original's (dl1_give): lies on Kirby for one or two frames, then he has it */
  DL1_K_FIRE,                   /* his fire breath (Superspicy Curry) */
  DL1_K_BOMB,                   /* the bomb he has spat out. There is no "held" bomb: it is in his mouth, he looks like with a star in it */
  DL1_K_BLAST,                  /* its explosion (still a shot, half box 20 x 20) */
  DL1_K_SHOUT };                /* the Mike he has spat out: the microphone itself, then the waves of his shout */

typedef struct Dl1Cell {        /* one 8x8 hardware sprite; px is already flipped the way it is shown */
  s16 dx, dy;                   /* its upper left corner, whole pixels from the group's anchor */
  u8 pal;                       /* 0/1: which of View.obp */
  u8 behind;                    /* 1: behind the background's colours 1-3 */
  u8 oam;                       /* its hardware sprite number (same as gb layer - GB_L_SPR); where two overlap, the one with the smaller x on the picture is in front, with equal x the lower number (hardware rule) */
  u8 tile;
  u8 px[64];                    /* row by row, 0 = transparent, 1..3 = colour index: shade = View.obp[pal][px] */
} Dl1Cell;

typedef struct Dl1Group {
  u8 kind;                      /* DL1_K_* */
  u8 slot;                      /* the original's object slot 0..15 (0 = Kirby): stable while the object lives; 16 = the lines of Kirby's breath while inhaling */
  u8 facing;                    /* 0 = right, 1 = left (Kirby; for others: the way it moves) */
  u8 pal;                       /* palette of its first cell (blinking = this changes) */
  u16 serial;                   /* changes when a slot gets a new object: (slot,serial) = one object's life */
  u16 pic;                      /* the original's picture number (address of its sprite list) */
  s32 x, y;                     /* anchor, room pixels, 1/256 */
  s32 vx, vy;                   /* speed, 1/256 pixel per frame (Kirby: what he moved in this step) */
  s16 minx, miny, maxx, maxy;   /* box of the non-transparent pixels relative to the anchor, max exclusive */
  u32 hash;                     /* of the composed picture (pixels and offsets, NOT palette and place): key for cached meshes */
  int ncell; Dl1Cell cell[DL1_MAXCELL];
} Dl1Group;

/* Dl1View.kstate */
enum { DL1_KS_STAND, DL1_KS_WALK, DL1_KS_JUMP, DL1_KS_FALL, DL1_KS_DUCK, DL1_KS_FLY, DL1_KS_INHALE, DL1_KS_FULL /* mouth full, on the ground */,
  DL1_KS_FULLAIR, DL1_KS_SPIT /* spits the star */, DL1_KS_HURT, DL1_KS_DEAD, DL1_KS_DANCE,
  DL1_KS_EXHALE /* blows the air puff out, ends flying */, DL1_KS_SWALLOW /* gets it into the mouth / gulps it down */,
  DL1_KS_FIRE /* breathes fire, on the ground or in the air */, DL1_KS_SHOUT /* shouts into the Mike: the original holds everything else still */ };
/* Dl1View.fight */
enum { DL1_F_INTRO,             /* falling in / the boss' bar fills up */
  DL1_F_RUN, DL1_F_WON,         /* his health is 0: the original goes on with its own ending (crying, star, dance) */
  DL1_F_WON_OVER,               /* the ending is through: the original leaves the arena. Stop showing it. */
  DL1_F_LOST,                   /* Kirby lost his last health: his death jump runs */
  DL1_F_LOST_OVER };            /* the original leaves the arena (life lost). dl1_retry() puts him back in. */
/* Dl1View.events: what happened in this step */
enum { DL1_E_KIRBY_HURT=1, DL1_E_BOSS_HURT=2, DL1_E_STAR=4 /* star spat */, DL1_E_AIR=8 /* air puff blown */, DL1_E_JUMP=16, DL1_E_INHALE=32 /* begins */,
  DL1_E_SWALLOWED=64 /* something came into the mouth */, DL1_E_BOSS_DEAD=128, DL1_E_KIRBY_DEAD=256, DL1_E_APPLE=512 /* new apple */, DL1_E_GUST=1024 /* new air puff of Whispy */,
  DL1_E_LAND=2048, DL1_E_POWER=4096 /* View.power has changed to a power (also back to the leaf after a Mike or a bomb) */, DL1_E_FIRE=8192 /* one breath of fire */, DL1_E_BOMB=16384 /* bomb spat out */,
  DL1_E_BLAST=32768 /* it goes off */, DL1_E_SHOUT=65536 /* the Mike's shout begins */ };
/* the four items that give the original Kirby something (dl1_give, dl1_power, View.power) */
enum { DL1_P_NONE=-1, DL1_P_CURRY, DL1_P_MIKE, DL1_P_BOMB, DL1_P_MINT, DL1_POWERS };

typedef struct Dl1Hazard {      /* a box that hurts: centre and half size, room pixels 1/256 */
  u8 kind, slot, damage, inhalable;   /* damage in the original's health points (Kirby has 6) */
  s32 x, y, hw, hh;  u8 bursts /* touching Kirby ends it */, hittable /* a shot reaches it */; } Dl1Hazard;

/* all bosses and mid bosses of the game: where the original has them, and what later play lists need to know */
enum { DL1_WHISPY, DL1_POPPY, DL1_LOLOLO, DL1_LOLALA, DL1_KABULA, DL1_KRACKOJR, DL1_KRACKO, DL1_DEDEDE, DL1_BOSSES };
typedef struct Dl1Boss { const char *name; u8 mid /* mid boss */, flying /* Kirby flies all the time, no ground */, stage, room, at[4] /* the way in, as in the original's door table: picture's corner in blocks, Kirby's block on it */; u16 prop; u8 bars /* what his bar shows when it is full */, hits /* how many stars he takes */; } Dl1Boss;
extern const Dl1Boss dl1_bosses[DL1_BOSSES];

typedef struct Dl1View {
  u32 frame; int fight; u32 events;
  s32 cam_x, cam_y;             /* room pixel (1/256) at the picture's upper left corner */
  s16 shake_x, shake_y;         /* always 0 here: this fight never shakes the picture */
  /* sprites, back to front as the hardware would show them */
  int ngroup; Dl1Group group[DL1_MAXGROUP];
  /* background: the whole room. In this fight it never changes after the start: Whispy's face is a sprite group and his tree does not move. cell[y][x] = tile number; tile[n] = its pixels 0-3; shade = bgp[px]. Colour 0 is the sky. */
  s16 bg_dx;                    /* 0..7: the background begins that many pixels further left */ s16 bg_dy;      /* the same, up */
  u8 taken;                     /* an outside player: the original has swallowed Kirby (King Dedede) and moves him by itself; his place is kx, ky, kshown = he is seen, cost = what it costs him in this step */
  u8 kshown, cost;
  u8 cell[DL1_ROOM_CH][DL1_ROOM_CW];
  u8 solid[DL1_ROOM_CH][DL1_ROOM_CW];         /* 0 = air, else the original's collision number of that block (2 = solid ...) */
  u8 cell_changed[DL1_ROOM_CH][DL1_ROOM_CW];  /* 1: number or pixels of this cell differ from the last step (all 1 after a start) */
  int any_cell_changed;
  u8 side[2][DL1_ROOM_CH][DL1_SIDE_C],side_there[2][DL1_SIDE_C]; /* the level's own map to the left ([0], the last one is next to the picture) and right (from column 21) of it; there = the level has such a column */
  u8 tile[256][64]; u8 tile_changed[256];
  u8 bgp[4], obp[2][4];         /* colour index -> shade 0 (lightest) .. 3 (darkest) */
  u8 lcd_on;                    /* 0: the original shows a white picture (loading) */
  /* Kirby */
  u8 kanim;                     /* the original's own state number 0..28 (its table of animations at 157D), 255 = a special animation (hurt, death, dance) */
  u8 kstate, kfacing, kinvincible /* frames left; he blinks: his group is missing in every other pair of frames, as in the original */, konground;
  s32 kx, ky, kvx, kvy;         /* anchor as in his group (8 pixels above his feet); what he moved in this step */
  s32 kbox_x, kbox_y, kbox_hw, kbox_hh;       /* the box the original tests for touches: centre, half size */
  /* panel */
  u8 health, health_max, lives, boss_health, boss_health_max, boss_bar /* the bar is shown */, boss_reeling /* 1: his hurt face is on (34 frames after a hit) */; u32 score;
  /* sounds the original asked for in this step (it also plays them itself: gb_audio(&d->gb,...)) */
  int nsfx; u8 sfx[4]; int nmusic; u8 music[4];
  int power;                    /* DL1_P_*, -1 = none */
  int power_left;               /* frames until the original ends it (curry, mint); 0 = no clock runs: Mike and bomb last until spat out or swallowed, the leaf in Kabula's sky for ever */
} Dl1View;

/* ---- WORLD: what the ground is (see dl1_world below) */
typedef struct Dl1Ground {      /* one block of 16x16 world pixels; all 0 = air */
  u8 solid;                     /* 1: solid from all sides */
  u8 oneway;                    /* 0 no, 1 carries only from above, 2 the same and he drops through it with DOWN (the original's block number 1) */
  u8 ladder;                    /* not used: the original has no ladders (he flies up) */
  u8 water;                     /* 1: water (the original's number 6: he swims) */
  s8 top_l, top_r, bot_l, bot_r;/* heights in pixels from the block's lower edge, 0..16; a full block is 16,16,0,0 */
} Dl1Ground;
typedef void (*Dl1Solid)(void *user, s32 bx, s32 by, Dl1Ground *g);   /* block numbers = world pixel >> 4, y DOWN; *g comes zeroed */
typedef struct Dl1Pull { int id; int state; s32 x, y; } Dl1Pull;      /* state 1: he is drawing it in, it is at x,y now; 2: it just went into his mouth (reported in one step) */
#define DL1_MAXOFFER 12
typedef struct Dl1GCache { s32 bx, by; int ok; Dl1Ground g; } Dl1GCache;
typedef struct Dl1Offer { int id; s32 px, py, ox, oy, sx, sy; u8 used, seen, slot, state, told; } Dl1Offer;

/* inner state: not for the renderer (except gb, for gb_audio) */
typedef struct Dl1Latch { u8 w[0x420]; u8 h[0x80]; u8 own_slot[18]; u8 own_at[18]; int nown; s32 orgx, orgy; } Dl1Latch;   /* D000-D41F, HRAM and who owns which sprite, at the moment the sprites went out */
typedef struct Dl1 {
  GB gb;                        /* the machine */
  GB next;                      /* scratch: the machine a moment later (its VBlank work done) */
  GB ready;                     /* the machine at the start of the fight, made at run time by dl1_start_fight */
  u8 watch[0x2000];
  int ok, door, fight, over, fresh;
  int boss, bar_max, bar_last, bar_still, won_for; int dance; u32 frame, ev, tilehash[256];
  Dl1Latch cur, shown, cur0; s32 lkx, lky; int moved;
  u16 serial[16], rec[16], rec0[16]; u8 newobj[16]; int latched; u32 evout;
  int nsfx, nmusic; u8 sfx[4], music[4]; u8 last_health, last_boss, last_ground, last_mouth, last_inh;
  u8 cell[DL1_ROOM_CH][DL1_ROOM_CW]; Dl1View *v;
  int outside; s32 ox, oy; int hits, hit_at; u8 take[16];
  int asks /* in its last step his state came to the original's own question for a door: Up at one would take it */, whole /* the door action is shown to its end; else it stops where he goes in */; int hold; int leave /* the door action of the original runs, since so many steps */; int world; s32 orgx, orgy; Dl1Solid solid; void *suser; int drop, stand, put, idle; s32 dropy, lastx; int hurt, hurt_right; Dl1GCache gc[64]; Dl1Offer of[DL1_MAXOFFER];
  int give /* power + 1 asked for */, give_wait, item /* slot of the item on its way to him */, last_power; u8 last_blast[2], last_shout;
} Dl1;

/* From power on into the fight, by running the original program: boot, title, start, then the original's own door routine is
   led to the door of Whispy's room. rom = the user's own file (262144 bytes, CRC32 40f25740), must stay in memory.
   Takes about 0.12 s (it runs 220 frames without giving pictures). Returns 1, or 0 if this ROM is not the known one. */
int  dl1_start_fight(Dl1 *d, const u8 *rom, u32 size);
/* the same for any boss, DL1_WHISPY... ; extra = 1: as in the original's harder Extra Game (its own switch, Up + A + Select at the title) */
int  dl1_start_boss(Dl1 *d, const u8 *rom, u32 size, int boss, int extra);
/* one frame. buttons = GB_* bits. Returns v->fight. The View is the picture the Game Boy is ABOUT to show, i.e. no added delay. */
int  dl1_step(Dl1 *d, u8 buttons, Dl1View *v);
/* sound: 800 stereo samples (48000 Hz) for every dl1_step; see gb_audio */
int  dl1_audio(Dl1 *d, s16 *out, int max);
/* back into the fight with full health (after LOST_OVER, or any time) */
int  dl1_retry(Dl1 *d);

/* ---- the original Kirby's items ----
   Puts one of the original's own items (DL1_P_*) on him: its own record from the enemy lists, made by its own routine "new object at Kirby's place" (0:37B9). The original then finds that he touches it
   (5:4336) and gives him the power (5:4600), with its sounds, music, blinking and clock. In the picture after two dl1_steps (event DL1_E_POWER).
   Returns 1 if it is on its way, 0 if not possible now: an outside player, before or after the fight, no health left, everything held still (shout, King Dedede has swallowed him), no free object slot, or
   the curry at Kabula: he flies there by the leaf, the original lets the curry replace it, and he falls out of the sky and is lost (seen after 62 steps). Mike and bomb work there; after spitting he hangs still
   until UP is pressed, then he flies on with the leaf.
   curry: 1020 frames, B = fire (every 15 frames; one star's worth of damage to a boss). mint: 850 frames, he flies, B = air bullets (every 15 frames; as all his air puffs they do nothing to a boss except Kabula).
   Mike, bomb: come into his mouth, B spits: one shout of the Mike destroys all that is in the picture except bosses; the bomb counts as one star, now and then two (its explosion can hit once more); DOWN swallows them, then they are gone.
   Blows do not end a power. The original's own rules when he has one already: curry and leaf replace each other and what is in his mouth; a Mike or a bomb taken DURING the curry is not kept in the mouth,
   but its note stays (D3BE) and the next star or air puff he spits is one. So ask dl1_power first if a pickup must not be wasted. King Dedede's swallowing empties his mouth in the same way. */
int  dl1_give(Dl1 *d, int power);
int  dl1_power(const Dl1 *d);                                        /* what he has now: DL1_P_* or -1 */
int  dl1_power_left(const Dl1 *d);                                   /* see View.power_left */

/* ---- an outside player (a 3D character) in Kirby's place ---- */
/* on=1: the original Kirby takes no buttons, cannot be touched and is not in the View's groups; he only serves as the point the
   original aims at (apples roll to his side, the camera), so give the 3D character's place every frame: x,y = middle of the feet, room 1/256 px. */
void dl1_outside(Dl1 *d, int on, s32 x, s32 y);
/* where the original has put its own Kirby (middle of the feet, room 1/256 px); to be asked at the fight's start, before the first dl1_outside: from then on it is the outside player's place */
void dl1_place(const Dl1 *d, s32 *x, s32 *y);
/* hits Whispy as if a star had hit him, through the original's own hit routine. power = number of star hits (1 = one bar of his 6).
   Done inside the next dl1_step (event DL1_E_BOSS_HURT). Returns 0 (nothing done) while the fight has not begun or is over, else 1.
   NOTE: the original has no pause after a hit: a second star counts even while he reels. So call this ONCE per blow, not in every
   frame a weapon touches him; View.boss_reeling tells when his hurt face is on, if the caller wants a pause of its own. */
int  dl1_hit_boss(Dl1 *d, int power);
int  dl1_hit_slot(Dl1 *d, int slot, int power);                       /* the same for one of two bosses (Lololo, Lalala): the slot of his box */
/* the boxes that hurt right now (Whispy himself, apples, gusts). Returns how many. */
int  dl1_hazards(const Dl1 *d, Dl1Hazard *h, int max);
/* takes an object away as the original does when Kirby's shot or his mouth gets it. how: 0 = just gone, 1 = bursts (the original's own hit record, with points). Done inside the next dl1_step. Returns 1 if it was there. */
int  dl1_take(Dl1 *d, int slot, int how);

/* ---- WORLD: the original Kirby on ground from outside ----
   The original program moves him (walk, jump, fly, inhale, spit, duck, swim, hurt, all its numbers); the ground is asked from the callback. No boss, enemies, doors, music.
   Use: dl1_start_world, dl1_world, dl1_world_put, then once per frame: dl1_world_offer for each thing near him, dl1_step, draw the View.
   In the View kx/ky, all groups' x/y and cam_x/cam_y are WORLD pixels (1/256, y down, any range up to +-8 million pixels). ky and Kirby's group y are 8 pixels above his feet.
   View.cell/solid/tile are not filled. View.fight: DL1_F_RUN; DL1_F_LOST when his health is 0 (the original's death jump runs), then DL1_F_LOST_OVER: call dl1_world_put.
   START and SELECT do nothing.
   His body for the ground is the original's: 10 wide (x-5..x+4), 16 high; full in his mouth or flying too. He is stopped by a wall exactly at a block's edge.
   SLOPES are ours, the original has only full blocks: his height follows the surface under his middle; surfaces up to 7 pixels higher or lower are walked onto without a jump
   (so 1/3 steps are walked, 1/2 steps (8) are walls); his speed on slopes is that of flat ground; standing on a slope he does not slide. On full blocks nothing of this acts. */
int  dl1_start_world(Dl1 *d, const u8 *rom, u32 size);               /* about 0.1 s; 0 = not the known ROM */
void dl1_world(Dl1 *d, Dl1Solid f, void *user);
int dl1_world_door(Dl1 *d);                                             /* he goes through a door: the original's own door action, up to where he only goes in: puffed up he breathes out, with a full mouth he spits it out; then he stands. Whatever else he does ends too, as there. 0 = not now (no health). As long as d->leave is not 0 it runs (no buttons); a dl1_world_put before that brings it to its end first */
void dl1_world_shift(Dl1 *d, s32 x, s32 y);                          /* pixels, y down: he is somewhere else and goes on with what he does */
void dl1_world_put(Dl1 *d, s32 x, s32 y);                            /* x = his middle, y = his feet, world 1/256 pixel. Speeds 0; he keeps a full mouth and his health, unless he is dead: then everything starts anew */
/* damage through the original's own hurt routine in the next dl1_step: knock back, 90 frames invulnerable. from_right: the blow came from his right. Returns 0 while he cannot be hurt. */
int  dl1_world_hurt(Dl1 *d, int power, int from_right);
void dl1_world_health(Dl1 *d, int n);                                /* sets his health, 0..6; read it from View.health. 0 = he dies */
/* call every frame, before dl1_step, for each thing he could inhale: id = yours, middle and half size in world 1/256 pixel. The original's own test decides: he faces it, middle less than
   42 pixels away and less than 20 higher or lower (a thing larger than 6 half: the point of its box nearest to him counts). Returns 0 = not caught, 1 = being drawn in, 2 = swallowed, -1 = no room (12 at once, 8 near him).
   Once caught, keep offering it (its place is then ignored); stop offering it after 2. */
int  dl1_world_offer(Dl1 *d, int id, s32 x, s32 y, s32 hw, s32 hh);
int  dl1_world_pulls(const Dl1 *d, Dl1Pull *p, int max);             /* after dl1_step: things being drawn in or just swallowed */
/* after dl1_step: boxes of his star (DL1_K_STAR), air puff (DL1_K_AIR), fire (DL1_K_FIRE), bomb (DL1_K_BOMB) and its explosion (DL1_K_BLAST). When one hit something: dl1_take(d, slot, 1) = it bursts as in the original. Walls stop them by themselves. */
int  dl1_world_shots(const Dl1 *d, Dl1Hazard *h, int max);
#endif
