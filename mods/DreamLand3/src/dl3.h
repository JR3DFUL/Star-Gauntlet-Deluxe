/* dl3.h - where Dream Land 3 (USA) keeps what our mod needs. All of it was found with the player's own ROM and our own machine (tools/), nothing is copied from elsewhere. Offsets count from the start of the 32 KB battery memory (bank 40); 16 bit each unless said otherwise. */
#ifndef DL3_INCLUDED
#define DL3_INCLUDED
#include "snes.h"
int memcmp(const void *a, const void *b, unsigned long long k);
enum {                     /* the state of the game */
    D3_LEVEL = 0x363f, D3_STAGE = 0x3641, D3_ROOM = 0x3643, D3_KIND = 0x362f,   /* kind of game: 0 story, 4 the game's own boss mode, 5 and 6 other extras (the room is not set back to 0 there) */
    D3_COME_IN = 0x39c3, D3_COME_X = 0x39c5, D3_COME_Y = 0x39c7,               /* 1 = Kirby comes in at this place and not at the room's own */
    D3_END = 0x39c1,       /* 1 next room, 5 the last boss is beaten (0 = goes on) */
    D3_PAUSE = 0x001a, D3_FLY = 0x001c,                                          /* FLY 1 = the last fights: Kirby flies with the stick of hearts */
    D3_LIVES = 0x39cf, D3_KIRBY = 0x39d1, D3_GOOEY = 0x39d3,                    /* 10 and 8 at most */
    D3_BAR = 0x39d5, D3_BAR_NOW = 0x39e7, D3_BAR_FULL = 0x39e9,                 /* the boss's bar has 0..16 parts; full and present value in real points */
    D3_ABILITY = 0x54a9, D3_ABILITY2 = 0x54ab,                                   /* Kirby's and Gooey's: 0 none 1 burning 2 stone 3 ice 4 needle 5 broom 6 parasol 7 spark 8 cutter 9 heart */
    D3_GOOEY_IN = 0x5541, D3_FRIEND = 0x5557, D3_RIDES = 0x54a5,                /* FFFF nobody; friend 0..5; rides 1 */
    D3_CAM_X = 0x606f, D3_CAM_Y = 0x6073,                                        /* the place of the picture in the room; true while the objects are handled, in the flight before Zero it is used for the clouds too afterwards */
    D3_HELP = 0x59fd,      /* 0..16: grows when Kirby loses his health, makes his hits stronger, 1.00 to 1.40 times */
};
enum {                     /* objects: 64 slots, each table has 2 bytes a slot; slot 0 Kirby, 1 Gooey, 2 the friend, from 20 on what the room holds */
    O_LIFE = 0x0022,       /* below 8000h = lives */
    O_STATE = 0x06a2, O_TYPE = 0x0722, O_NUMBER = 0x07a2, O_HEALTH = 0x08a2, O_X = 0x1a22, O_Y = 0x1aa2, O_VX = 0x1d22, O_VY = 0x1da2,
    O_SEEN_X = 0x1922, O_SEEN_Y = 0x19a2,  /* where he is seen and hit */
};
enum { T_FRIEND = 2, T_ENEMY = 0x10, T_MIDBOSS = 0x11, T_BOSS = 0x12, T_SHOT = 0x14, T_MIDBOSS_PLACE = 0x1b };   /* number = which one in the high byte, which part in the low byte */
enum {                     /* places of the program */
    P_STAGE = 0xc100ee,    /* console: level and stage are read after this */
    P_ROOM = 0xc1010d,     /* console: the room is built after this (story sets it to 0 just before) */
    P_MAKE = 0xc70011,     /* SA-1: makes an object, X type, Y number */
    P_COPY_SPRITES = 0x0084fa, /* console: the sprite table goes to the picture unit */
    P_HURT = 0xc122b6,     /* SA-1: takes a hit from an object's health */
};
/* rooms: FF:0020 + 2*level -> + 2*stage -> + 4*room -> 24 bit place of the record. In the record: +03 music, +AA doors (10 bytes: room, tile x, tile y, x, y; ends FFFF), +A8 the way to the list of objects (8 bytes: x, y, type, number). Health: CB:41C0 + 2*number bosses, CB:4168 mid-bosses */
enum { D3I_OBJECT = 0x6d2 };      /* in the SA-1's 2 KB: the object that is being handled, times 2 */

