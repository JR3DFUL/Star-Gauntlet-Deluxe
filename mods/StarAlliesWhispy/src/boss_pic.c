/* boss_pic.c : pictures of a boss whose files keep Star Allies' own names: gfx/StarAllies/<path of his model>. Which model, which part of the file and which motion file: what his scripts say (ModelDesc). Included by star_whispy.c.
   A motion file that has the model's own name lies beside it as <name>Motion. */
static int sa_file(const char *p) { for (int i = 0; SA_FILES[i]; i++) if (s_eq(SA_FILES[i], p)) return 1; return 0; }
static u64 sa_open(Ctx *c, const char *p) { static char f[96]; if (!sa_file(p)) return 0; cat(f, "StarAllies/", p, 96); return file_of(c, the_boss, f); }
static int pic_edit;      /* the next picture can have its bones turned from outside (useNodeLocalMatrix): those are kept apart from the others */
static int pic_from(Ctx *c, Pic *p, const char *path, const char *entry, const char *motion, int slots, int mem) {
    static char file[96], mo[96], name[48], key[32]; cp(name, entry && entry[0] ? entry : "TopL", 48); { char w[160]; cat(w, path, "|", 160); cat(w, w, name, 160); if (pic_edit) cat(w, w, slots ? "|2" : "|1", 160); u32 h = vm_hash(w); key[0] = '#'; for (int i = 0; i < 8; i++) key[1 + i] = "0123456789abcdef"[h >> (28 - 4 * i) & 15]; key[9] = 0; }
    p->pre[0] = 0; p->sa = 1; for (int i = 0; i < nspare; i++) if (!spare[i].busy && s_eq(spare[i].name, key)) { spare[i].busy = 1; p->loc = spare[i].loc; p->model = spare[i].model; p->anim = spare[i].anim; goto got; }
    if (nspare >= NSPARE) return 0; u64 f = sa_open(c, path); if (!f) { api->log("star: file not loaded: %s\n", path); return 0; }
    static V3 zero; u64 r = call(c, F_RECIPE, 0, 0); call(c, F_ENTRY, 2, (u64[]){r, P(name)}); call(c, F_SLOTS, 2, (u64[]){r, (u64)(1 + slots)}); if (mem > 0) call(c, F_ANIMMEM, 2, (u64[]){r, (u64)mem}); if (pic_edit) call(c, F_NODEMTX, 2, (u64[]){r, 1}); static u64 ref; ref = f;
    p->loc = call(c, F_LOC, 1, (u64[]){P(&zero)}); p->model = call(c, F_MODEL, 3, (u64[]){r, P(&ref), p->loc}); p->anim = call(c, F_ANIM, 1, (u64[]){p->model});
    { Spare *s = &spare[nspare++]; m_set(s, 0, sizeof *s); s->loc = p->loc; s->model = p->model; s->anim = p->anim; s->busy = 1; cp(s->name, key, 32); colours(c, s); s->npar = 0; } static int n; if (n++ < 60) api->log("star: picture %s of %s, %d in all %s\n", name, path, nspare, key);
got: cp(file, path, 96); cp(mo, motion && motion[0] ? motion : path, 96); if (s_eq(mo, path)) cat(mo, mo, "Motion", 96); p->motion = 0; if (sa_file(mo)) { static char a[96], b[96]; cat(a, "StarAllies/", mo, 96); cat(b, "StarAllies/", file, 96); p->motion = motion_of(c, the_boss, a, b); }
    p->shown[0] = 0; p->eye = p->eye2 = 0; p->started = 0; p->nplay = 0; tint(c, p, 0, 0, 0, 0); for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) for (int j = 0; j < spare[i].npar; j++) { if (!spare[i].par[j].ref[1]) continue; spare[i].par[j].now = spare[i].par[j].def; if (spare[i].par[j].vec > 1) set_some(spare[i].par[j].ref, spare[i].par[j].d, HOWMANY(spare[i].par[j].vec)); else set_number(spare[i].par[j].ref, spare[i].par[j].def); } return p->model != 0;
}
/* the numbers and colours his scripts have set (G3D.ShaderParamRef; HOWMANY in sa_host.h), looked up in the model the first time one is set */
static void sa_values(Ctx *c, Pic *p, Obj *o) { Spare *s = 0; for (int i = 0; i < nspare; i++) if (spare[i].model == p->model) s = &spare[i]; if (!s) return; const char *n, *mt; f32 v[4]; int what;
    for (int k = 0; (n = sa_material2(o, k, &mt, v, &what)); k++) { if (!what) continue; int j = 0; while (j < s->npar && !(s_eq(s->par[j].name, n) && s->par[j].mat && s_eq(s->par[j].mat, mt))) j++;
        if (j == s->npar) { static u64 out[3], mat[2]; u64 g = s->model + 48; int nm = AT(g, 242, u16), hit = 0, named = 0; static char pn[32]; cp(pn, n, 32); for (int i = 0; i < nm; i++) named |= s_eq(mat_name(g, i), mt); for (int i = 0; i < nm && s->npar < NPAR; i++) { if (named && !s_eq(mat_name(g, i), mt)) continue; out[0] = out[1] = out[2] = 0; mat[0] = g; mat[1] = AT(g, 264, u64) + 128 * (u64)i; plain(c, F_FINDCOL, P(out), P(mat), P(pn)); if (!out[0] || !out[1]) continue;
                int z = s->npar++; s->par[z].name = n; s->par[z].mat = mt; for (int q = 0; q < 3; q++) s->par[z].ref[q] = out[q]; u64 q = AT(AT(out[1], 0, u64), 80, u64) + 32 * (u64)(int)out[2]; f32 *was = &AT(AT(out[1], 72, u64) + AT(q, 18, u16), 0, f32); s->par[z].vec = what; for (int e = 0; e < (HOWMANY(what)); e++) s->par[z].d[e] = was[e]; s->par[z].def = s->par[z].now = was[0]; hit++; }
            static int told; if (told++ < 40) api->log("star: %d %s: his number %s of %s is in %d materials%s\n", frames_, s->name, n, mt, hit, named ? "" : ", none of that name"); if (!hit) { if (s->npar < NPAR) { s->par[s->npar].name = n; s->par[s->npar].mat = mt; s->par[s->npar++].ref[1] = 0; } continue; } }
        for (; j < s->npar; j++) if (s_eq(s->par[j].name, n) && s->par[j].mat && s_eq(s->par[j].mat, mt) && s->par[j].ref[1]) { if (what > 1) set_some(s->par[j].ref, v, HOWMANY(what)); else if (s->par[j].now != v[0]) { s->par[j].now = v[0]; set_number(s->par[j].ref, v[0]); } } } }
