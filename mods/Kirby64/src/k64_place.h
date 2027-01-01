/* k64_place.h - Deluxe's flat world laid over the original's room. Deluxe's players move in the plane of the original's picture, so many of its points to a block; where they are in the room comes from the original's own answers about
   its path (K64View.place), and where the picture lies in Deluxe's world moves with the original's camera, so that whoever stands still on a place of the room stays on it: he moves by exactly as much as the place itself does on the
   picture. Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef K64_PLACE_H
#define K64_PLACE_H
#include "k64.h"
#define KP_UNITS 31.f      /* so many of the original's units are a block: its Kirby is as large as Deluxe's then */
typedef struct { f32 cx, cy /* the middle of the picture (160, 96) in Deluxe's world */, per /* points of the picture to a block */; f32 level, level_y /* the room's ground: its height there, and the whole block's edge that it is laid on here (Deluxe's own ground knows only whole blocks) */; } KpMap;
typedef struct { int ok; f64 along; f32 x, z, up /* height in the room */; f32 unit; } KpRoom;
static f32 kp_x(const KpMap *m, f32 sx) { return m->cx + (sx - 160) / m->per; } static f32 kp_y(const KpMap *m, f32 sy) { return m->cy - (sy - 96) / m->per; }
static f32 kp_sx(const KpMap *m, f32 x) { return 160 + (x - m->cx) * m->per; } static f32 kp_sy(const KpMap *m, f32 y) { return 96 - (y - m->cy) * m->per; }
static f32 kp_mix(f32 a, f32 b, f32 t) { return a + (b - a) * t; }
/* the two places between which a column of the picture lies; past the end of the path its last place (t = 0 or 1), *out then says by how many points. -1: there is no path */
static int kp_between(const K64View *v, f32 sx, f32 *t, f32 *out) {
    int first = -1, last = -1; *out = 0; for (int i = 0; i + 1 < K64_PLACES; i++) { const K64Place *a = &v->place[i], *b = a + 1; if (!a->path || !b->path || !(b->sx - a->sx > .01f)) continue; if (first < 0) first = i; last = i; if (sx >= a->sx && sx <= b->sx) { *t = (sx - a->sx) / (b->sx - a->sx); return i; } }
    if (first < 0) return -1; if (sx < v->place[first].sx) { *t = 0; *out = sx - v->place[first].sx; return first; } *t = 1; *out = sx - v->place[last + 1].sx; return last; }
/* a point of Deluxe's world -> the room. up is measured from the path's ground at that column */
static KpRoom kp_room(const KpMap *m, const K64View *v, f32 x, f32 y) {
    KpRoom r = {0}; f32 t, o; int i = kp_between(v, kp_sx(m, x), &t, &o); if (i < 0) return r; const K64Place *a = &v->place[i], *b = a + 1; r.ok = 1; r.unit = kp_mix(a->unit, b->unit, t); r.along = v->along + (f64)kp_mix(a->along, b->along, t); r.x = kp_mix(a->x, b->x, t); r.z = kp_mix(a->z, b->z, t);
    r.up = kp_mix(a->y, b->y, t) + (kp_mix(a->sy, b->sy, t) - kp_sy(m, y)) / r.unit; return r; }
/* a place of the room -> the picture. 0: it is not among the places this view knows */
static int kp_seen(const K64View *v, f64 along, f32 up, f32 *sx, f32 *sy) {
    f32 d = (f32)(along - v->along); for (int i = 0; i + 1 < K64_PLACES; i++) { const K64Place *a = &v->place[i], *b = a + 1; if (!a->path || !b->path || d < a->along || d > b->along) continue; f32 t = (d - a->along) / (b->along - a->along), u = kp_mix(a->unit, b->unit, t); *sx = kp_mix(a->sx, b->sx, t); *sy = kp_mix(a->sy, b->sy, t) - (up - kp_mix(a->y, b->y, t)) * u; return 1; } return 0; }