/* ---- the module: the fights of Dream Land 3, modelled on dl2.h. Everything that changes is in struct Dl3 and in the View. Places are the original's own: points, x to the right, y down; View.cam_x, cam_y say which part of the room the picture shows */
enum { DL3_ROM_SIZE = 0x400000, DL3_PLAY_H = 224, DL3_MAXCELL = 128, DL3_MAXGROUP = 32, DL3_MAXPART = 24, DL3_START_MARK = 0x31334c44 };
#define DL3_ROM_SUM 0xe8ae346du
enum { DL3_WHISPY, DL3_ACRO, DL3_PONCON, DL3_ADO, DL3_DEDEDE, DL3_DARK, DL3_STITCH, DL3_YUKI, DL3_BLOCKY, DL3_JUMPER, DL3_BOBOO, DL3_HABOKI, DL3_BOSSES };
typedef struct Dl3Boss { const char *name; u8 mid, kind, level, stage, room; s16 x, y /* where Kirby comes in, 0 0 = the room's own place */; s16 points /* all his health together */; } Dl3Boss;
extern const Dl3Boss dl3_bosses[DL3_BOSSES];
enum { DL3_K_KIRBY = 1, DL3_K_GOOEY, DL3_K_FRIEND, DL3_K_BOSS, DL3_K_ENEMY, DL3_K_SHOT, DL3_K_FX, DL3_K_OTHER };
enum { DL3_F_INTRO, DL3_F_RUN, DL3_F_WON, DL3_F_WON_OVER, DL3_F_LOST, DL3_F_LOST_OVER };
enum { DL3_E_KIRBY_HURT = 1, DL3_E_BOSS_HURT = 2, DL3_E_PHASE = 4 /* his bar is filled anew: another form or the next painting */, DL3_E_INHALED = 8, DL3_E_STAR = 16 /* his mouth is empty again: spat */, DL3_E_SWALLOWED = 32 /* the last three only on ground from outside */ };
typedef struct Dl3Cell { s16 x, y /* in the picture */; u8 size /* 8 or 16 */, depth /* 0, 1 between far_ and back (Ado's canvas), 2 between back and mid, 3 between mid and front */, pal /* add to px for the colour */, group; u16 next; _Alignas(8) u8 px[256]; } Dl3Cell;      /* size*size points, 0 = nothing; the first cells lie in front */
typedef struct Dl3Group { u8 kind, slot /* the original's object, 255 = nobody's */, type; u8 ncell; u16 number, serial /* (slot, serial) = one object's life */; s16 x, y, vx, vy /* 1/256 */, health; s16 minx, miny, maxx, maxy; u16 first, last; u32 hash /* of what is seen, without its place */; } Dl3Group;
typedef struct Dl3Part { u8 slot; u16 number; s16 x, y, vx, vy, health; } Dl3Part;
typedef struct Dl3View {
  u32 frame, events; int fight; u8 dark, half /* the front picture is half to be seen through */, mid_used, front_used, far_used /* 1: some figure lies behind the back picture: back has holes then, and what lies behind them is far_; 0: back is whole and far_ is not filled */; s16 play_h /* lines of the stage; below them lies the bar, which is not here */, bg_x, bg_y /* the stage picture's own scroll */, cam_x, cam_y /* the place in the room of the picture's upper left corner: a figure at x, y is seen at x - cam_x, y - cam_y */;
  int ngroup, ncell; Dl3Group group[DL3_MAXGROUP]; Dl3Cell cell[DL3_MAXCELL];
  s16 kx, ky, kvx, kvy, health /* of 10 */, gooey, friend_, ability, bar /* 0..16 */, boss_health, boss_health_max; s16 ability2 /* Gooey's */; u8 kstate, gooey_in, rides, flying, kfacing /* 1 = to the left */, air /* he stands on nothing */;
  int nboss; Dl3Part boss[DL3_MAXPART]; int strange /* lines that used something the layers do not show */;
  u32 colour[256]; u32 far_[DL3_PLAY_H][256], back[DL3_PLAY_H][256], mid[DL3_PLAY_H][256], front[DL3_PLAY_H][256];      /* red green blue alpha */
} Dl3View;
typedef struct Dl3With { int ability, friend_ /* -1 nobody */, gooey /* 1 = beside Kirby, on the second pad; 2 = in a world he plays alone: all that is said of "him" there means Gooey */, ability2 /* Gooey's, beside Kirby */; } Dl3With;
/* ---- WORLD: the original's Kirby on ground from outside. It moves him (walk, slopes, jump, fly, inhale, spit, swallow, duck, swim, abilities, friends, hurt); what the ground is comes from the callback. No objects of its room, no doors, no music.
   Use: dl3_start_world, dl3_world_put, then dl3_step in each picture. In the View kx, ky, cam_x, cam_y and the figures' x, y are WORLD points then, y down (block number = point >> 4); his feet are 12 points below ky. The layers of the picture are not filled, only figures */