/* a thing's own pictures: 1 made, 0 it has none */
static void not_listed(const char *p); static int sa_picture(Ctx *c, Pic *p, Obj *o) { if (o->model_path[0] && !sa_file(o->model_path) && has(o->model_path, "/")) not_listed(o->model_path); if (!o->model_path[0] || !sa_file(o->model_path) || (pic_edit = swing_of(o, 0) != 0, !pic_from(c, p, o->model_path, o->entry, o->anim_path, o->sub_slots, o->anim_mem))) return pic_edit = 0; pic_edit = 0; parts(p, o, 1); return 1; }
static void sa_play(Ctx *c, Pic *p, const char *anim, int nplay, f32 frame, f32 blend) { if (!anim[0] || !p->motion) return;
    if (!s_eq(anim, p->shown) || nplay != p->nplay) { p->nplay = nplay; cp(p->shown, anim, 96); static u64 ref; ref = p->motion; static char nn[96]; cp(nn, anim, 96); if (blend > 0 && p->started) call(c, F_PLAYB, 4, (u64[]){p->anim, P(&ref), P(nn), fl(blend)}); else call(c, F_PLAY, 3, (u64[]){p->anim, P(&ref), P(nn)}); p->started = 1; }
    call(c, F_SETFRAME, 2, (u64[]){p->anim, fl(frame)}); }
