/* pix_mesh.h - pixel pictures to quads. Plain C, no C runtime, no game in it: tested outside the game by tools/dx_meshtest.py.

   A picture is w x h bytes, 0 = nothing there, 1..255 = colour number. Units are pixels: x to the right, y up, z towards the viewer.
   Every pixel stands for a column of cubes from -back to +front. Faces of one colour that lie in one plane are joined (greedy). */
#ifndef PIX_MESH_H
#define PIX_MESH_H
#include <stdint.h>
#include <xmmintrin.h>
typedef struct { uint16_t p[4]; uint32_t n; int8_t t[4], b[4]; uint16_t uv[2]; } PixVert;      /* 24 bytes, as tools/dx_carrier.py lays it out */
typedef struct { PixVert *v; int n, cap, lost; } PixMesh;                                          /* n = quads (4 vertices each); lost = quads that found no room */
enum { PIX_SPRITE, PIX_EXTRUDED, PIX_VOXEL };
#ifndef PIX_MAXW
#define PIX_MAXW 264      /* a level of 256 x 176 and room at its edge */
#define PIX_MAXH 184
#endif

static float pm_sqrt(float v) { return v <= 0 ? 0 : _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(v))); }
/* half float of k/2, |k| < 2048 */
static uint16_t pm_half(int k) {
    int s = k < 0, e = 24; unsigned m = (unsigned)(s ? -k : k); if (!m) return 0;
    while (m < 1024) m <<= 1, e--;                            /* m * 2^(e-25) with the top bit at 1024; k/2 */
    return (uint16_t)(s << 15 | e << 10 | (m & 1023));
}
static const struct { uint32_t n; int8_t t[4], b[4]; } PM_SIDE[6] = {      /* front, back, right, left, up, down */
    {0x1ffu << 20, {127, 0, 0, 127}, {0, 127, 0, 127}}, {0x201u << 20, {-127, 0, 0, 127}, {0, 127, 0, 127}}, {0x1ffu, {0, 0, -127, 127}, {0, 127, 0, 127}},
    {0x201u, {0, 0, 127, 127}, {0, 127, 0, 127}}, {0x1ffu << 10, {127, 0, 0, 127}, {0, 0, -127, 127}}, {0x201u << 10, {127, 0, 0, 127}, {0, 0, 127, 127}}};
