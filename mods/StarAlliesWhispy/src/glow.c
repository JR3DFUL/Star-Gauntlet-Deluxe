/* the light each drop star carries: a second, unseen model on the star (its material is a point light) */
typedef struct { int id; u64 loc, model, anim; } Glow; static Glow glow[96]; static struct { u64 loc, model, anim; int busy; } glows[96]; static int nglow;
static void glow_reset(void) { nglow = 0; for (int i = 0; i < 96; i++) glow[i] = (Glow){0}; }
static void glow_step(Ctx *c, int i, Obj *o, f32 sc) {
    Glow *g = &glow[i]; int on = o->live && has(o->type, "DropStar"); if (g->id && (!on || g->id != o->id)) { for (int k = 0; k < nglow; k++) if (glows[k].model == g->model) glows[k].busy = 0; AT(g->loc, 36, f32) = -500; *g = (Glow){0}; } if (!on) return;
    if (!g->id) { int k = 0; while (k < nglow && glows[k].busy) k++; if (k >= 96) return;
        if (k == nglow) { static V3 zero; static u64 ref; u64 f = file_of(c, the_boss, "Step/Weapon/StarGlow/Model"); static int told; if (!f) { if (!told++) api->log("star: no star light file\n"); return; } u64 r = call(c, F_RECIPE, 0, 0); call(c, F_ENTRY, 2, (u64[]){r, P("TopL")}); call(c, F_SLOTS, 2, (u64[]){r, 1}); ref = f;
            glows[k].loc = call(c, F_LOC, 1, (u64[]){P(&zero)}); glows[k].model = call(c, F_MODEL, 3, (u64[]){r, P(&ref), glows[k].loc}); glows[k].anim = call(c, F_ANIM, 1, (u64[]){glows[k].model}); if (!glows[k].model) return; nglow++; api->log("star: star light %d\n", nglow); }
        glows[k].busy = 1; *g = (Glow){o->id, glows[k].loc, glows[k].model, glows[k].anim}; }
    f32 *m = &AT(g->model, 4608, f32), *l = &AT(g->loc, 32, f32), *s = &AT(g->model, 4656, f32); for (int k = 0; k < 12; k++) m[k] = k == 0 || k == 4 || k == 8; s[0] = s[1] = s[2] = sc;
    l[3] = l[0]; l[4] = l[1]; l[5] = l[2]; l[0] = o->pos.x + o->view_off.x - OX; l[1] = o->pos.y + o->view_off.y - OY; l[2] = o->pos.z + o->view_off.z; call(c, F_UPDATE, 1, (u64[]){g->anim}); call(c, F_WORLD, 1, (u64[]){g->model}); }
