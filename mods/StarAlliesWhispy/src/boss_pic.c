/* boss_pic.c : pictures of a boss whose files keep Star Allies' own names: gfx/StarAllies/<path of his model>. Which model, which part of the file and which motion file: what his scripts say (ModelDesc). Included by star_whispy.c.
   A motion file that has the model's own name lies beside it as <name>Motion. */
static int sa_file(const char *p) { for (int i = 0; SA_FILES[i]; i++) if (s_eq(SA_FILES[i], p)) return 1; return 0; }
static u64 sa_open(Ctx *c, const char *p) { static char f[96]; if (!sa_file(p)) return 0; cat(f, "StarAllies/", p, 96); return file_of(c, the_boss, f); }
static int pic_from(Ctx *c, Pic *p, const char *path, const char *entry, const char *motion, int slots, int mem) {
    static char file[96], mo[96], name[48], key[32]; cp(name, entry && entry[0] ? entry : "TopL", 48); { char w[160]; cat(w, path, "|", 160); cat(w, w, name, 160); u32 h = vm_hash(w); key[0] = '#'; for (int i = 0; i < 8; i++) key[1 + i] = "0123456789abcdef"[h >> (28 - 4 * i) & 15]; key[9] = 0; }
    p->pre[0] = 0; p->sa = 1; for (int i = 0; i < nspare; i++) if (!spare[i].busy && s_eq(spare[i].name, key)) { spare[i].busy = 1; p->loc = spare[i].loc; p->model = spare[i].model; p->anim = spare[i].anim; goto got; }
    if (nspare >= NSPARE) return 0; u64 f = sa_open(c, path); if (!f) { api->log("star: file not loaded: %s\n", path); return 0; }
    static V3 zero; u64 r = call(c, F_RECIPE, 0, 0); call(c, F_ENTRY, 2, (u64[]){r, P(name)}); call(c, F_SLOTS, 2, (u64[]){r, (u64)(1 + slots)}); if (mem > 0) call(c, F_ANIMMEM, 2, (u64[]){r, (u64)mem}); static u64 ref; ref = f;
    p->loc = call(c, F_LOC, 1, (u64[]){P(&zero)}); p->model = call(c, F_MODEL, 3, (u64[]){r, P(&ref), p->loc}); p->anim = call(c, F_ANIM, 1, (u64[]){p->model});
    { Spare *s = &spare[nspare++]; m_set(s, 0, sizeof *s); s->loc = p->loc; s->model = p->model; s->anim = p->anim; s->busy = 1; cp(s->name, key, 32); colours(c, s); s->npar = 0; } static int n; if (n++ < 60) api->log("star: picture %s of %s, %d in all\n", name, path, nspare);
got: cp(file, path, 96); cp(mo, motion && motion[0] ? motion : path, 96); if (s_eq(mo, path)) cat(mo, mo, "Motion", 96); p->motion = 0; if (sa_file(mo)) { static char a[96], b[96]; cat(a, "StarAllies/", mo, 96); cat(b, "StarAllies/", file, 96); p->motion = motion_of(c, the_boss, a, b); }
    p->shown[0] = 0; p->eye = p->eye2 = 0; p->started = 0; p->nplay = 0; tint(c, p, 0, 0, 0, 0); for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) for (int j = 0; j < spare[i].npar; j++) { if (!spare[i].par[j].ref[1]) continue; spare[i].par[j].now = spare[i].par[j].def; if (spare[i].par[j].vec) set_three(spare[i].par[j].ref, &spare[i].par[j].d3); else set_number(spare[i].par[j].ref, spare[i].par[j].def); } return p->model != 0;
}
/* the numbers and colours his scripts have set (G3D.ShaderParamRef), looked up in the model the first time one is set */
static void sa_values(Ctx *c, Pic *p, Obj *o) { Spare *s = 0; for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) s = &spare[i]; if (!s) return; const char *n; f32 v; V3 w; int what;
    for (int k = 0; (n = sa_material2(o, k, &v, &w, &what)); k++) { if (!what) continue; int j = 0; while (j < s->npar && !s_eq(s->par[j].name, n)) j++;
        if (j == s->npar) { static u64 out[3], mat[2]; u64 g = s->model + 48; int nm = AT(g, 242, u16), hit = 0; static char pn[32]; cp(pn, n, 32); for (int i = 0; i < nm && s->npar < 24; i++) { out[0] = out[1] = out[2] = 0; mat[0] = g; mat[1] = AT(g, 264, u64) + 128 * (u64)i; plain(c, F_FINDCOL, P(out), P(mat), P(pn)); if (!out[0] || !out[1]) continue;
                int z = s->npar++; s->par[z].name = n; for (int q = 0; q < 3; q++) s->par[z].ref[q] = out[q]; u64 q = AT(AT(out[1], 0, u64), 80, u64) + 32 * (u64)(int)out[2]; s->par[z].def = s->par[z].now = AT(AT(out[1], 72, u64) + AT(q, 18, u16), 0, f32); s->par[z].vec = what == 2; if (what == 2) s->par[z].d3 = AT(AT(out[1], 72, u64) + AT(q, 18, u16), 0, V3); hit++; }
            static int told; if (told++ < 40) api->log("star: %d %s: his number %s is in %d materials\n", frames_, s->name, n, hit); if (!hit) { if (s->npar < 24) { s->par[s->npar].name = n; s->par[s->npar++].ref[1] = 0; } continue; } }
        for (; j < s->npar; j++) if (s_eq(s->par[j].name, n) && s->par[j].ref[1]) { if (what == 2) set_three(s->par[j].ref, &w); else if (s->par[j].now != v) { s->par[j].now = v; set_number(s->par[j].ref, v); } } } }