/* one face; the corners run against the clock as seen from outside. Places in half pixels */
static void pm_quad(PixMesh *m, int side, uint16_t col, const int c[4][3]) {
    if (m->n >= m->cap) { m->lost++; return; } PixVert *v = m->v + 4 * m->n++; uint16_t u = (uint16_t)((col >> 8) * 256 + 128), w = (uint16_t)((col & 255) * 256 + 128);
    for (int i = 0; i < 4; i++) { PixVert q; for (int k = 0; k < 3; k++) q.p[k] = pm_half(c[i][k]); q.p[3] = 0x3c00; q.n = PM_SIDE[side].n; for (int k = 0; k < 4; k++) q.t[k] = PM_SIDE[side].t[k], q.b[k] = PM_SIDE[side].b[k]; q.uv[0] = u; q.uv[1] = w; v[i] = q; }
}
/* what is built: colour number and how far each pixel stands out to the front and the back, in half pixels */
typedef struct { const uint8_t *c; const int16_t *f, *b; int w, h; } PixField;      /* the front always has the picture's own colours: a figure is as deep as a ball, but not shaded like one */
/* the colours: pal[d][n] = colour n made darker by step d (pix_shades). Light comes from the upper left in front: what faces the viewer keeps its colour */
#define PIX_DIMS 12
typedef uint16_t PixPal[PIX_DIMS][256];
static const uint8_t PM_DIM[6] = {0, 0, 5, 3, 1, 7};
static int pm_solid(const PixField *s, int x, int y) { return x >= 0 && y >= 0 && x < s->w && y < s->h && s->c[y * s->w + x]; }
/* the walls of pixel (x, y) that its neighbour (nx, ny) leaves open: at most one towards the front and one towards the back; -> number of [z0, z1] */
static int pm_walls(const PixField *s, int x, int y, int nx, int ny, int z[2][2]) {
    int i = y * s->w + x, lo = -s->b[i], hi = s->f[i], n = 0; if (!pm_solid(s, x, y) || hi <= lo) return 0;
    if (!pm_solid(s, nx, ny)) { z[0][0] = lo; z[0][1] = hi; return 1; }
    int j = ny * s->w + nx, a = -s->b[j], b = s->f[j]; if (b < hi) { z[n][0] = b > lo ? b : lo; z[n][1] = hi; n++; } if (a > lo) { z[n][0] = lo; z[n][1] = a < hi ? a : hi; n++; } return n;
}
/* the part [x0, x1) x [y0, y1) of a field; ox, oy (half pixels) = where the field's top left corner lies in the model; backs: also the faces to the back */
static void pm_build(PixMesh *m, const PixField *s, const PixPal pal, int x0, int y0, int x1, int y1, int ox, int oy, int backs) {
    static uint8_t done[PIX_MAXH][PIX_MAXW];
    for (int side = 0; side <= (backs != 0); side++) {
        const int16_t *d = side ? s->b : s->f; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) done[y - y0][x - x0] = 0;
        for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
            int i = y * s->w + x, c = s->c[i], z = d[i]; if (!c || done[y - y0][x - x0]) continue; int w = 1, h = 1;
#define PM_SAME(X, Y) (s->c[(Y) * s->w + (X)] == c && d[(Y) * s->w + (X)] == z && !done[(Y) - y0][(X) - x0])
            while (x + w < x1 && PM_SAME(x + w, y)) w++;
            for (; y + h < y1; h++) { int k = 0; while (k < w && PM_SAME(x + k, y + h)) k++; if (k < w) break; }
#undef PM_SAME
            for (int b = 0; b < h; b++) for (int a = 0; a < w; a++) done[y - y0 + b][x - x0 + a] = 1;
            int l = ox + 2 * x, r = l + 2 * w, t = oy - 2 * y, u = t - 2 * h, zz = side ? -z : z;
            if (!side) pm_quad(m, 0, pal[0][c], (const int[4][3]){{l, u, zz}, {r, u, zz}, {r, t, zz}, {l, t, zz}}); else pm_quad(m, 1, pal[0][c], (const int[4][3]){{r, u, zz}, {l, u, zz}, {l, t, zz}, {r, t, zz}});
        }
    }
    /* walls: along a column for left and right, along a row for up and down; runs of the same colour and height are one face */
    for (int side = 2; side < 6; side++) {
        int up = side >= 4, dx = side == 2 ? 1 : side == 3 ? -1 : 0, dy = side == 4 ? -1 : side == 5 ? 1 : 0;
        for (int a = up ? y0 : x0; a < (up ? y1 : x1); a++) {
            struct { int on, from, c, z[2]; } run[2] = {{0}, {0}};
            for (int p = up ? x0 : y0, e = up ? x1 : y1; p <= e; p++) {
                int x = up ? p : a, y = up ? a : p, z[2][2], c = 0, n = 0; if (p < e && (c = s->c[y * s->w + x])) n = pm_walls(s, x, y, x + dx, y + dy, z);
                for (int k = 0; k < 2; k++) {
                    if (run[k].on && !(k < n && run[k].c == c && run[k].z[0] == z[k][0] && run[k].z[1] == z[k][1])) {
                        int f = run[k].from, lo = run[k].z[0], hi = run[k].z[1]; run[k].on = 0;
                        if (up) { int l = ox + 2 * f, r = ox + 2 * p, t = oy - 2 * (a + (side == 5)); if (side == 4) pm_quad(m, 4, pal[PM_DIM[4]][run[k].c], (const int[4][3]){{l, t, hi}, {r, t, hi}, {r, t, lo}, {l, t, lo}}); else pm_quad(m, 5, pal[PM_DIM[5]][run[k].c], (const int[4][3]){{l, t, lo}, {r, t, lo}, {r, t, hi}, {l, t, hi}}); }
                        else { int t = oy - 2 * f, u = oy - 2 * p, q = ox + 2 * (a + (side == 2)); if (side == 2) pm_quad(m, 2, pal[PM_DIM[2]][run[k].c], (const int[4][3]){{q, u, hi}, {q, u, lo}, {q, t, lo}, {q, t, hi}}); else pm_quad(m, 3, pal[PM_DIM[3]][run[k].c], (const int[4][3]){{q, u, lo}, {q, u, hi}, {q, t, hi}, {q, t, lo}}); }
                    }
                    if (!run[k].on && k < n) { run[k].on = 1; run[k].from = p; run[k].c = c; run[k].z[0] = z[k][0]; run[k].z[1] = z[k][1]; }
                }
            }
        }
    }
}
/* squared distance from the middle of every pixel to the middle of the nearest empty one (outside the picture counts as empty) */
static void pm_distance(const uint8_t *c, int w, int h, int *d2) {
    static int col[PIX_MAXH][PIX_MAXW];
    for (int x = 0; x < w; x++) { int n = 0; for (int y = 0; y < h; y++) { n = c[y * w + x] ? n + 1 : 0; col[y][x] = n; } n = 0; for (int y = h - 1; y >= 0; y--) { n = c[y * w + x] ? n + 1 : 0; if (n < col[y][x]) col[y][x] = n; } }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int v = col[y][x], best = v * v; if (!v) { d2[y * w + x] = 0; continue; }
        for (int k = 1; k * k < best; k++) { int a = x - k < 0 ? 0 : col[y][x - k], b = x + k >= w ? 0 : col[y][x + k]; if (b < a) a = b; a = a * a + k * k; if (a < best) best = a; }
        d2[y * w + x] = best; }
}
/* backs = 0: without the faces that look away from the viewer (half the work; they are only seen when the figure is turned).
   a figure: x from the middle, y up from the bottom edge. thick = the slab's depth in pixels (extruded).
   Voxels: every pixel is as deep as the largest ball, of all balls that just fit into the outline, is there: a disc becomes a ball, an arm a round arm */
