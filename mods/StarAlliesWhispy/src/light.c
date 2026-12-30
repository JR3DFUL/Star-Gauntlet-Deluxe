/* light.c : Star Allies' change of light, by its own triggers: each light goes in a straight line from what it is to the trigger's light (Tgr01 -> Default1 in 180 frames;
   Tgr02 -> Default6 in 60, then Tgr03 -> Default5 in 180). Written into Deluxe's own light settings, which it works through again every frame. */
static int lit;      /* only where his script changed the light is there anything to put back */
static f32 *zones; static struct { int live, f, total, zone, n; f32 from[7]; } la[6];
static f32 *light_at(u64 set, int i) { return &AT(set, i & 1 ? 29804 + 416 * (i >> 1) : 616 + 456 * (i >> 1), f32); }
static void light_read(u64 set, int i, f32 *v) {
    f32 *p = light_at(set, i); if (i & 1) { v[0] = p[0]; v[1] = p[1]; v[2] = p[2]; for (int k = 0; k < 4; k++) v[3 + k] = p[4 + k]; return; }
    int h = *(u8 *)&p[5]; f32 *u = h ? p + 6 : p, *l = h ? p + 12 : p; for (int k = 0; k < 3; k++) { v[k] = u[k] * u[4]; v[3 + k] = l[k] * l[4]; }
}
static void light_write(u64 set, int i, const f32 *v) {
    f32 *p = light_at(set, i); if (i & 1) { p[0] = v[0]; p[1] = v[1]; p[2] = v[2]; for (int k = 0; k < 4; k++) p[4 + k] = v[3 + k]; return; }
    *(u8 *)&p[5] = 1; p[10] = p[16] = 1; for (int k = 0; k < 3; k++) { p[6 + k] = v[k]; p[12 + k] = v[3 + k]; }
}
static int light_sets(u64 *s) { u64 m = light_manager(); if (!m) return 0; s[0] = AT(m, 520, u64); s[1] = AT(m, 59752, u64); return s[0] && s[1]; }
static void light_go(int i, int trigger) {
    static const int T[4][3] = {{0, 0, 0}, {1, 180, 0}, {2, 60, 3}, {3, 180, 0}}; u64 s[2]; if (trigger < 1 || trigger > 3 || !zones || !light_sets(s)) return;
    light_read(s[0], i, la[i].from); la[i].live = 1; la[i].f = 0; la[i].zone = T[trigger][0]; la[i].total = T[trigger][1]; la[i].n = T[trigger][2];
}
/* "BgAmbient_Tgr01" */
static void light_signal(const char *n) {
#ifdef LIGHT_ANIMS      /* one animation for all six lights: 01 to the second set, 02 back to the room's own or on to a third (boss_light.py), 00 = back to the room's own */
    if (has(n, "LightAnim")) { int e = s_len(n), k = n[e - 1] - '0'; u64 s[2]; if (!zones || !light_sets(s)) return; lit = 1; api->log("star: %d light %s\n", frames_, n); for (int i = 0; i < 6; i++) { light_read(s[0], i, la[i].from); la[i].live = 1; la[i].f = 0; la[i].zone = k; la[i].total = LIGHT_ANIMS; la[i].n = 0; } return; }
#endif
    int g = n[0] == 'B' ? 0 : n[0] == 'L' ? 1 : 2, e = 0, d = 0; for (; n[e]; e++) if (n[e] == 'D') d = 1; if (e < 6) return;
    lit = 1; api->log("star: light %s\n", n); light_go(g * 2 + d, n[e - 1] - '0');
}
static void light_back(void) { if (!lit) return; lit = 0;
#ifdef LIGHT_ANIMS
    light_signal("LightAnim00"); lit = 0; return;
#endif
    for (int i = 0; i < 6; i++) light_go(i, 2); }
static void light_step(void) {
    u64 s[2]; if (!light_sets(s)) return;
    for (int i = 0; i < 6; i++) if (la[i].live) {
        const f32 *t = zones + la[i].zone * 39 + (i >> 1) * 13 + (i & 1 ? 6 : 0); f32 v[7], k = (f32)++la[i].f / la[i].total; int n = i & 1 ? 7 : 6; if (k > 1) k = 1;
        for (int j = 0; j < n; j++) v[j] = la[i].from[j] + (t[j] - la[i].from[j]) * k; light_write(s[0], i, v); light_write(s[1], i, v);
        if (la[i].f >= la[i].total) { la[i].live = 0; if (i == 3) { api->log("star: land light now %d %d %d\n", (int)(v[0] * v[3] * 1000), (int)(v[1] * v[3] * 1000), (int)(v[2] * v[3] * 1000)); } if (la[i].n) light_go(i, la[i].n); }
    }
}
static void light_start(void) { int n = 0; if (!zones) { char p[500]; mod_file(p, 500, "data\\light.bin"); zones = (f32 *)slurp(p, &n); if (n != 624) zones = 0; } lit = 0; for (int i = 0; i < 6; i++) la[i].live = 0; api->log("star: lights %d\n", zones != 0); }
/* Deluxe takes 80 % of the colour out of the sky light on the front of figures (settings +476 = 0.2, its default); Star Allies' lighting has no such step: 1 gives its result exactly (work/light/sh/gen.py).
   Changed only while the light block is filled during his fight, then put back. */
static ImportFn orig_fill; static void fill_light(Ctx *c, void *u) {
    static int n; f32 *k = &AT(c->x[1], 476, f32), was = *k; (void)u; if (running && was > .19f && was < .21f) { *k = 1; if (!n++) api->log("star: sky light on figures keeps its colour\n"); orig_fill(c); *k = was; } else orig_fill(c);
}