/* a thing's own pictures: 1 made, 0 it has none */
static int sa_picture(Ctx *c, Pic *p, Obj *o) { if (!o->model_path[0] || !sa_file(o->model_path) || !pic_from(c, p, o->model_path, o->entry, o->anim_path, o->sub_slots, o->anim_mem)) return 0; parts(p, o, 1); return 1; }
static void sa_play(Ctx *c, Pic *p, const char *anim, int nplay, f32 frame, f32 blend) { if (!anim[0] || !p->motion) return;
    if (!s_eq(anim, p->shown) || nplay != p->nplay) { p->nplay = nplay; cp(p->shown, anim, 96); static u64 ref; ref = p->motion; static char nn[96]; cp(nn, anim, 96); if (blend > 0 && p->started) call(c, F_PLAYB, 4, (u64[]){p->anim, P(&ref), P(nn), fl(blend)}); else call(c, F_PLAY, 3, (u64[]){p->anim, P(&ref), P(nn)}); p->started = 1; }
    call(c, F_SETFRAME, 2, (u64[]){p->anim, fl(frame)}); }
/* a second and a third animation on some of the bones (GObj.Anim.playSub with slot 1 and 2) */
typedef struct { int on; f32 frame, len; const char *name; const int *node; int n; } Eye;
static void sa_part(Ctx *c, Pic *p, Obj *o, int slot, const Eye *e, int *was) { if (!p->motion) return; if (e->on != *was) { *was = e->on; if (!e->on) call(c, F_SUBCLEAR, 2, (u64[]){p->anim, (u64)(slot - 1)}); else { static u64 ref; ref = p->motion; static char nn[96], b[8][48]; cp(nn, e->name, 96); int n = 0; for (int i = 0; i < e->n && i < 8; i++) { const char *q = node_name((Node){o, e->node[i], 0}); if (q) cp(b[n++], q, 48); }
            static int told; if (told++ < 30) api->log("star: %d own animation %s on %s (slot %d), %d frames\n", frames_, nn, n ? b[0] : "-", slot, (int)e->len); if (n) call(c, F_SUB, 5, (u64[]){p->anim, (u64)slot, P(&ref), P(nn), P(b[0])}); for (int i = 1; i < n; i++) call(c, F_SUBBIND, 3, (u64[]){p->anim, (u64)slot, P(b[i])}); } }
    if (e->on) call(c, F_SUBFRAME, 3, (u64[]){p->anim, (u64)(slot - 1), fl(e->frame)}); }
/* a bone turned by hand (G3D.NodeRef.editorSetRotate): the bone and all that hangs on it, in the finished places of the bones */
static int inv3(const f32 *m, f32 r[3][3]) { f32 a = m[0], b = m[1], d = m[2], e = m[4], f = m[5], g = m[6], h = m[8], i = m[9], j = m[10], t = a * (f * j - g * i) - b * (e * j - g * h) + d * (e * i - f * h); if (t == 0) return 0; t = 1 / t;
    r[0][0] = (f * j - g * i) * t; r[0][1] = (d * i - b * j) * t; r[0][2] = (b * g - d * f) * t; r[1][0] = (g * h - e * j) * t; r[1][1] = (a * j - d * h) * t; r[1][2] = (d * e - a * g) * t; r[2][0] = (e * i - f * h) * t; r[2][1] = (b * h - a * i) * t; r[2][2] = (a * f - b * e) * t; return 1; }