static void pix_figure(PixMesh *m, const uint8_t *c, int w, int h, const PixPal pal, int look, int thick, int backs) {
    static int16_t f[PIX_MAXH * PIX_MAXW]; static int d2[PIX_MAXH * PIX_MAXW]; static float r[PIX_MAXH * PIX_MAXW], z2[PIX_MAXH * PIX_MAXW]; int n = w * h; if (w < 1 || h < 1 || w > PIX_MAXW || h > PIX_MAXH) return; PixField s = {c, f, f, w, h};
    if (look != PIX_VOXEL) { for (int i = 0; i < n; i++) f[i] = (int16_t)(look == PIX_SPRITE ? 0 : thick); pm_build(m, &s, pal, 0, 0, w, h, -w, 2 * h, backs && look != PIX_SPRITE); return; }
    /* how deep every pixel is hangs on the outline alone, and working it out is most of the work: kept for the last 64 outlines (a figure in changing colours, or behind moving mist, has the same one) */
    enum { KEEP = 64, KEEP_N = 160 * 128 }; static struct { uint64_t hash; int w, h; unsigned used; } key[KEEP]; static int16_t kept[KEEP][KEEP_N]; static unsigned turn; turn++; uint64_t q = 14695981039346656037ull; int at = 0;
    for (int i = 0; i < n; i += 8) { uint64_t v = 0; for (int j = 0; j < 8 && i + j < n; j++) v = v << 8 | (c[i + j] != 0); q = (q ^ v) * 0x9E3779B97F4A7C15ull; q ^= q >> 29; }
    if (n <= KEEP_N) { for (int i = 0; i < KEEP; i++) { if (key[i].hash == q && key[i].w == w && key[i].h == h) { key[i].used = turn; pm_build(m, &(PixField){c, kept[i], kept[i], w, h}, pal, 0, 0, w, h, -w, 2 * h, backs); return; } if (key[i].used < key[at].used) at = i; } }
    pm_distance(c, w, h, d2); for (int i = 0; i < n; i++) r[i] = pm_sqrt((float)d2[i]) - .5f, z2[i] = 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int i = y * w + x; float R = r[i]; if (!c[i]) continue; int inside = 0;      /* a ball that lies inside its neighbour's adds nothing */
        for (int b = -1; b <= 1 && !inside; b++) for (int a = -1; a <= 1; a++) if ((a || b) && pm_solid(&s, x + a, y + b) && r[i + b * w + a] >= R + (a && b ? 1.41421f : 1) - .0001f) { inside = 1; break; }
        if (inside) continue; int k = (int)R + 1;
        for (int b = -k; b <= k; b++) for (int a = -k; a <= k; a++) { if (!pm_solid(&s, x + a, y + b)) continue; float v = R * R - (float)(a * a + b * b); if (v > z2[i + b * w + a]) z2[i + b * w + a] = v; } }
    for (int i = 0; i < n; i++) f[i] = (int16_t)(2 * (int)(pm_sqrt(z2[i]) + .001f) + 1);
    if (n <= KEEP_N) { for (int i = 0; i < n; i++) kept[at][i] = f[i]; key[at].hash = q; key[at].w = w; key[at].h = h; key[at].used = turn; }
    pm_build(m, &s, pal, 0, 0, w, h, -w, 2 * h, backs);
}
/* a level: W x H pixels, one height (in pixels) per 8x8 cell; pixels of colour number `sky` and above stay on the wall behind, the rest stands out: with sharp edges, or rounded towards the sky (voxels).
   pix_level_field fills the heights once for the whole picture, pix_level_part builds a piece of it; 0, 0 = the piece's top left corner */