/* a second and a third animation on some of the bones (GObj.Anim.playSub with slot 1 and 2) */
typedef struct { int on; f32 frame, len; const char *name; const int *node; int n; } Eye;
static void sa_part(Ctx *c, Pic *p, Obj *o, int slot, const Eye *e, int *was) { if (!p->motion) return; if (e->on != *was) { *was = e->on; if (!e->on) call(c, F_SUBCLEAR, 2, (u64[]){p->anim, (u64)(slot - 1)}); else { static u64 ref; ref = p->motion; static char nn[96], b[8][48]; cp(nn, e->name, 96); int n = 0; for (int i = 0; i < e->n && i < 8; i++) { const char *q = node_name(e->node[i] >= 1000 ? (Node){o, -1, e->node[i] - 1000} : (Node){o, e->node[i], 0}); if (q) cp(b[n++], q, 48); }
            static int told; if (told++ < 30) api->log("star: %d own animation %s on %s (slot %d), %d frames\n", frames_, nn, n ? b[0] : "-", slot, (int)e->len); if (n) call(c, F_SUB, 5, (u64[]){p->anim, (u64)slot, P(&ref), P(nn), P(b[0])}); for (int i = 1; i < n; i++) call(c, F_SUBBIND, 3, (u64[]){p->anim, (u64)slot, P(b[i])}); } }
    if (e->on) call(c, F_SUBFRAME, 3, (u64[]){p->anim, (u64)(slot - 1), fl(e->frame)}); }
/* a bone turned by hand (G3D.NodeRef.editorSetRotate): the bone and all that hangs on it, in the finished places of the bones */
static int inv3(const f32 *m, f32 r[3][3]) { f32 a = m[0], b = m[1], d = m[2], e = m[4], f = m[5], g = m[6], h = m[8], i = m[9], j = m[10], t = a * (f * j - g * i) - b * (e * j - g * h) + d * (e * i - f * h); if (t == 0) return 0; t = 1 / t;
    r[0][0] = (f * j - g * i) * t; r[0][1] = (d * i - b * j) * t; r[0][2] = (b * g - d * f) * t; r[1][0] = (g * h - e * j) * t; r[1][1] = (a * j - d * h) * t; r[1][2] = (d * e - a * g) * t; r[2][0] = (e * i - f * h) * t; r[2][1] = (b * h - a * i) * t; r[2][2] = (a * f - b * e) * t; return 1; }
