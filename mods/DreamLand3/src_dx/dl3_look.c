/* dl3_look.c - the View of src/dl3.c made ready for pix.c and pix_sheets.c: which layers, figures and colours, and how deep each stands. No calls of the game, so tools/testlook.c can hold it against the console's own picture.
   A front picture that is half to be seen through (water, mist) is not made of half-transparent things, which the game's lighting would spoil: it is reckoned into every layer and every figure behind it, point by point, as the console does. */
#define LK_H 168
#define LK_MAXW 264
#define LK_MAXH 184
typedef struct { const u32 (*px)[256]; int depth; } LkLayer;
static u32 lk_pic[3][LK_H][256]; static struct { int things, lost, short_ /* mixed colours that found no place */, pairs; } lk_stats;
static u32 lk_half(u32 a, u32 b) { return (((a ^ b) & 0xfefefeu) >> 1) + (a & b & 0xffffffu) | 0xff000000u; }
static int lk_h(const Dl3View *v) { return v->play_h < LK_H ? v->play_h : LK_H; }
/* the layers from behind to in front: 0 far, 1 back, 2 mid, 3 front (only what hides what is behind it) */
static int lk_layers(const Dl3View *v, const u32 (*to[4])[256]) {
    const u32 (*from[3])[256] = {v->far_, v->back, v->mid}; int used[3] = {v->far_used, 1, v->mid_used}, h = lk_h(v), on = 0, whole = 0; for (int l = 0; l < 4; l++) to[l] = 0;
    for (int l = 0; l < 3; l++) { if (!used[l]) continue; on |= 1 << l; to[l] = from[l]; if (!v->half || !v->front_used) continue; for (int y = 0; y < h; y++) { const u32 *a = from[l][y], *f = v->front[y]; u32 *o = lk_pic[l][y]; for (int x = 0; x < 256; x++) o[x] = a[x] >> 24 && f[x] >> 24 == 0x80 ? lk_half(a[x], f[x]) : a[x]; } to[l] = lk_pic[l]; }
    if (v->front_used) { if (!v->half) whole = 1; if (whole) on |= 8, to[3] = v->front; }
    return on; }
/* the figures that are drawn: a group of the View, or, where parts of it stand behind a layer and parts before it (Ado at the canvas), each depth of it for itself */
#define LK_MAX 48
typedef struct { u8 group, depth, again /* 1: not the group's first */; } LkFig;
static int lk_list(const Dl3View *v, LkFig *to) { int n = 0; for (int g = 0; g < v->ngroup; g++) { int got = 0, first = 1; const Dl3Group *q = &v->group[g]; for (int k = 0, i = q->first; k < q->ncell && i < v->ncell; k++, i = v->cell[i].next) { int z = v->cell[i].depth & 3; if (got >> z & 1 || n == LK_MAX) continue; got |= 1 << z; to[n++] = (LkFig){(u8)g, (u8)z, (u8)!first}; first = 0; } } return n; }
/* one figure as a picture of its own: bytes, 0 = nothing, with its palette (0xRRGGBB). -> 0 nothing to be seen */
static int lk_thing(const Dl3View *v, LkFig e, int *left, int *top, u8 *b, int *w, int *h, u32 *pal, int *ncol) {
    const Dl3Group *q = &v->group[e.group]; int x0 = 9999, x1 = -9999, y0 = 9999, y1 = -9999, n = 0; static u16 ord[DL3_MAXCELL]; if (!q->ncell) return 0;
    for (int i = q->first, k = 0; k < q->ncell && i < v->ncell; k++, i = v->cell[i].next) { const Dl3Cell *c = &v->cell[i]; if ((c->depth & 3) != e.depth) continue; ord[n++] = (u16)i; if (c->x < x0) x0 = c->x; if (c->y < y0) y0 = c->y; if (c->x + c->size > x1) x1 = c->x + c->size; if (c->y + c->size > y1) y1 = c->y + c->size; }
    *w = x1 - x0; *h = y1 - y0; *left = x0; *top = y0; if (!n || *w > LK_MAXW || *h > LK_MAXH) { lk_stats.lost += n > 0; return 0; } m_set(b, 0, *w * *h); int any = 0, ph = lk_h(v), half = v->half && v->front_used;
    for (int i = 0; i < 256; i++) { u32 c = v->colour[i]; pal[i] = (c & 255) << 16 | (c & 0xff00) | (c >> 16 & 255); } *ncol = 256;
    static u32 key[1024]; static u8 val[1024]; int next = 1; if (half) for (int i = 0; i < 1024; i++) key[i] = 0;
    for (int k = n; k-- > 0;) { const Dl3Cell *c = &v->cell[ord[k]]; for (int r = 0; r < c->size; r++) { u8 *o = b + (c->y - y0 + r) * *w + c->x - x0; const u8 *p = c->px + r * c->size; int Y = c->y + r; const u32 *f = half && Y >= 0 && Y < ph ? v->front[Y] : 0;
        for (int i = 0; i < c->size; i++) { if (!p[i]) continue; any = 1; int m = c->pal + p[i], X = c->x + i; o[i] = (u8)m; if (!f || X < 0 || X > 255 || f[X] >> 24 != 0x80) continue;
            u32 z = lk_half(v->colour[m], f[X]) & 0xf8fcf8u, s = (z * 2654435761u) >> 22; z |= 1u << 24; while (key[s] && key[s] != z) s = (s + 1) & 1023;      /* the mixed colour gets one of the 127 places that no figure's colour uses */
            if (!key[s]) { if (next > 127) { lk_stats.short_++; continue; } key[s] = z; val[s] = (u8)next; pal[next++] = (z & 255) << 16 | (z & 0xff00) | (z >> 16 & 255); lk_stats.pairs++; } o[i] = val[s]; } } }
    lk_stats.things++; return any; }
/* how deep everything stands, in blocks towards the camera; Deluxe's Kirby stands at 0. Layers in layer[4], figures in thing[]. thick = half of what a figure stands out, by figure. -> the front-most place in use */
static f32 lk_places(const Dl3View *v, int on, const LkFig *fig, int nfig, const f32 *thick, f32 *layer, f32 *thing) {
    int kirby = v->flying ? 3 : 2; f32 z = -.6f, up = .6f; for (int d = kirby; d >= 0; d--) { for (int g = 0; g < nfig; g++) if (fig[g].depth == d) { z -= thick[g]; thing[g] = z; z -= thick[g]; } int l = d == 3 ? 2 : d == 2 ? 1 : d == 1 ? -1 : 0; if (l >= 0 && on >> l & 1) { z -= .1f; layer[l] = z; z -= .1f; } }
    for (int d = kirby + 1; d < 5; d++) { int l = d == 3 ? 2 : 3; if (on >> l & 1) { up += .1f; layer[l] = up; up += .1f; } if (d < 4) for (int g = nfig; g-- > 0;) if (fig[g].depth == d) { up += thick[g]; thing[g] = up; up += thick[g]; } } return up; }
