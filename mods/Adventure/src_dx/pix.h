/* pix.h - pixel pictures as solid things in Kirby's Return to Dream Land Deluxe's 3D scene, and a camera without perspective.

   Once, in kirby_mod_main:   pix_start(api);  pix_frame = my_function;
   my_function(c) is then called once per game frame while a player is in a room, after the game has moved everything and set its camera:

       pix_begin(c);
       pix_draw(...);      any number of times, one id per thing (Kirby 0, an apple 1, ...); an id not drawn this frame is not there
       pix_level(...);     the background, if wanted
       pix_ortho(...);     takes effect from the next frame on
       pix_end(c);

   Colours are 0xRRGGBB. Pixels are bytes: 0 = nothing there, n = colour n of the palette given.
   Places are the game's: x to the right, y up, z towards the camera, one block = 1. A pixel of size 1/16 makes 16 pixels one block. */
/* For trying things out, environment variables overrule the calls (one digit): PIX_LOOK 0 sprite, 1 extruded, 2 voxel; PIX_LIT 0, 1; PIX_ORTHO 1 or 2 = the kind used where a call asks for one. */
#ifndef PIX_H
#define PIX_H
#include "dx.h"

typedef struct { f32 x, y, z; } PixV3;
enum { PIX_LOOK_SPRITE, PIX_LOOK_EXTRUDED, PIX_LOOK_VOXEL };

typedef struct {
    const u8 *px; int w, h;            /* the picture, top row first; at most 264 x 184, and at most as many faces as a carrier has room for (see pix_stats) */
    const u32 *pal; int ncol;          /* pal[n] = colour of pixel value n (pal[0] is not used) */
    u64 hash;                          /* anything that changes with picture or palette; 0 = pix_draw works it out itself */
    PixV3 at;                          /* the middle of the bottom edge */
    f32 scale;                         /* size of one pixel */
    f32 turn;                          /* radians about the upright axis, 0 = towards the camera; ignored by sprites, which always face it */
    int look;                          /* PIX_LOOK_... */
    f32 thick;                         /* extruded: depth of the slab in pixels, 0 = 4 */
    int lit;                           /* 0 = the palette's colours are what is seen (sides of slabs and voxels a little darker); 1 = lit and shadowed by the room like any solid thing */
    f32 front;                         /* blocks nearer to the camera, made smaller to match: same place and size on screen, but in front of what stands close to him. A flat picture has no belly: about .5 to 1 for a figure in a 3D room, 0 in the 2D level */
} PixThing;

typedef struct {
    const u8 *px;                      /* cols*8 x rows*8 pixels, top row first (at most 256 x 176) */
    const u8 *up;                      /* cols x rows: how many pixels a cell stands out towards the camera (0 = lies on the wall) */
    int cols, rows;
    const u32 *pal; int ncol; int sky; /* pixels of colour number `sky` and above always stay on the wall; -1 = no such colour */
    PixV3 at; f32 scale; int look;     /* at = top left corner of the wall */
    int lit;
} PixLevel;

extern void (*pix_frame)(Ctx *c);
extern u64 pix_hero_shown;             /* set 1 to leave the game's own Kirby (player 1, with hats and weapons) out of the picture */
#define pix_hide_kirby(on) (pix_hero_shown = !(on))

static void pix_start(const KirbyModApi *a);
static void pix_begin(Ctx *c);
static void pix_draw(int id, const PixThing *t);       /* id 0..63 */
static void pix_level(const PixLevel *l);
static void pix_end(Ctx *c);
/* one colour behind everything, at depth z (say -20). Needed with pix_hide_stage: where the game draws nothing at all, old picture memory shows */
static void pix_backdrop(u32 colour, f32 z);

/* 0 the game's camera; 1 no perspective at all; 2 a very long lens from very far away, for comparison only (flat colours come out lighter, the line around Kirby is lost).
   While it is not 0 the bloom and the ambient occlusion are off, so that flat pictures have exactly their colours.
   height = how much is seen from top to bottom, in blocks; 0 = as much as the game's camera shows at the depth `z` */
static void pix_ortho(int mode, f32 height, f32 z);

/* the game's camera looks straight ahead at x, y (the middle of the picture), and the game keeps its players inside it. Only together with pix_ortho 1 or 2 */
static void pix_view(int on, f32 x, f32 y);

/* ---- the room (made for the Arena's Whispy, room 401). All of these can be switched at any time; a new room starts with the ground as the game has it, the switches stay */
static void pix_hide_stage(int on);                    /* scenery, land, background */
static void pix_hide_boss(int on);                     /* Deluxe's Whispy is not drawn (he is still there) */
static void pix_boss_still(int on);                    /* he starts no attack and calls no enemies */
static void pix_boss_put(int on, PixV3 at);            /* where his body is for touches and blows: far away = Kirby can walk through his place */
/* the ground for the game's Kirby. begin takes everything solid out of the room (0 = not possible now, ask again next frame), then every box is solid; corners are rounded to whole blocks. Once is enough, not every frame */
static int pix_solid_begin(void); static void pix_solid(f32 x0, f32 y0, f32 x1, f32 y1); static void pix_solid_off(void);
/* the same, but one can jump up through it and drop through it with Down (shape 39 of Deluxe's own) */
static void pix_shelf(f32 x0, f32 y0, f32 x1, f32 y1);

/* player 1 (the game's Kirby) */
static u64 pix_hero(void);                             /* 0 = none */
static PixV3 pix_hero_at(void); static int pix_hero_right(void);
static void pix_hero_put(PixV3 at);                    /* moves him (speed is set to 0) */

/* the place in the scene of pixel x, y of a 160 x 144 picture whose top left corner is `at` */
static PixV3 pix_place(PixV3 at, f32 scale, f32 x, f32 y);
/* the place on the screen (0..1 from the left, 0..1 from the top) of a place in the scene, with the camera of this frame */
static int pix_screen(PixV3 p, f32 *x, f32 *y);
typedef struct { int frames, built, quads, shown, lost; f32 ms, ms_max; } PixStats; static PixStats pix_stats;      /* built = pictures turned into faces since the start; lost = faces without room */
#endif