static void sa_turn_bone(Ctx *c, Pic *p, Obj *o) {
    const char *n = node_name((Node){o, (o->node_dir_on ? o->node_dir_on : o->node_deg_on) - 1, 0}); Skel *s = skel_of(o); u64 mt = peek(peek(p->model + 48 + 248) + 32), got; if (!n || !s || !mt) return; int b = skel_bone(s, n), pa = b < 0 ? -1 : *(short *)(s->bone + 76 * b + 32); if (pa < 0 || s->nb > BN) return;
    static short no[64][BN]; int si = (int)(s - skels); static u8 known[64]; if (!known[si]) { known[si] = 1; int miss = 0; for (int i = 0; i < s->nb; i++) { u64 ref[2] = {0}; no[si][i] = fx_node_(c, p, (const char *)s->bone + 76 * i, ref) == 1 ? (short)ref[1] : -1; miss += no[si][i] < 0; } api->log("star: bones of %s in the picture: %d of %d\n", s->path, s->nb - miss, s->nb); }
    f32 B[16], A[16], r[3][3], L[3], N[3][3], M[3][3]; if (no[si][b] < 0 || no[si][pa] < 0 || !ReadProcessMemory((void *)-1, (void *)(mt + 64 * (u64)no[si][b]), B, 64, &got) || !ReadProcessMemory((void *)-1, (void *)(mt + 64 * (u64)no[si][pa]), A, 64, &got) || !inv3(A, r)) return;
    f32 R0[3][3]; for (int i = 0; i < 3; i++) { f32 q[3]; for (int j = 0; j < 3; j++) q[j] = B[4 * i] * r[0][j] + B[4 * i + 1] * r[1][j] + B[4 * i + 2] * r[2][j]; L[i] = sq(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]); for (int j = 0; j < 3; j++) R0[i][j] = q[j] / (L[i] > 0 ? L[i] : 1); }      /* its own size */
    V3 f = o->node_dir[0], u = o->node_dir[1], x = {u.y * f.z - u.z * f.y, u.z * f.x - u.x * f.z, u.x * f.y - u.y * f.x}; f32 D[3][3] = {{x.x, x.y, x.z}, {u.x, u.y, u.z}, {f.x, f.y, f.z}}; if (!o->node_dir_on) { f32 e[3][3]; deg_m(o->node_deg, e); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) D[i][j] = e[0][i] * R0[0][j] + e[1][i] * R0[1][j] + e[2][i] * R0[2][j]; }
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) N[i][j] = L[i] * (D[i][0] * A[j] + D[i][1] * A[4 + j] + D[i][2] * A[8 + j]); if (!inv3(B, r)) return;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) M[i][j] = r[i][0] * N[0][j] + r[i][1] * N[1][j] + r[i][2] * N[2][j];
    for (int k = 0; k < s->nb; k++) { int z = k; while (z >= 0 && z != b) z = *(short *)(s->bone + 76 * z + 32); if (z != b || no[si][k] < 0) continue; f32 w[16], v[16]; u64 at = mt + 64 * (u64)no[si][k]; if (!ReadProcessMemory((void *)-1, (void *)at, w, 64, &got)) continue; m_cpy(v, w, 64); for (int i = 12; i < 15; i++) w[i] -= B[i];
        for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++) v[4 * i + j] = w[4 * i] * M[0][j] + w[4 * i + 1] * M[1][j] + w[4 * i + 2] * M[2][j]; for (int i = 12; i < 15; i++) v[i] += B[i]; m_cpy((void *)at, v, 64); } }
static void sa_still(Pic *p) { if (!p->started) return; u64 in = AT(p->anim, 0, u64), l = in ? AT(in, 2120, u64) : 0; for (int i = 0; l && i < AT(l, 104, int) && i < 8; i++) { u64 q = AT(l, 112 + 8 * i, u64); if (q) AT(q, 80, f32) = 0; } }      /* our side steps the frames */
/* models that belong to no character: what a gimmick's script makes, plays and places itself (Scn.Step.Gimmick.Model), one or many of the same */
/* Deluxe's models have the same table for it as Star Allies' (4fad8, 4fc38): per bone a size, three axes, a place, which of them count, and whether they come on top of the animation or instead of it */
static int gm_edited(GModel *m) { for (int i = 0; i < 96; i++) if (bedit[i].g == m && bedit[i].gen == m->gen) return 1; return 0; }
static void gm_edits(Ctx *c, Pic *p, GModel *m) {
    Swing *sw = swing_of(m, 0); if (sw && !sw->d.n) sw = 0; u64 ed = 0; for (int i = -1; i < 96; i++) { BoneEdit *e = i < 0 ? 0 : &bedit[i]; if (e && (e->g != m || e->gen != m->gen)) continue; u64 ref[2] = {0};
        if (!e) { if (fx_node_(c, p, "TopL", ref) == 0) return; ed = peek(ref[0] + 448); if (!ed || !peek(ed + 24)) { static int t; if (t++ < 10) api->log("star: %s has no table for turned bones\n", m->path); return; } int n = AT(ed, 44, int); u64 l = AT(ed, 48, u64); for (int k = 0; k < n && k < 512; k++) { u64 q = AT(l, 16 * k + 8, u64); if (!q || (sw && dyna_has(&sw->d, AT(l, 16 * k, int)))) continue; static const f32 unit[15] = {1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}; m_cpy((void *)q, unit, 60); AT(q, 64, int) = 0; } continue; }
        if (fx_node_(c, p, e->bone, ref) != 1) { static int t; if (t++ < 20) api->log("star: bone %s of %s not in the picture\n", e->bone, m->path); continue; }
        int no = (int)ref[1], n = AT(ed, 44, int), k = 0; u64 l = AT(ed, 48, u64), q = AT(ed, 24, u64) + 68 * (u64)no; while (k < n && AT(l, 16 * k, int) != no) k++; if (k == n) { if (n >= AT(ed, 40, int)) continue; AT(l, 16 * n, int) = no; AT(l, 16 * n + 8, u64) = q; AT(ed, 44, int) = n + 1; }
        AT(q, 0, V3) = e->s; for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) AT(q, 12 + 12 * a + 4 * b, f32) = e->r[b][a]; AT(q, 48, V3) = e->t; AT(q, 60, u32) |= 0xf000000; AT(q, 64, int) = e->instead ? 1 : 0; } }