static void sa_turn_bone(Ctx *c, Pic *p, Obj *o) {
    const char *n = node_name((Node){o, (o->node_dir_on ? o->node_dir_on : o->node_deg_on) - 1, 0}); Skel *s = skel_of(o); u64 mt = peek(peek(p->model + 48 + 248) + 32), got; if (!n || !s || !mt) return; int b = skel_bone(s, n), pa = b < 0 ? -1 : *(short *)(s->bone + 76 * b + 32); if (pa < 0 || s->nb > BN) return;
    static short no[32][BN]; int si = (int)(s - skels); static u8 known[32]; if (!known[si]) { known[si] = 1; int miss = 0; for (int i = 0; i < s->nb; i++) { u64 ref[2] = {0}; no[si][i] = fx_node_(c, p, (const char *)s->bone + 76 * i, ref) == 1 ? (short)ref[1] : -1; miss += no[si][i] < 0; } api->log("star: bones of %s in the picture: %d of %d\n", s->path, s->nb - miss, s->nb); }
    f32 B[16], A[16], r[3][3], L[3], N[3][3], M[3][3]; if (no[si][b] < 0 || no[si][pa] < 0 || !ReadProcessMemory((void *)-1, (void *)(mt + 64 * (u64)no[si][b]), B, 64, &got) || !ReadProcessMemory((void *)-1, (void *)(mt + 64 * (u64)no[si][pa]), A, 64, &got) || !inv3(A, r)) return;
    f32 R0[3][3]; for (int i = 0; i < 3; i++) { f32 q[3]; for (int j = 0; j < 3; j++) q[j] = B[4 * i] * r[0][j] + B[4 * i + 1] * r[1][j] + B[4 * i + 2] * r[2][j]; L[i] = sq(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]); for (int j = 0; j < 3; j++) R0[i][j] = q[j] / (L[i] > 0 ? L[i] : 1); }      /* its own size */
    V3 f = o->node_dir[0], u = o->node_dir[1], x = {u.y * f.z - u.z * f.y, u.z * f.x - u.x * f.z, u.x * f.y - u.y * f.x}; f32 D[3][3] = {{x.x, x.y, x.z}, {u.x, u.y, u.z}, {f.x, f.y, f.z}}; if (!o->node_dir_on) { f32 e[3][3]; deg_m(o->node_deg, e); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) D[i][j] = e[0][i] * R0[0][j] + e[1][i] * R0[1][j] + e[2][i] * R0[2][j]; }
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) N[i][j] = L[i] * (D[i][0] * A[j] + D[i][1] * A[4 + j] + D[i][2] * A[8 + j]); if (!inv3(B, r)) return;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) M[i][j] = r[i][0] * N[0][j] + r[i][1] * N[1][j] + r[i][2] * N[2][j];
    for (int k = 0; k < s->nb; k++) { int z = k; while (z >= 0 && z != b) z = *(short *)(s->bone + 76 * z + 32); if (z != b || no[si][k] < 0) continue; f32 w[16], v[16]; u64 at = mt + 64 * (u64)no[si][k]; if (!ReadProcessMemory((void *)-1, (void *)at, w, 64, &got)) continue; m_cpy(v, w, 64); for (int i = 12; i < 15; i++) w[i] -= B[i];
        for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++) v[4 * i + j] = w[4 * i] * M[0][j] + w[4 * i + 1] * M[1][j] + w[4 * i + 2] * M[2][j]; for (int i = 12; i < 15; i++) v[i] += B[i]; m_cpy((void *)at, v, 64); } }
