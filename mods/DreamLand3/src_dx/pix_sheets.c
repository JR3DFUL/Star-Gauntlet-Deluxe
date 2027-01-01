/* pix_sheets.c - several flat pictures of any colours, one behind the other, for a console that has more than one background. Included after pix.c; needs the same twelve level carriers as pix_level (one of the two a frame, not both).
   Every picture is cut into parts of 64 x 64; a part is joined into faces again only when it has changed, and the parts of all pictures share the carriers by how many faces they need: twelve times 4096. */
typedef struct { const u32 *px /* rows of `stride`: red, green, blue from the low byte up, the high byte 0 = nothing there */; int w, h, stride; f32 z /* blocks towards the camera, from `at` */; } PixSheet;
#define PS_LAYERS 4
#define PS_TILES (PS_LAYERS * 12)
#define PS_CAP 4096
typedef struct { u8 x, y, w, h; u16 col, no; } PsFace;
static PsFace ps_face[PS_TILES][PS_CAP]; static struct { u64 hash; int n, car, lost; } ps_tile[PS_TILES]; static struct { int built, moved, lost, faces; } ps_stats;
static void ps_join(int t, const PixSheet *s, int x0, int y0, int w, int h) {      /* the largest faces of one colour, row by row, as pm_build does it */
    static u16 c[64][65]; static u8 on[64][65]; int n = 0, lost = 0; for (int y = 0; y < h; y++) { const u32 *p = s->px + (y0 + y) * s->stride + x0; for (int x = 0; x < w; x++) { u32 v = p[x]; on[y][x] = v >> 24 != 0; c[y][x] = (u16)((v & 0xf8) << 8 | (v >> 5 & 0x7e0) | (v >> 19 & 31)); } on[y][w] = 0; }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { if (!on[y][x]) continue; u16 q = c[y][x]; int a = 1, b = 1; while (on[y][x + a] && c[y][x + a] == q) a++;
        for (; y + b < h; b++) { int k = 0; while (k < a && on[y + b][x + k] && c[y + b][x + k] == q) k++; if (k < a) break; } for (int j = 0; j < b; j++) for (int i = 0; i < a; i++) on[y + j][x + i] = 0;
        if (n < PS_CAP) ps_face[t][n++] = (PsFace){(u8)(x0 + x), (u8)(y0 + y), (u8)a, (u8)b, q, 0}; else lost++; x += a - 1; }
    ps_tile[t].n = n; ps_tile[t].lost = lost; }
static PixVert *ps_write(PixVert *v, const PsFace *f, int n, int zz) {
    static u16 half[1024]; static int ready; if (!ready) { ready = 1; for (int i = 0; i < 1024; i++) half[i] = pm_half(i < 640 ? i : i - 1024); } PixVert q; for (int k = 0; k < 4; k++) q.t[k] = PM_SIDE[0].t[k], q.b[k] = PM_SIDE[0].b[k]; q.n = PM_SIDE[0].n; q.p[2] = pm_half(zz); q.p[3] = 0x3c00;
    for (int i = 0; i < n; i++, f++) { u16 l = half[2 * f->x], r = half[2 * (f->x + f->w)], t = half[-2 * f->y & 1023], u = half[-2 * (f->y + f->h) & 1023]; q.uv[0] = (u16)((f->col >> 8) * 256 + 128); q.uv[1] = (u16)((f->col & 255) * 256 + 128);
        q.p[0] = l; q.p[1] = u; v[0] = q; q.p[0] = r; v[1] = q; q.p[1] = t; v[2] = q; q.p[0] = l; v[3] = q; v += 4; }
    return v; }
/* at = the upper left corner of all of them */
static void pix_sheets(const PixSheet *s, int n, PixV3 at, f32 scale) {
    static int first = 1; if (first) { first = 0; for (int t = 0; t < PS_TILES; t++) ps_tile[t].car = -1; } if (!px_comp) return; int sum[PX_NLEV] = {0}, fresh[PS_TILES]; static int zz[PS_LAYERS]; if (n > PS_LAYERS) n = PS_LAYERS; ps_stats.faces = ps_stats.lost = 0;
    for (int l = 0; l < PS_LAYERS; l++) { if (l < n) zz[l] = (int)(s[l].z * 2 / scale); for (int k = 0; k < 12; k++) { int t = l * 12 + k, x0 = k % 4 * 64, y0 = k / 4 * 64, w = l < n ? s[l].w - x0 : 0, h = l < n ? s[l].h - y0 : 0; if (w > 64) w = 64; if (h > 64) h = 64; fresh[t] = 0; if (w <= 0 || h <= 0) { ps_tile[t].n = ps_tile[t].lost = 0; ps_tile[t].hash = 0; ps_tile[t].car = -1; continue; }
        u64 q = 77 + (u64)w * 64 + (u64)h; for (int y = 0; y < h; y++) q = px_mix(q, s[l].px + (y0 + y) * s[l].stride + x0, 4 * w); q |= 1; if (q != ps_tile[t].hash) { ps_tile[t].hash = q; ps_join(t, &s[l], x0, y0, w, h); fresh[t] = 1; } if (!ps_tile[t].n) ps_tile[t].car = -1; ps_stats.faces += ps_tile[t].n; ps_stats.lost += ps_tile[t].lost; } }
    /* who goes into which carrier: each stays where it was as long as there is room, so that what stands still is not written again */
    for (int t = 0; t < PS_TILES; t++) if (ps_tile[t].car >= 0 && !fresh[t]) sum[ps_tile[t].car] += ps_tile[t].n;
    for (int t = 0; t < PS_TILES; t++) if (ps_tile[t].car >= 0 && fresh[t]) { int k = ps_tile[t].car; if (sum[k] + ps_tile[t].n <= PS_CAP) sum[k] += ps_tile[t].n; else ps_tile[t].car = -1; }
    for (int t = 0; t < PS_TILES; t++) if (ps_tile[t].n && ps_tile[t].car < 0) { int best = -1; for (int k = 0; k < PX_NLEV; k++) if (sum[k] + ps_tile[t].n <= PS_CAP && (best < 0 || sum[k] < sum[best])) best = k; if (best < 0) { ps_stats.lost += ps_tile[t].n; continue; } ps_tile[t].car = best; sum[best] += ps_tile[t].n; ps_stats.moved++; }
    for (int k = 0; k < PX_NLEV; k++) { if (!sum[k]) continue; int no = PX_NFIG + PX_NBIG + k; if (!px_make(px_c, no)) continue; PxCarrier *car = &px_car[no]; u64 q = 5; for (int t = 0; t < PS_TILES; t++) if (ps_tile[t].n && ps_tile[t].car == k) { u64 a[2] = {ps_tile[t].hash, (u64)t << 32 | (u32)zz[t / 12]}; q = px_mix(q, a, 16); }
        PxCopy *p = px_fill(car, q | 1); if (p) { PixVert *v = p->v; int left = p->cap; for (int t = 0; t < PS_TILES; t++) if (ps_tile[t].n && ps_tile[t].car == k) { int m = ps_tile[t].n < left ? ps_tile[t].n : left; v = ps_write(v, ps_face[t], m, zz[t / 12]); left -= m; } p->quads = p->cap - left; px_count(p, p->quads); pix_stats.built++; ps_stats.built++; }
        px_on[no] = 1; pix_stats.quads += car->copy[car->now].quads; pix_stats.shown++; px_put(px_c, car, at, scale, (f32[]){1, 0, 0}, (f32[]){0, 1, 0}, (f32[]){0, 0, 1}); }
    pix_stats.lost = ps_stats.lost; }