/* the second place for an animation (HeavyModel.play(1, ...)): the model file's own animation of its materials, on top of the first */
static void gm_second(Ctx *c, Pic *p, GModel *m) { if (m->son != p->eye) { p->eye = m->son; if (!m->son) call(c, F_SUBCLEAR, 2, (u64[]){p->anim, 0}); else { static u64 ref; ref = sa_open(c, m->path); static char nn[96], b[48]; cp(nn, m->sub, 96); cp(b, "TopL", 48); if (ref) call(c, F_SUB, 5, (u64[]){p->anim, 1, P(&ref), P(nn), P(b)}); api->log("star: %d second animation %s on %s\n", frames_, nn, m->path); } }
    if (m->son) call(c, F_SUBFRAME, 3, (u64[]){p->anim, 0, fl(m->sframe)}); }
#define NGPIC 512
static struct { Pic p; int g, i, gen, on, edit; } roompic[NGPIC]; static int roompic_top;
static u64 gm_shown_as(void *g) { int k = (int)((GModel *)g - gmodels); if (k < 0 || k >= NGM) return 0; for (int i = 0; i < roompic_top; i++) if (roompic[i].p.id && roompic[i].g == k && !roompic[i].i && roompic[i].gen == gmodels[k].gen && !roompic[i].p.bad) return roompic[i].p.model; return 0; }
static void gpics_reset(void) { for (int i = 0; i < NGPIC; i++) m_set(&roompic[i], 0, sizeof roompic[i]); roompic_top = 0; }
static void not_listed(const char *p) { static char told[48][96]; static int n; if (has(p, "EffectLocator") || has(p, "StarFinalLocator") || has(p, "/BossCommon/DropStar")) return; /* a place for effects, smaller than a hundredth of a field in the original; the stars are drawn from the weapons' file (star_whispy.c: known) */ for (int i = 0; i < n; i++) if (s_eq(told[i], p)) return; if (n < 48) { cp(told[n++], p, 96); api->log("star: NOT ON THE LIST, so never seen: %s\n", p); } }
static void gm_parts(Pic *p, GModel *m) { static Obj o; m_cpy(o.no_mesh, m->no_mesh, sizeof o.no_mesh); parts(p, &o, 0); }
static void gpics(Ctx *c) {
    for (int k = 0; k < roompic_top; k++) roompic[k].on = 0;
    for (int g = 0; g < NGM; g++) { GModel *m = &gmodels[g]; if (!m->live) continue; if (!sa_file(m->path)) { if (m->path[0]) not_listed(m->path); continue; } int n = m->many ? m->ninst : 1; if (!m->visible || !gm_drawn(m)) n = 0;
        for (int i = 0; i < n; i++) { int k = 0, e = -1; for (; k < roompic_top; k++) { if (roompic[k].p.id && roompic[k].g == g && roompic[k].i == i && roompic[k].gen == m->gen) break; if (!roompic[k].p.id && e < 0) e = k; }
            if (k == roompic_top) { if (e >= 0) k = e; else if (roompic_top < NGPIC) roompic_top++; else break; m_set(&roompic[k], 0, sizeof roompic[k]); roompic[k].g = g; roompic[k].i = i; roompic[k].gen = m->gen; roompic[k].p.id = 1; pic_edit = roompic[k].edit = !m->many && (m->son || gm_edited(m)); roompic[k].p.bad = !pic_from(c, &roompic[k].p, m->path, m->entry, m->motion, roompic[k].edit, 0); pic_edit = 0; }
            roompic[k].on = 1; Pic *p = &roompic[k].p; if (p->bad) continue; if (!roompic[k].edit && !m->many && (m->son || gm_edited(m) || swing_of(m, 0))) { drop(p); m_set(p, 0, sizeof *p); p->id = 1; pic_edit = roompic[k].edit = 1; p->bad = !pic_from(c, p, m->path, m->entry, m->motion, 1, 0); pic_edit = 0; if (p->bad) continue; }      /* now it needs the table for turned bones */ const f32 *x = m->many ? m->inst[i] : &m->m[0][0]; f32 *q = &AT(p->model, 4608, f32), *s = &AT(p->model, 4656, f32), *l = &AT(p->loc, 32, f32), z[3]; V3 a = m->scale, b = m->mscale;
            for (int j = 0; j < 3; j++) { z[j] = sq(x[j] * x[j] + x[4 + j] * x[4 + j] + x[8 + j] * x[8 + j]); f32 y = z[j] > 1e-5f ? 1 / z[j] : 0; q[3 * j] = x[j] * y; q[3 * j + 1] = x[4 + j] * y; q[3 * j + 2] = x[8 + j] * y; }
            q[9] = q[10] = q[11] = 0; s[0] = z[0] * a.x * b.x; s[1] = z[1] * a.y * b.y; s[2] = z[2] * a.z * b.z; l[3] = l[0]; l[4] = l[1]; l[5] = l[2]; l[0] = x[3] - OX; l[1] = x[7] - OY; l[2] = x[11];
            if (!m->anim[0] && p->started) { call(c, F_ANIMCLEAR, 1, (u64[]){p->anim}); p->started = 0; p->shown[0] = 0; } sa_play(c, p, m->anim, m->changed, m->frame, m->blend); if (roompic[k].edit) gm_edits(c, p, m), gm_second(c, p, m); gm_parts(p, m); sa_values(c, p, (Obj *)m); sa_still(p); call(c, F_UPDATE, 1, (u64[]){p->anim}); call(c, F_WORLD, 1, (u64[]){p->model}); if (roompic[k].edit) swing_draw(c, p, m, 0); } }
    for (int k = 0; k < roompic_top; k++) if (roompic[k].p.id && !roompic[k].on) { int g = roompic[k].g; if (gmodels[g].live && gmodels[g].gen == roompic[k].gen) continue;      /* only not seen just now */ if (!roompic[k].p.bad) drop(&roompic[k].p); roompic[k].p.id = 0; } }