static void sa_still(Pic *p) { if (!p->started) return; u64 in = AT(p->anim, 0, u64), l = in ? AT(in, 2120, u64) : 0; for (int i = 0; l && i < AT(l, 104, int) && i < 8; i++) { u64 q = AT(l, 112 + 8 * i, u64); if (q) AT(q, 80, f32) = 0; } }      /* our side steps the frames */
/* models that belong to no character: what a gimmick's script makes, plays and places itself (Scn.Step.Gimmick.Model), one or many of the same */
#define NGPIC 512
static struct { Pic p; int g, i, gen, on; } roompic[NGPIC]; static int roompic_top;
static void gpics_reset(void) { for (int i = 0; i < NGPIC; i++) m_set(&roompic[i], 0, sizeof roompic[i]); roompic_top = 0; }
static void gpics(Ctx *c) {
    for (int k = 0; k < roompic_top; k++) roompic[k].on = 0;
    for (int g = 0; g < NGM; g++) { GModel *m = &gmodels[g]; if (!m->live || !sa_file(m->path)) continue; int n = m->many ? m->ninst : 1; if (!m->visible) n = 0;
        for (int i = 0; i < n; i++) { int k = 0, e = -1; for (; k < roompic_top; k++) { if (roompic[k].p.id && roompic[k].g == g && roompic[k].i == i && roompic[k].gen == m->gen) break; if (!roompic[k].p.id && e < 0) e = k; }
            if (k == roompic_top) { if (e >= 0) k = e; else if (roompic_top < NGPIC) roompic_top++; else break; m_set(&roompic[k], 0, sizeof roompic[k]); roompic[k].g = g; roompic[k].i = i; roompic[k].gen = m->gen; roompic[k].p.id = 1; roompic[k].p.bad = !pic_from(c, &roompic[k].p, m->path, m->entry, m->motion, 0, 0); }
            roompic[k].on = 1; Pic *p = &roompic[k].p; if (p->bad) continue; const f32 *x = m->many ? m->inst[i] : &m->m[0][0]; f32 *q = &AT(p->model, 4608, f32), *s = &AT(p->model, 4656, f32), *l = &AT(p->loc, 32, f32), z[3]; V3 a = m->scale, b = m->mscale;
            for (int j = 0; j < 3; j++) { z[j] = sq(x[j] * x[j] + x[4 + j] * x[4 + j] + x[8 + j] * x[8 + j]); f32 y = z[j] > 1e-5f ? 1 / z[j] : 0; q[3 * j] = x[j] * y; q[3 * j + 1] = x[4 + j] * y; q[3 * j + 2] = x[8 + j] * y; }
            q[9] = q[10] = q[11] = 0; s[0] = z[0] * a.x * b.x; s[1] = z[1] * a.y * b.y; s[2] = z[2] * a.z * b.z; l[3] = l[0]; l[4] = l[1]; l[5] = l[2]; l[0] = x[3] - OX; l[1] = x[7] - OY; l[2] = x[11];
            sa_play(c, p, m->anim, m->changed, m->frame, 0); sa_values(c, p, (Obj *)m); sa_still(p); call(c, F_UPDATE, 1, (u64[]){p->anim}); call(c, F_WORLD, 1, (u64[]){p->model}); } }
    for (int k = 0; k < roompic_top; k++) if (roompic[k].p.id && !roompic[k].on) { int g = roompic[k].g; if (gmodels[g].live && gmodels[g].gen == roompic[k].gen) continue;      /* only not seen just now */ if (!roompic[k].p.bad) drop(&roompic[k].p); roompic[k].p.id = 0; } }