typedef struct Dl3Ground { u8 solid /* from all sides */, oneway /* 1 carries only from above, 2 the same and DOWN drops him through it */, ladder /* not used */, water; s8 top_l, top_r, bot_l, bot_r; /* heights in points from the block's lower edge, 0..16; a full block is 16,16,0,0 */ } Dl3Ground;
typedef void (*Dl3Solid)(void *user, s32 bx, s32 by, Dl3Ground *g);      /* *g comes zeroed */
/* ---- PLAYERS FROM OUTSIDE. Places as in the View: the original's points in the room. Health and strength in the original's units: Kirby has 10, a star or an ability's blow of his has 32, a boss 256 to 512 a form */
enum { DL3_MAXTOLD = 16, DL3_MAXBLOW = 16, DL3_MAXOPEN = 48 };
enum { DL3_T_MISSED, DL3_T_NOTHING, DL3_T_HURT, DL3_T_BEATEN };      /* what became of a blow: the one it was meant for did not ask within 3 pictures; it cannot be hurt just now or not by this; hurt; no health left */
typedef struct Dl3Player { s16 x, y /* the middle of his body */, hw, hh; s8 facing; u8 up, safe /* cannot be hurt just now */; s8 dy /* his body's middle lies so much lower than he himself: 3 for the original's Kirby, whose body is 5 by 5 in half size and whose feet are 12 lower */; } Dl3Player;
typedef struct Dl3Blow { u8 player, slot, element, done, age; s16 points; } Dl3Blow;
typedef struct Dl3Told { u8 player, slot, what; s16 points; } Dl3Told;
typedef struct Dl3Open { u8 slot, type; u16 number; s16 x, y, hw, hh; u16 touch, by_star, by_body, weak; } Dl3Open;      /* what can touch or be hit in this picture, with its box; touch & 4011h: does not hurt */
enum { DL3_MAXOFFER = 8, DL3_MAXWISH = DL3_MAXOFFER + 2, DL3_MAXSTRIKE = 16 };
typedef struct Dl3 {
  int me; u16 pad2; /* the second pad: Gooey */
  SNES n; u8 wc[0x2000], ws[0x2000]; int ok, fight, boss, begin, ability, friend_, gooey, ability2, kind_was, room, end_for; u32 frame;
  u8 list_slot[128], made[128], owner[128]; int list_now; u8 life[64]; u16 serial[64];
  int split, strange, recolour; u8 map1, bright, mid_line[DL3_PLAY_H], front_line[DL3_PLAY_H]; u16 cg[256]; s16 play_was; u8 shown[0x5a00]; u32 aread; int aphase;
  int world, asks, breath, give, give_quiet, offx, offy /* from the places in 'shown' to the outside's */, window, put_due, pw, ph, px0, py0, shx, shy; u32 wevents; s32 ptx, pty; int ftodue; s32 ftox, ftoy; u8 cb[0x10000] /* the original's shapes of blocks with some more */; int ww, wh, make_on /* what is just made: number of the wish + 1 */; u16 kept[7]; struct { u8 due; s16 slot /* -1 none could be made */, type, x, y; u16 number; } make[DL3_MAXWISH]; struct Dl3Offer { int id, ability; s32 x, y, sx, sy; s16 hw, hh, slot; u8 used, seen, state, told; } of[DL3_MAXOFFER]; int hurt, hurt_right, hurt_now, hurt_slot, nstrike; struct { u8 slot; u16 record; } strike[DL3_MAXSTRIKE] /* what the original has put on its list of blows in this step (C1:27D3) */; s32 orgx, orgy; Dl3Solid solid; void *suser;
  s16 cam_made[2], cam[2]; int nplayer, nblow, ntold, npain, nopen, now, struck, who, tried, hp_was; u8 rest[4], take[64], hold[64]; int takes, hearts, calling; u16 keep[5]; u8 heart_rest[4], heart_in[4], heart_due[4], heart_of[20]; Dl3Player pl[4]; Dl3Blow cur, blow[DL3_MAXBLOW]; Dl3Told told[DL3_MAXTOLD] /* the blows of this picture */, pain[DL3_MAXTOLD] /* who was hurt, by which object, how much; what = element */; Dl3Open open[DL3_MAXOPEN];
} Dl3;
enum { DL3_END_MOST = 900 };      /* a beaten mid boss has so many pictures at most for his end, so that nothing can hang */
int dl3_is_rom(const u8 *rom, u32 size);
/* once, on the player's PC, when the mod is made: from power on to where a stage is about to begin (1.5 s); dl3_pack writes that state into a file, from which each fight begins */
int dl3_prepare(Dl3 *d, const u8 *rom, u32 size); u32 dl3_pack(const Dl3 *d, u8 *to, u32 max);
int dl3_start_boss(Dl3 *d, const u8 *rom, u32 size, const u8 *start, u32 start_size, int boss, const Dl3With *with);      /* rom must stay in memory; with may be 0 */
int dl3_start_world(Dl3 *d, const u8 *rom, u32 size, const u8 *start, u32 start_size, const Dl3With *with, Dl3Solid f, void *user);
int dl3_world_put(Dl3 *d, int x0, int y0, int w, int h, s32 x, s32 feet);      /* the room: its first block, how many; his middle and his feet, in points. Any size */
void dl3_world_shift(Dl3 *d, s32 x, s32 y);       /* points, y down: he is somewhere else and goes on with what he does */
int dl3_world_hurt(Dl3 *d, int points, int from_right);      /* by the original's own way, in the next steps; 0 = he cannot be hurt just now */
int dl3_world_give(Dl3 *d, int ability, int quiet);   /* 0 none, 1..8: as soon as he stands or walks with an empty mouth. Not quiet = with the sound of swallowing it */
void dl3_world_again(Dl3 *d, const Dl3 *fresh);  /* a new room or life: all from the beginning; fresh = a copy of the struct made right after dl3_start_world. Ability stays */
void dl3_world_gooey(Dl3 *d, int health);      /* Gooey beside Kirby, 1 to 8 */
int dl3_world_health_full(const Dl3 *d);      /* 10, Gooey 8 */
void dl3_world_health(Dl3 *d, int n);             /* 0..10 */
/* a thing he may inhale: id = yours (not 0), its middle and half size; ability = what it gives when swallowed (0 none, 1 burning .. 8 cutter). 0 not caught, 1 being drawn in (dl3_world_pull says where it is), 2 in his mouth, -1 no room. Offer it before every step, also once caught; stop after 2 */
int dl3_world_offer(Dl3 *d, int id, s32 x, s32 y, int hw, int hh, int ability); int dl3_world_pull(const Dl3 *d, int id, s32 *x, s32 *y);
int dl3_world_friend(Dl3 *d, int f, s32 x, s32 feet);      /* friend 0..5 (Rick, Kine, Coo, Nago, ChuChu, Pitch) stands there and waits */
int dl3_world_waits(const Dl3 *d, s32 *x, s32 *y); void dl3_world_friend_to(Dl3 *d, s32 x, s32 feet);      /* the one on whom nobody rides: slot or 0, his middle; puts him somewhere */
int dl3_at_rest(const Dl3 *d); int dl3_world_rides(const Dl3 *d);                /* the friend he rides on, or -1 */
int dl3_world_guard(const Dl3 *d);                /* a touch does nothing to him now: he blinks, is in a move that protects him, or is being carried */
int dl3_world_breath(const Dl3 *d);               /* he breathed in, in the last step */
int dl3_world_at_door(const Dl3 *d);              /* his state in the last step is one in which UP takes a door */
int dl3_world_full(const Dl3 *d);                 /* his mouth is full */
/* what of his can strike in this picture, as the original's own list says it: his shots, and his body while an ability makes it a weapon. Places are world points. When one has hit, dl3_world_struck: it ends as in the original, if it is one that ends */
typedef struct Dl3Strike { u8 slot, element /* low half of the original's word */, kind /* high half */; u16 record, serial; s16 x, y, hw, hh, points; } Dl3Strike;
int dl3_world_strikes(const Dl3 *d, Dl3Strike *s, int max); void dl3_world_struck(Dl3 *d, int slot);
int dl3_step(Dl3 *d, u16 buttons, Dl3View *v);      /* one picture; returns v->fight. The View must be the same one each time (what did not change is not cleared again) */
int dl3_outside(Dl3 *d, int count, const Dl3Player *p);      /* before each step: who is where; 0 = the original's Kirby again. The bosses see the first who is up */
int dl3_blow(Dl3 *d, int player, int slot /* 0 = the boss's first part that asks */, int points, int element /* 0 star, 1 burning .. 8 cutter, 9 heart */); int dl3_heart(Dl3 *d, int player) /* he presses the button in the last fights, where all fly: 1 = a heart comes in 9 pictures; again after 22 */; int dl3_can_take(const Dl3 *d, int slot) /* the original lets its Kirby inhale it just now */; int dl3_take(Dl3 *d, int slot);      /* it disappears: inhaled, caught. Also Pon & Con's small ones, never a boss */
int dl3_put(Dl3 *d, int slot, int x, int y);      /* while a player's breath has it: the middle of its box is there in the next step, and it hurts nobody */
enum { DL3_G_OPEN, DL3_G_SOLID, DL3_G_SHELF /* carries from above only */, DL3_G_SLOPE, DL3_G_CEILING, DL3_G_KIND = 7, DL3_G_SPECIAL = 8 /* ice, a moving floor */, DL3_G_WATER = 16 };
int dl3_ground(const Dl3 *d, int bx, int by);      /* what block bx, by (16 points each) of the room is: DL3_G_...; for slopes the original's own number of the shape in the high byte (2 to 7: floor, 8, 9: ceiling) */
int dl3_height(const Dl3 *d, int x, int y);        /* how high the ground is in this column of its block, 0 to 16 points from the block's lower edge */
int dl3_audio(Dl3 *d, s16 *out, int max);           /* 48000 a second, left and right: about 800 for each step */
#endif