static void pix_level_field(int16_t *f, const uint8_t *c, const uint8_t *up, int W, int H, int look, int sky) {
    static uint8_t solid[PIX_MAXH * PIX_MAXW]; static int d2[PIX_MAXH * PIX_MAXW]; int n = W * H; if (W > PIX_MAXW || H > PIX_MAXH) return;
    if (look == PIX_VOXEL) { for (int i = 0; i < n; i++) solid[i] = c[i] && (sky < 0 || c[i] < sky) && up[(i / W >> 3) * (W >> 3) + (i % W >> 3)]; pm_distance(solid, W, H, d2); }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int i = y * W + x, u = up[(y >> 3) * (W >> 3) + (x >> 3)]; if (look == PIX_SPRITE || !c[i] || (sky >= 0 && c[i] >= sky) || !u) { f[i] = 0; continue; } if (look == PIX_EXTRUDED) { f[i] = (int16_t)(2 * u); continue; }
        /* the edge of the picture is no edge of the thing: distance to it does not count */
        float d = pm_sqrt((float)d2[i]) - .5f; int ex = x < W - 1 - x ? x : W - 1 - x, ey = y < H - 1 - y ? y : H - 1 - y, e = ex < ey ? ex : ey; if (d >= e + .5f) d = (float)u; float g = 1 - d / u; f[i] = (int16_t)(d >= u ? 2 * u : 2 * (int)(u * pm_sqrt(1 - g * g) + .5f)); if (f[i] < 2) f[i] = 2; }
}
static void pix_level_part(PixMesh *m, const int16_t *f, const uint8_t *c, const PixPal pal, int W, int H, int x0, int y0, int w, int h) {
    static int16_t none[PIX_MAXH * PIX_MAXW]; PixField s = {c, f, none, W, H}; pm_build(m, &s, pal, x0, y0, x0 + w, y0 + h, -2 * x0, 2 * y0, 0);
}
#endif
