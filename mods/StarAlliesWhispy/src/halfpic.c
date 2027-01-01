/* halfpic.c : the dotted picture of a boss's entrance (state: halftone.c), drawn as Star Allies draws it (sa 1ba978), in this order: the picture and its depths wiped; the moving plate; his flat shadow (group 12 with the
   shaders' fourth technique, wherever it leaves a depth the plain colour); depths wiped; the plate with his name; group 12 with the third technique (dots), the opaque materials first, then the see-through ones; the
   lines (fourth technique, by alpha, depths only looked at). Nothing else of the scene is seen; blur, colours and interface come after it as ever.
   Deluxe's fights are drawn by the program itself, not by a script (the script class Scn.Yy.Drawer with its passes side by side belongs to another part of the game): b1b9c8 binds the picture and its depths, the models
   go in through 8791b0, the effects of the finished picture follow. Between the two (b1ce10, where depth.c draws the blur too) this picture is painted over the scene: wiped first, so nothing of the scene is seen.
   The shaders are the boss's own (tools/port_whispy.py puts techniques 3 and 4 into places 0 and 4 of a material's programs; the see-through ones have 3 in place 1), the settings stand where Deluxe's fog stands.
   Included by star_whispy.c */
enum { HF_MODEL, HF_WIPE, HF_BAR1, HF_BAR2, HF_BIND, NHF };
static const u32 hf_at[NHF] = {0x8798a0, 0x8986c0, 0x505e14, 0x505e3c, 0x897094}; static ImportFn hf[NHF];
static struct Rec { u64 cmd, colour, depth; } hrec; static volatile int hp_ready;
static struct { u64 loc, model, anim, motion; int n; } hplate[4]; static u64 hcarry[3]; enum { HC_LINES, HC_SOLID, HC_DOTS };
static struct { f32 v[20]; int ok; } hset; static u8 hring_[8 * 0xc00 + 256]; static int hturn, hsaid, hframe = -1;
static int half_now(void) { return dots.on && running && hp_ready && hset.ok; }
static u64 hcall(Ctx *c, int k, u64 a, u64 b, u64 d) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a; c->x[1] = b; c->x[2] = d; hf[k](c); u64 r = c->x[0]; for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return r; }
static void hbind(Ctx *c, struct Rec *r) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = r->cmd; c->x[1] = r->colour; c->x[2] = AT(r->depth, 56, u64); c->x[3] = AT(r->depth, 68, u32); hf[HF_BIND](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
/* wiping the depths takes the picture away from the list (505cd8 binds "no picture, these depths" for it), so both are bound again behind it */
static void hdeep(Ctx *c, struct Rec *r) { hcall(c, HF_WIPE, r->depth, r->cmd, 0); hbind(c, r); }
/* ---- a model's materials. record = 88 bytes: the material, its own copy, .., eight programs from +24; what may be drawn: a bit for each kind of pass (dx 8798a0) */
typedef struct { u64 rec, info, state; u32 mask; u64 p0, blend, deep; } HMat;
static int hmats(u64 g, HMat *m, int max) { u64 l = AT(g, 648, u64), mats = AT(g, 264, u64); if (!l || !mats) return 0; int n = AT(l, 12, int); u64 at = AT(l, 16, u64); if (n > max) n = max;
    for (int i = 0; i < n; i++) { u64 r = at + 88 * (u64)i, a = AT(r, 0, u64), x = AT(r, 8, u64); m[i] = (HMat){r, 0, 0, 0, 0, 0, 0}; if (!a) continue; u64 e = AT(mats + 128 * (u64)AT(AT(a, 0, u64), 82, u16), 0, u64); /* the number stands in the file's material, to which the record's first word leads in two steps (879a58) */ m[i].info = e ? AT(e, 128, u64) : 0; m[i].state = x ? AT(x, 104, u64) : 0; m[i].mask = m[i].info ? AT(m[i].info, 2008, u32) : 0; m[i].p0 = AT(r, 24, u64); if (m[i].state) m[i].blend = AT(m[i].state, 8, u64), m[i].deep = AT(m[i].state, 224, u64); } return n; }
static u64 hstate(u64 model, int off) { HMat m[4]; int n = model ? hmats(model + 48, m, 4) : 0; return n && m[0].state ? AT(m[0].state, off, u64) : 0; }
enum { HP_SOLID, HP_XLU, HP_LINES, HP_SHADOW };
static int hdrawn[4], hnone[4];
static void hbody(Ctx *c, u64 g, u64 ctx, int how) {
    static HMat m[64]; int n = hmats(g, m, 64); int k = how == HP_SHADOW ? HC_SOLID : HC_LINES; u64 bl = how >= HP_LINES ? hstate(hcarry[k], 8) : 0, dp = how >= HP_LINES ? hstate(hcarry[k], 224) : 0;
    for (int i = 0; i < n; i++) { if (!m[i].info) continue; int see = m[i].mask >> 1 & 1; u64 prog = how >= HP_LINES ? AT(m[i].rec, 56, u64) : AT(m[i].rec, see ? 32 : 48, u64); int on = prog && (how >= HP_LINES || see == (how == HP_XLU)); (on ? hdrawn : hnone)[how]++;
        AT(m[i].info, 2008, u32) = on ? m[i].mask | 2 : m[i].mask & ~2u; if (!on) continue; AT(m[i].rec, 24, u64) = prog; if (how >= HP_LINES && m[i].state) AT(m[i].state, 8, u64) = bl, AT(m[i].state, 224, u64) = dp; }
    hcall(c, HF_MODEL, g, ctx, 0);
    for (int i = n - 1; i >= 0; i--) { if (!m[i].info) continue; AT(m[i].info, 2008, u32) = m[i].mask; AT(m[i].rec, 24, u64) = m[i].p0; if (m[i].state) AT(m[i].state, 8, u64) = m[i].blend, AT(m[i].state, 224, u64) = m[i].deep; } }
static int hcast(u64 *g, int max) { int n = 0; for (int i = 0; i < 96 && n < max; i++) if (pool_o[i].live && pool_o[i].gfx == 12 && pool_o[i].visible && pic[i].id == pool_o[i].id && !pic[i].bad && pic[i].model) g[n++] = pic[i].model + 48;
#ifdef SA_BOSS
    for (int k = 0; k < roompic_top && n < max; k++) if (roompic[k].on && !roompic[k].p.bad && roompic[k].p.model && gmodels[roompic[k].g].group == 12) g[n++] = roompic[k].p.model + 48;
#endif
    return n; }
/* the scene as the shaders are to see it: a copy with our settings in the fog's place, our two pictures (the dots; the depths of what is being drawn) and, for the shadow, a camera that is shifted */
static u8 hscene[2][6016], hcam[1504], hsamp[16][256], hctx[2][160];
static int hs_has[2]; static int hsampler(u64 to, int n, u64 from, const char *name) { m_cpy((void *)to, (void *)from, 256); AT(to, 144, int) = 0; if (name) cp((char *)to + 148, name, 40); return n; }
static u64 hview(u64 ctx, int i, u64 depth, u8 *ring, const f32 *line, f32 width, const V2 *shift) {
    u64 s = AT(ctx, 0, u64), d = P(hscene[i]); int cam = AT(ctx, 120, int), side = AT(ctx, 136, u8); m_cpy((void *)d, (void *)s, 6016); f32 *b = (f32 *)ring; m_cpy(b, hset.v, 80); b[0] = line[0]; b[1] = line[1]; b[2] = line[2]; b[3] = width; AT(d, 1944, u64) = P(b); AT(d, 1024, int) = 80;
    int n = AT(s, 5880, int), k = 0, got = 0; u64 deep = AT(AT(depth, 56, u64) + 488 * (u64)AT(depth, 68, int), 480, u64), any = 0; HMat m[2]; u64 x = hcarry[HC_DOTS] && hmats(hcarry[HC_DOTS] + 48, m, 2) ? AT(m[0].rec, 8, u64) : 0;
    for (int j = 0; j < n && k < 14; j++) { u64 q = AT(s, 5888 + 8 * j, u64); if (!q || AT(q, 144, int) == (side ? 2 : 3)) continue; any = q; const char *nm = (const char *)q + 148; if (s_eq(nm, "shadowMapChara") || s_eq(nm, "refractionDepthBuffer")) continue; if (i == 0) hsampler(P(hsamp[k]), 0, q, 0); AT(d, 5888 + 8 * k, u64) = P(hsamp[k]); k++; }
    if (any && x) { u64 q = P(hsamp[k]); if (i == 0) { hsampler(q, 0, any, "shadowMapChara"); AT(q, 0, u64) = AT(AT(x, 88, u64), 0, u64); AT(q, 128, u64) = AT(AT(AT(x, 0, u64), 136, u64), 0, u64); } AT(d, 5888 + 8 * k++, u64) = q; got |= 1; }
    if (any && deep) { u64 q = P(hsamp[k]), src = any; for (int j = 0; j < n; j++) { u64 z = AT(s, 5888 + 8 * j, u64); if (z && s_eq((const char *)z + 148, "refractionDepthBuffer")) src = z, got |= 4; } if (i == 0) { hsampler(q, 0, src, "refractionDepthBuffer"); if (AT(src, 0, u64) == deep) got |= 8; AT(q, 0, u64) = deep; } AT(d, 5888 + 8 * k++, u64) = q; got |= 2; }
    AT(d, 5880, int) = k; hs_has[i] = got;
    if (shift) { u64 cs = AT(s, 16, u64) + 1504 * (u64)cam; m_cpy(hcam, (void *)cs, 1504); int size = AT(cs, 552, int); if (size > 0x600) size = 0x600; f32 *v = (f32 *)(ring + 0x100); m_cpy(v, AT(cs, 1472, void *), size); v[19] -= shift->x; v[23] -= shift->y; AT(P(hcam), 1472, u64) = P(v); AT(d, 16, u64) = P(hcam) - 1504 * (u64)cam; }
    u64 t = P(hctx[i]); m_cpy((void *)t, (void *)ctx, 144); AT(t, 0, u64) = d; AT(t, 128, int) = -1; return t; }
static void hlog_mats(u64 g, int i) { static HMat m[64]; int n = hmats(g, m, 64), see = 0, p3 = 0, p4 = 0, odd = 0, no = 0; for (int k = 0; k < n; k++) { if (!m[k].info) { no++; continue; } int s = m[k].mask >> 1 & 1; see += s; p3 += AT(m[k].rec, s ? 32 : 48, u64) != 0; p4 += AT(m[k].rec, 56, u64) != 0; odd += AT(m[k].info, 4, int) != 0; } api->log("half: model %d: %d materials, %d see-through, %d with dots, %d with lines, %d of another kind, %d empty\n", i, n, see, p3, p4, odd, no); }
#ifdef HTEST      /* test builds only: the same picture drawn in several ways, twenty times each, and why the game may leave a model out (8798a0) */
static void hwhy(const char *w, int i, u64 g) { u64 v = AT(g, 848, u64), a = v ? AT(v, 72, u64) : 0, q = a ? AT(a, 0, u64) : 0, l = AT(g, 712, u64), t = AT(g, 648, u64), d = v ? AT(v, 120, u64) : 0, e = d ? AT(d, 0, u64) : 0; HMat m[2]; int n = hmats(g, m, 2);
    int seen = 0, k = l ? AT(l, 12, int) : 0; for (int j = 0; j < (t ? AT(t, 12, int) : 0) && j < 64; j++) { u64 s_ = AT(AT(g, 256, u64) + 112 * (u64)j, 0, u64); if (!s_) continue; int x = AT(s_, 82, u16), y = AT(s_, 84, u16); seen += (AT(AT(g, 208, u64) + 4 * (x >> 5), 0, u32) >> (x & 31) & 1) && (AT(AT(g, 200, u64) + 4 * (y >> 5), 0, u32) >> (y & 31) & 1); }
    api->log("half: why %s %d: res %d, on %d, in view %d, list %d, materials %d, shapes shown %d, first: info %d kind %d mask %x programs %d %d %d %d %d state %d blend %d depth %d, counts %d\n", w, i, AT(g, 56, u64) != 0, AT(g, 828, u8), q ? AT(q, 24, int) : -1, k, t ? AT(t, 12, int) : -1, seen, n && m[0].info, n && m[0].info ? AT(m[0].info, 4, int) : -1, n ? m[0].mask : 0, n && AT(m[0].rec, 24, u64), n && AT(m[0].rec, 32, u64), n && AT(m[0].rec, 40, u64), n && AT(m[0].rec, 48, u64), n && AT(m[0].rec, 56, u64), n && m[0].state != 0, n && m[0].blend != 0, n && m[0].deep != 0, e != 0); }
static int htest(Ctx *c, struct Rec *r, u64 ctx, u64 plain, u64 *g, int n) {      /* 1: the scene as it is, everything as it is; 2: our scene, the model's own programs; 3: the scene as it is, the dots' programs; 4: as it should be, but nothing wiped before (hpaint); 5: our scene, plate alone */
    static int told; if (!told++) { for (int i = 0; i < 4; i++) if (hplate[i].model) hwhy("plate", i, hplate[i].model + 48); for (int i = 0; i < n; i++) hwhy("body", i, g[i]); for (int i = 0; i < 3; i++) hwhy("carrier", i, hcarry[i] + 48); }
    int k = hsaid / 20 % 6; static int was = -1; if (k != was) was = k, api->log("half: %d test way %d from picture %d\n", frames_, k, hsaid); if (!k || k == 4) return 0; u64 cx = k == 1 || k == 3 ? ctx : plain;
    if (k == 5) { for (int i = 0; i < 4; i++) { u64 p = hplate[dots.list[i] & 3].model; if (p) hcall(c, HF_MODEL, p + 48, cx, 0); } return 1; }
    for (int i = 0; i < n; i++) if (k == 3) hbody(c, g[i], cx, HP_SOLID); else { static HMat m[64]; int z = hmats(g[i], m, 64); for (int j = 0; j < z; j++) if (m[j].info) AT(m[j].info, 2008, u32) |= 2; hcall(c, HF_MODEL, g[i], cx, 0); for (int j = 0; j < z; j++) if (m[j].info) AT(m[j].info, 2008, u32) = m[j].mask; }
    return 1; }
#endif
static void hpaint(Ctx *c, struct Rec *r, u64 ctx) {
    u64 cmd = AT(ctx, 32, u64); static int same = -1; u8 *ring = (u8 *)((P(hring_) + 255) & ~255ull) + 0xc00 * (hturn++ & 7); static u64 g[48]; int n = hcast(g, 48);
    
#ifdef HTEST
    if (hsaid / 20 % 6 != 4)
#endif
    { hcall(c, HF_WIPE, r->colour, cmd, 0); hdeep(c, r); }
    u64 plain = hview(ctx, 0, r->depth, ring, dots.own_color ? dots.line : hset.v, dots.own_width ? dots.width : hset.v[3], 0), flat = dots.sil_on ? hview(ctx, 1, r->depth, ring + 0x100, dots.sil, dots.own_width ? dots.width : hset.v[3], &dots.at) : 0;
#ifdef HTEST
    if (htest(c, r, ctx, plain, g, n)) { hsaid++; return; }
#endif
#ifdef DTEST      /* test builds only, while everything stands still, one after the other: as it is; without the dots' pattern (one point of its picture for all); with the step between light and shade switched off */
    { f32 *b = (f32 *)ring; int w = hsaid % 3; if (w == 1) b[5] = 1e9f; if (w == 2) b[6] = -100, b[7] = 0; if (hsaid < 170) api->log("dtest: %d picture %d way %d dots %d step %d %d\n", frames_, hsaid, w, m_(b[5]), m_(b[6]), m_(b[7]));
      if (!hsaid && n) { HMat m[2]; hmats(g[0], m, 2); for (int k = 0; k < 2; k++) { u64 pr = AT(m[0].rec, k ? 56 : 48, u64), d_ = pr ? AT(AT(pr, 0, u64), 64, u64) : 0, st = pr ? AT(AT(pr, 8, u64), 0, u64) : 0; int z = d_ ? AT(d_, 4, int) : -1; api->log("dtest: program %d has %d names\n", k, z);
          for (int i = 0; i < z && i < 24; i++) { u64 e = AT(d_, 8 + 16 * (i + 1) + 8, u64); char t[48]; int l = AT(e, 0, u16); if (l > 40) l = 40; m_cpy(t, (void *)(e + 2), l); t[l] = 0; api->log("dtest:   name %d %s slot %d %d\n", i, t, st ? AT(st, 24 * i, int) : -9, st ? AT(st, 24 * i + 8, int) : -9); } }
          for (int k = 0; k < 3; k++) { HMat q[2]; hmats(hcarry[k] + 48, q, 2); u64 x = AT(q[0].rec, 8, u64); for (int i = 0; i < 4; i++) api->log("dtest: carrier %d picture %d: %x %x sampler %x\n", k, i, (u32)(AT(AT(x, 88, u64), 8 * i, u64) >> 32), (u32)AT(AT(x, 88, u64), 8 * i, u64), (u32)AT(AT(AT(x, 0, u64), 136, u64), 8 * i, u64)); }
          u64 sc = AT(plain, 0, u64); for (int i = 0; i < AT(sc, 5880, int); i++) { u64 q = AT(sc, 5888 + 8 * i, u64); api->log("dtest: scene picture %d %s type %d: %x %x\n", i, (const char *)q + 148, AT(q, 144, int), (u32)AT(q, 0, u64), (u32)AT(q, 128, u64)); } }
      if (!hsaid) for (int i = 0; i < 20; i++) api->log("dtest: constant %d is %d millionths\n", i, (int)(b[i] * 1e6f)); }
#endif
    if (dots.bg_on) for (int i = 0; i < 4; i++) { u64 p = hplate[dots.list[i] & 3].model; if (p) hcall(c, HF_MODEL, p + 48, plain, 0); }
    if (flat) { for (int i = 0; i < n; i++) hbody(c, g[i], flat, HP_SHADOW); hdeep(c, r); }
    int plate = half_plate_draw(c, cmd);
    for (int i = 0; i < n; i++) hbody(c, g[i], plain, HP_SOLID); for (int i = 0; i < n; i++) hbody(c, g[i], plain, HP_XLU);
    hcall(c, HF_BAR1, cmd, 384, 0); hcall(c, HF_BAR2, cmd, 32, 0); for (int i = 0; i < n; i++) hbody(c, g[i], plain, HP_LINES); hcall(c, HF_BAR1, cmd, 384, 0); hcall(c, HF_BAR2, cmd, 32, 0);
    if (hsaid++ % 60 == 0) { u64 s = AT(ctx, 0, u64), cs = AT(s, 16, u64) + 1504 * (u64)AT(ctx, 120, int); f32 *v = AT(cs, 1472, f32 *); same = cmd == r->cmd;
        api->log("half: %d painted %d: %d models, plate %d of %s frame %d, shadow %d at %d %d, name %d, drawn dots %d %d lines %d shadow %d, without a program %d %d %d %d\n", frames_, hsaid, n, dots.bg_on, dots.copy[dots.list[3] & 3].name, (int)dots.copy[dots.list[3] & 3].frame, dots.sil_on, m_(dots.at.x), m_(dots.at.y), plate, hdrawn[0], hdrawn[1], hdrawn[2], hdrawn[3], hnone[0], hnone[1], hnone[2], hnone[3]);
        api->log("half: same list %d, pictures found %x %x of %d, view size %d, projection %d %d, eye of the view %d %d %d, ours %d %d %d, flags %d %d %d %d %d, states %d %d\n", same, hs_has[0], hs_has[1], AT(s, 5880, int), AT(cs, 552, int), m_(v[0]), m_(v[5]), m_(v[28]), m_(v[29]), m_(v[30]), m_(eye_().x - OX), m_(eye_().y - OY), m_(eye_().z), AT(ctx, 132, u8), AT(ctx, 133, u8), AT(ctx, 134, u8), AT(ctx, 135, u8), AT(ctx, 136, u8), hstate(hcarry[HC_LINES], 8) != 0, hstate(hcarry[HC_SOLID], 224) != 0);
        if (hsaid == 1) for (int i = 0; i < n && i < 12; i++) hlog_mats(g[i], i); for (int i = 0; i < 4; i++) hdrawn[i] = hnone[i] = 0; } }
/* ---- the place. b1ce10 hands over the list of commands and the picture; x19 is the room's drawing: 0 the room's contents, 8 the picture, 16 its depths. What the models are drawn with is put together as at b1c4e4: the
   scene (contents + 88, + 18864), no numbers for a pass but the see-through one (8798a0), camera 0, no other set of programs */
static u64 wp_scene;      /* the scene of this picture, for wipe.c */
static void half_paint(Ctx *c) { if (running && !room_gone && c->x[30] == G + 0xb1ce14) wp_scene = AT(AT(AT(c->x[19], 0, u64), 88, u64), 18864, u64);
    static u8 base[144]; u64 r = c->x[19], cmd = c->x[1]; if (!half_now() || room_gone || c->x[30] != G + 0xb1ce14) return; u64 co = AT(r, 0, u64), scene = AT(AT(co, 88, u64), 18864, u64); hrec = (struct Rec){cmd, AT(r, 8, u64), AT(r, 16, u64)};
    if (!cmd || !scene || !hrec.colour || !hrec.depth) { static int n; if (n++ < 3) api->log("half: %d no place to paint: %d %d %d %d\n", frames_, cmd != 0, scene != 0, hrec.colour != 0, hrec.depth != 0); return; }
    m_set(base, 0, sizeof base); u64 t = P(base); AT(t, 0, u64) = scene; AT(t, 16, u64) = AT(t, 32, u64) = cmd; AT(t, 128, int) = -1; /* the four switches behind it are 0 (b1c550 writes a 32-bit -1) */
    hbind(c, &hrec);
    hframe = frames_; hpaint(c, &hrec, t); }
static void h_pass(Ctx *c, void *u) { hf[(int)(u64)u](c); }
static void half_hooks(void) { for (int i = 0; i < NHF; i++) if (!api->hook(G + hf_at[i], h_pass, (void *)(u64)i, &hf[i])) api->log("half: drawing function %d not found\n", i); }
/* ---- the plate's four copies and the three that only carry settings (tools/halftone_models.py) */
static void broken(const char *what);
static u64 hmake(Ctx *c, u64 file, const char *entry, u64 *loc) { static V3 zero; static char nn[32]; static u64 ref; ref = file; cp(nn, entry, 32); u64 r = call(c, F_RECIPE, 0, 0); call(c, F_ENTRY, 2, (u64[]){r, P(nn)}); call(c, F_SLOTS, 2, (u64[]){r, 1}); *loc = call(c, F_LOC, 1, (u64[]){P(&zero)}); u64 m = call(c, F_MODEL, 3, (u64[]){r, P(&ref), *loc}); AT(*loc, 36, f32) = -500; return m; }
static f32 hnum(Yn *y, const char *k) { Yn *v = y_at(y, k); if (v == &y_none) api->log("half: no setting %s\n", k); return v->f; }
static void hsettings(void) { Yn *y = yaml_file("Halftone"); f32 *v = hset.v; static const char *const one[8] = {"LineWidth", "LineFadeLength", "ShadowDotSize", "DiffuseCutLocation", "DiffuseCutSmoothness", "SpecularThreshold", "SpecularCutLocation", "SpecularCutSmoothness"}; /* places as at sa 1a34c: 19d34 (the threshold) goes to 32, 19bf0 to 36 */ for (int i = 0; i < 8; i++) v[3 + i] = hnum(y, one[i]); v[11] = 16.f / 9; v[15] = v[19] = 0;
    static const char *const lc[3] = {"LineColorR", "LineColorG", "LineColorB"}, *const li[3] = {"LightColorR", "LightColorG", "LightColorB"}; f32 k = hnum(y, "LightIntensity"), h = hnum(y, "LightRotH") * PI / 180, e = hnum(y, "LightRotV") * PI / 180; for (int i = 0; i < 3; i++) v[i] = pow22(hnum(y, lc[i]) / 255), v[12 + i] = pow22(hnum(y, li[i]) / 255) * k;
    /* straight ahead (0 0 -1), turned by LightRotV about -x, then by LightRotH about y (1a17c) */ v[16] = -m_cos(e) * m_sin(h); v[17] = -m_sin(e); v[18] = -m_cos(e) * m_cos(h); hset.ok = v[3] > 0; api->log("half: settings %d: line %d %d, dots %d, light %d %d %d of %d\n", hset.ok, m_(v[3]), m_(v[4]), m_(v[5]), m_(v[16]), m_(v[17]), m_(v[18]), m_(v[12])); }
static void half_ahead(Ctx *c) { u64 f = file_of(c, the_boss, "StarAllies/" HALF_BG); if (!f) { broken(HALF_BG); return; } u64 mo = motion_of(c, the_boss, "StarAllies/" HALF_BG "Motion", "StarAllies/" HALF_BG); if (!mo) broken(HALF_BG "Motion"); u64 l; hsettings();
    for (int i = 0; i < 4; i++) { hplate[i].model = hmake(c, f, "TopL", &hplate[i].loc); hplate[i].anim = call(c, F_ANIM, 1, (u64[]){hplate[i].model}); hplate[i].motion = mo; hplate[i].n = 0; } hcarry[HC_LINES] = hmake(c, f, "Lines", &l); hcarry[HC_SOLID] = hmake(c, f, "Solid", &l); hcarry[HC_DOTS] = hmake(c, f, "Dots", &l);
    hsaid = 0; hp_ready = hplate[0].model && hplate[3].model && hcarry[0] && hcarry[1] && hcarry[2]; api->log("half: the plate of the entrance: %d, motion %d\n", hp_ready, mo != 0); }
static void hp_reset(void) { hp_ready = 0; m_set(hplate, 0, sizeof hplate); m_set(hcarry, 0, sizeof hcarry); }
/* each frame: 10 before the eye, facing it (2531dc) */
static void half_pics(Ctx *c) { if (!hp_ready) return; V3 x[3], e = cam_axes(x); f32 n = sq(SQ3(x[0])), h = sq(SQ3(x[1])); static int was; if (dots.on != was) { was = dots.on; api->log("half: %d the dots are %s, last picture of them in frame %d\n", frames_, was ? "on" : "off", hframe); }
    for (int i = 0; i < 4; i++) { f32 *l = &AT(hplate[i].loc, 32, f32), *q = &AT(hplate[i].model, 4608, f32), *s = &AT(hplate[i].model, 4656, f32); l[3] = l[0]; l[4] = l[1]; l[5] = l[2]; if (!dots.on || !dots.bg_on || !dots.copy[i].name[0]) { l[1] = -500; continue; }
        l[0] = e.x - 10 * x[2].x - OX; l[1] = e.y - 10 * x[2].y - OY; l[2] = e.z - 10 * x[2].z; for (int j = 0; j < 3; j++) { V3 a = x[j]; f32 k = j == 0 ? 1 / n : j == 1 ? 1 / h : 1; q[3 * j] = a.x * k; q[3 * j + 1] = a.y * k; q[3 * j + 2] = a.z * k; } q[9] = q[10] = q[11] = 0; s[0] = s[1] = s[2] = 1;
        static u64 ref; static char nn[32]; ref = hplate[i].motion; if (hplate[i].n != dots.copy[i].n) { hplate[i].n = dots.copy[i].n; cp(nn, dots.copy[i].name, 32); call(c, F_PLAY, 3, (u64[]){hplate[i].anim, P(&ref), P(nn)}); } call(c, F_SETFRAME, 2, (u64[]){hplate[i].anim, fl(dots.copy[i].frame)});
        u64 in = AT(hplate[i].anim, 0, u64), t = in ? AT(in, 2120, u64) : 0; for (int j = 0; t && j < AT(t, 104, int) && j < 8; j++) { u64 z = AT(t, 112 + 8 * j, u64); if (z) AT(z, 80, f32) = 0; } call(c, F_UPDATE, 1, (u64[]){hplate[i].anim}); call(c, F_WORLD, 1, (u64[]){hplate[i].model}); } }