/* one of his things, after its place and size are written into the picture */
static void sa_draw(Ctx *c, Pic *p, Obj *o) { sa_play(c, p, o->anim_name, o->nplay, o->frame, o->blend); Eye e = {o->eye.on, o->eye.frame, o->eye.len, o->eye.name, o->eye.node, o->eye.n}, g = {o->eye2.on, o->eye2.frame, o->eye2.len, o->eye2.name, o->eye2.node, o->eye2.n}; sa_part(c, p, o, 1, &e, &p->eye); sa_part(c, p, o, 2, &g, &p->eye2); parts(p, o, 0); sa_values(c, p, o); }
/* ---- what Kirby's blows and Deluxe's own boss body have to do with it: the one contact object of Deluxe's boss takes the places of all the bodies his scripts let be struck. Shapes of the game are a line with a thickness (0x794008), his boxes are boxes: a box as wide as w and as high as h is a line of w - h with the thickness h / 2 */
enum { B_CLEAR, B_ADD, NB_ }; static const u32 body_fn[NB_] = {0x7940b4, 0x794008}; static ImportFn bf[NB_]; static void body_through(Ctx *c, void *u) { bf[(int)(u64)u](c); } static int body_made;
static void body_hooks(void) { for (int i = 0; i < NB_; i++) if (!api->hook(G + body_fn[i], body_through, (void *)(u64)i, &bf[i])) api->log("star: body function %d not found\n", i); }
static void bcall(Ctx *c, int k, int n, const u64 *a) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; argb[1] = 0; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; c->x[0] = (u64)&fakep; bf[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
#include "body_own.c"
/* A contact object has room for ten shapes (count at 216 + 88, places from 216 + 96); right behind them, at 216 + 176, lies how many hits it remembers. So never more than ten: of more, those nearest to a player, chosen anew in every frame */
static f32 body_far(f32 x, f32 y, f32 w, f32 h) { f32 best = 1e18f; for (int i = 0; i < nhero && i < 4; i++) { f32 dx = ab(heroes[i].pos.x - OX - x) - w, dy = ab(heroes[i].pos.y + .5f - OY - y) - h; if (dx < 0) dx = 0; if (dy < 0) dy = 0; f32 d = dx * dx + dy * dy; if (d < best) best = d; } return best; }
/* the boxes in which this one can be struck now, as shapes of its contact object */
/* a blow goes through a body in the state Xlu (BodyColl.setStateXlu) as if it were not there: its shapes are not in its way. Without this the hidden doubles of Meta Knight caught what was meant for him */
#define BLOW_PASSES(o) ((o)->through && (o)->invincible > 0)
static void body_put(Ctx *c, Obj *o, u64 cl, int *made) {
    static V2 A[BODY_MAX], B[BODY_MAX]; f32 r[BODY_MAX], away[BODY_MAX]; int n = 0; Box3 hb[32]; int k = o && !BLOW_PASSES(o) ? areas(o, 1, hb) : 0;
    for (int j = 0; j < k; j++) { f32 w = (hb[j].hi.x - hb[j].lo.x) / 2, h = (hb[j].hi.y - hb[j].lo.y) / 2, x = (hb[j].hi.x + hb[j].lo.x) / 2 - OX, y = (hb[j].hi.y + hb[j].lo.y) / 2 - OY, far_ = body_far(x, y, w, h); int m = n;
        if (n < BODY_MAX) n++; else { m = 0; for (int q = 1; q < BODY_MAX; q++) if (away[q] > away[m]) m = q; if (away[m] <= far_) continue; }
        away[m] = far_; r[m] = w < h ? w : h; A[m] = (V2){x - (w > h ? w - h : 0), y - (h > w ? h - w : 0)}; B[m] = (V2){x + (w > h ? w - h : 0), y + (h > w ? h - w : 0)}; }
    if (n != *made) { bcall(c, B_CLEAR, 1, (u64[]){cl}); for (int i = 0; i < n; i++) bcall(c, B_ADD, 6, (u64[]){cl, 0, fl(r[i]), P(&A[i]), P(&B[i]), 0}); static int told; if (told++ < 40) api->log("star: %d %s: %d shapes that can be struck, now %d\n", frames_, o ? o->type + 15 : "nobody", k, AT(cl, 216 + 88, int)); *made = n; }
    for (int i = 0; i < n && i < AT(cl, 216 + 88, int); i++) { u64 q = AT(cl, 216 + 96 + 8 * (u64)i, u64), mt = q ? peek(peek(AT(q, 48, u64) + 248) + 32) : 0; if (!mt) continue; f32 *b = &AT(mt + 64 * (u64)AT(q, 56, int), 48, f32); V2 a = {A[i].x - b[0], A[i].y - b[1]}, z = {B[i].x - b[0], B[i].y - b[1]}; AT(q, 64, V2) = a; AT(q, 72, V2) = z; AT(q, 20, V2) = (V2){z.x - a.x, z.y - a.y}; AT(q, 28, f32) = r[i]; AT(q, 80, u8) = 0; }
    call(c, F_HITONLY, 1, (u64[]){cl});      /* what of him hurts whom he touches is his scripts' to say: strikes() */
}
static void bodies(Ctx *c) {
    u64 cl = peek(the_boss + 1080); if (!cl || !bf[B_ADD]) return; if (frames_ < 3) body_made = -1; Obj *first = 0; int all = 0;
#ifdef TENTEST      /* test builds only: his juniors do not fall, and another one is made as his last one was while fewer than sixteen can be struck */
    static int ten_all, ten_over, ten_on; if (frames_ < 3) ten_over = ten_on = 0; for (int i = 0; i < 96; i++) if (pool_o[i].live && !pool_o[i].dying && has(pool_o[i].type, "PonKonJr") && pool_o[i].hp > 0 && pool_o[i].hp < 500) pool_o[i].hp = 1000;
    if (ten_jr.cat && frames_ % 20 == 0 && ten_all < 16) sa_create(ten_jr.cat, ten_jr.kind, ten_jr.var, ten_jr.x3, ten_jr.right, ten_jr.pos, ten_jr.target);
    if (frames_ > 3) { ten_on++; ten_over += ten_all > BODY_MAX; if (frames_ % 30 == 0) api->log("ten: step %d: %d things can be struck, each with a contact object of its own; more than ten for %d of %d steps, %d players\n", frames_, ten_all, ten_over, ten_on, nhero); }
#endif
    /* the boss himself, or if he is not among them the first that can be struck, has the one of Deluxe's boss */
    for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (o->live && !o->dying && IS_BODY(o) && o->hp_max >= 0 && (o == whispy || !first)) first = o; }
    if (first != own_first) { body_made = -1; own_first = first; if (first) own_lose(c, (int)(first - pool_o)); }
    body_put(c, first, cl, &body_made);
    for (int i = 0; i < 96; i++) { Obj *o = &pool_o[i]; if (o == first || !o->live || o->dying || !IS_BODY(o) || o->hp_max < 0) { own_lose(c, i); continue; } all++; u64 m = own_of(c, i, cl); if (m) body_put(c, o, m, &own_b[i].shapes); }
#ifdef TENTEST
    ten_all = all + (first != 0);
#endif
}
/* the point of its boxes nearest to who strikes */
static V3 body_at(Obj *o, V3 from) { V3 at = from; Box3 hb[32]; int n = areas(o, 1, hb); f32 best = 1e18f;
    for (int k = 0; k < n; k++) { V3 q = {from.x < hb[k].lo.x ? hb[k].lo.x : from.x > hb[k].hi.x ? hb[k].hi.x : from.x, from.y < hb[k].lo.y ? hb[k].lo.y : from.y > hb[k].hi.y ? hb[k].hi.y : from.y, 0}; f32 x = q.x - from.x, y = q.y - from.y; if (x * x + y * y < best) best = x * x + y * y, at = q; } return at; }
/* the effects that belong to the room (its file: EffectFileName, Translate, Rotate, Scale) */
static void room_effects(void) {
#ifdef ROOM_FX
    static const struct { const char *set; V3 at; f32 turn, size; } R[] = ROOM_FX; for (int i = 0; i < (int)(sizeof R / sizeof *R); i++) { FxReq *q = fx_ask(1, 0, 0, R[i].at, R[i].size); q->holder = 9; q->set = R[i].set; f32 a = R[i].turn / 57.29578f, s = m_sin(a), k = m_sin(a + 1.570796f), x[9] = {s, 0, k, 0, 1, 0, k, 0, -s}; fx_turn(q, x); }
#endif
}