/* the picture's height: the room's ground, where `along` is, lies on the block's edge */
static void kp_lay(KpMap *m, const K64View *v, f64 along) { f32 x, y; if (v->flying) { m->cy = m->level_y + (182 - 96) / m->per; return; } /* no ground: the picture's lower edge, and the picture stands still */ if (kp_seen(v, along, m->level, &x, &y)) m->cy = m->level_y + (y - 96) / m->per; }
/* the first picture: everything is laid so that the original's Kirby stands at x, and the ground under him at the block's edge y */
static void kp_first(KpMap *m, const K64View *v, f32 x, f32 y) { m->per = v->unit * KP_UNITS; if (m->per < 6) m->per = 6; m->cx = x - (v->ksx - 160) / m->per; m->level = v->place[K64_SIDE].y; m->level_y = y; m->cy = y + (v->ksy - 96) / m->per; kp_lay(m, v, v->along); }
/* a new picture after `was`: the map follows the camera, so that the place `keep` of the room stays in its column of Deluxe's world, and the ground there at its height */
static void kp_next(KpMap *m, const K64View *was, const K64View *v, const KpRoom *keep) { f32 x0, y0, x1, y1; if (v->flying || !keep->ok || !kp_seen(was, keep->along, m->level, &x0, &y0) || !kp_seen(v, keep->along, m->level, &x1, &y1)) { kp_lay(m, v, v->along); return; } m->cx += (x0 - x1) / m->per; kp_lay(m, v, keep->along); }
/* the ground of one column of blocks: 0 there is none, 1 its upper edge is at the whole block *y; *off = how far that is from where it really is */
static int kp_column(const KpMap *m, const K64View *v, f32 x, int *y, f32 *off) { f32 t, o; int i = kp_between(v, kp_sx(m, x), &t, &o); if (i < 0 || o > 1 || o < -1 || !v->place[t < .5f ? i : i + 1].ground) return 0; f32 g = kp_y(m, kp_mix(v->place[i].sy, v->place[i + 1].sy, t)); *y = (int)(g + 100.5f) - 100; *off = g - (f32)*y; return 1; }
/* all floors of one column of blocks, from above to below: -> how many; y = the upper edge, deep = so many blocks to its underside (0: not known), through = one can jump up through it */
typedef struct { f32 y, deep; int through; } KpFloor;
static int kp_floors(const KpMap *m, const K64View *v, f32 x, KpFloor *f) {
    f32 t, o; int i = kp_between(v, kp_sx(m, x), &t, &o); if (i < 0 || o > 1 || o < -1) return 0; const K64Place *a = &v->place[t < .5f ? i : i + 1], *b = &v->place[t < .5f ? i + 1 : i]; f32 far = t < .5f ? t : 1 - t; int n = 0;
    for (int j = 0; j < a->floors && j < K64_FLOORS; j++) { f32 sy = a->level[j].sy; for (int q = 0; q < b->floors && q < K64_FLOORS; q++) { f32 d = b->level[q].y - a->level[j].y; if (d < 30 && d > -30 && b->level[q].through == a->level[j].through) { sy = kp_mix(sy, b->level[q].sy, far); break; } } f[n++] = (KpFloor){kp_y(m, sy), a->level[j].deep * a->unit / m->per, a->level[j].through}; } return n; }
/* how far someone who was at a place of the room has to be moved in Deluxe's world to be at it still */
static int kp_carry(const KpMap *before, const K64View *was, const KpMap *m, const K64View *v, const KpRoom *r, f32 *dx, f32 *dy) { f32 x0, y0, x1, y1; *dx = *dy = 0; if (!r->ok || !kp_seen(was, r->along, r->up, &x0, &y0) || !kp_seen(v, r->along, r->up, &x1, &y1)) return 0; *dx = kp_x(m, x1) - kp_x(before, x0); *dy = kp_y(m, y1) - kp_y(before, y0); return 1; }
#endif