/* one of his things, after its place and size are written into the picture */
static void sa_draw(Ctx *c, Pic *p, Obj *o) { sa_play(c, p, o->anim_name, o->nplay, o->frame, o->blend); Eye e = {o->eye.on, o->eye.frame, o->eye.len, o->eye.name, o->eye.node, o->eye.n}, g = {o->eye2.on, o->eye2.frame, o->eye2.len, o->eye2.name, o->eye2.node, o->eye2.n}; sa_part(c, p, o, 1, &e, &p->eye); sa_part(c, p, o, 2, &g, &p->eye2); parts(p, o, 0); sa_values(c, p, o); }
/* ---- what Kirby's blows and Deluxe's own boss body have to do with it: the one contact object of Deluxe's boss takes the places of all the bodies his scripts let be struck. Shapes of the game are a line with a thickness (0x794008), his boxes are boxes: a box as wide as w and as high as h is a line of w - h with the thickness h / 2 */
enum { B_CLEAR, B_ADD, NB_ }; static const u32 body_at[NB_] = {0x7940b4, 0x794008}; static ImportFn bf[NB_]; static void body_through(Ctx *c, void *u) { bf[(int)(u64)u](c); } static int body_made;
static void body_hooks(void) { for (int i = 0; i < NB_; i++) if (!api->hook(G + body_at[i], body_through, (void *)(u64)i, &bf[i])) api->log("star: body function %d not found\n", i); }
static void bcall(Ctx *c, int k, int n, const u64 *a) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; argb[1] = 0; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; c->x[0] = (u64)&fakep; bf[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static void bodies(Ctx *c) {
    u64 cl = peek(the_boss + 1080); if (!cl || !bf[B_ADD]) return; if (frames_ < 3) body_made = -1; static V2 A[16], B[16]; f32 r[16]; int n = 0;
    for (int i = 0; i < 96 && n < 16; i++) { Obj *o = &pool_o[i]; Box3 hb[32]; if (!o->live || o->dying || !has(o->type, BOSS_BODY) || o->hp_max < 0) continue; int k = areas(o, 1, hb); for (int j = 0; j < k && n < 16; j++) { f32 w = (hb[j].hi.x - hb[j].lo.x) / 2, h = (hb[j].hi.y - hb[j].lo.y) / 2, x = (hb[j].hi.x + hb[j].lo.x) / 2 - OX, y = (hb[j].hi.y + hb[j].lo.y) / 2 - OY; r[n] = w < h ? w : h; A[n] = (V2){x - (w > h ? w - h : 0), y - (h > w ? h - w : 0)}; B[n++] = (V2){x + (w > h ? w - h : 0), y + (h > w ? h - w : 0)}; } }
    if (n != body_made) { bcall(c, B_CLEAR, 1, (u64[]){cl}); for (int i = 0; i < n; i++) bcall(c, B_ADD, 6, (u64[]){cl, 0, fl(r[i]), P(&A[i]), P(&B[i]), 0}); static int told; if (told++ < 40) api->log("star: %d his bodies that can be struck: %d, shapes now %d\n", frames_, n, AT(cl, 216 + 88, int)); body_made = n; }
    for (int i = 0; i < n && i < AT(cl, 216 + 88, int); i++) { u64 q = AT(cl, 216 + 96 + 8 * (u64)i, u64), mt = q ? peek(peek(AT(q, 48, u64) + 248) + 32) : 0; if (!mt) continue; f32 *b = &AT(mt + 64 * (u64)AT(q, 56, int), 48, f32); V2 a = {A[i].x - b[0], A[i].y - b[1]}, z = {B[i].x - b[0], B[i].y - b[1]}; AT(q, 64, V2) = a; AT(q, 72, V2) = z; AT(q, 20, V2) = (V2){z.x - a.x, z.y - a.y}; AT(q, 28, f32) = r[i]; AT(q, 80, u8) = 0; }
    call(c, F_HITONLY, 1, (u64[]){cl});      /* what of him hurts whom he touches is his scripts' to say: strikes() */
}
/* the one the blow has reached: the nearest to him who struck */
static Obj *body_near(V3 from, V3 *at) {      /* the body the blow meets: the one whose shape is nearest to who strikes; the hit sits on that shape's nearest point */
    Obj *b = 0; f32 best = 1e9f; for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; Box3 hb[32]; int n; if (!o->live || o->dying || !has(o->type, BOSS_BODY) || !(n = areas(o, 1, hb))) continue;
        for (int k = 0; k < n; k++) { V3 p = {from.x < hb[k].lo.x ? hb[k].lo.x : from.x > hb[k].hi.x ? hb[k].hi.x : from.x, from.y < hb[k].lo.y ? hb[k].lo.y : from.y > hb[k].hi.y ? hb[k].hi.y : from.y, 0}; f32 x = p.x - from.x, y = p.y - from.y, d = x * x + y * y; if (d < best) best = d, b = o, *at = p; } } return b; }
/* the effects that belong to the room (its file: EffectFileName, Translate, Rotate, Scale) */
static void room_effects(void) {
#ifdef ROOM_FX
    static const struct { const char *set; V3 at; f32 turn, size; } R[] = ROOM_FX; for (int i = 0; i < (int)(sizeof R / sizeof *R); i++) { FxReq *q = fx_ask(1, 0, 0, R[i].at, R[i].size); q->holder = 9; q->set = R[i].set; f32 a = R[i].turn / 57.29578f, s = m_sin(a), k = m_sin(a + 1.570796f), x[9] = {s, 0, k, 0, 1, 0, k, 0, -s}; fx_turn(q, x); }
#endif
}
