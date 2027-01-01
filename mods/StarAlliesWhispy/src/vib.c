/* vib.c : the controllers shake as in Star Allies. Its scripts ask for each player (CharaUtil.Hid.Vibration) for a recorded shake (startFile) or for one in steps (startYaml), by name, louder or softer. Deluxe has the same machinery,
   one for every player ([player + 400]: + 432 the one who plays, + 440 what it does, 2 = shut off, + 448 asked to leave it), only not these shakes: they are in data/vib.bin (tools/vib.py), and while one of them is started, the two places
   where Deluxe looks for a shake by its name (dx 8a33ec recorded, 1108160 in steps) give it that one. So the player's own setting for shaking, the kind of controller and everything else is the game's */
static ImportFn orig_vfile, orig_vyaml; static u8 *vib_; static int vib_n, vib_now;
static u8 *vib_find(const char *name, int kind, u32 *size) { if (!vib_) { vib_ = mod_read("data\\vib.bin", &vib_n); if (!vib_ || vib_n < 8 || AT(vib_, 0, u32) != 0x31424956) { static u8 none[8]; vib_ = none; } }
    for (u32 i = 0; i < AT(vib_, 4, u32); i++) { u8 *e = vib_ + 8 + 60 * i; if (AT(e, 56, int) == kind && s_eq((char *)e, name)) { *size = AT(e, 52, u32); return vib_ + AT(e, 48, u32); } } return 0; }
static void on_vfile(Ctx *c, void *u) { u32 n = 0; u64 out = c->x[0]; (void)u; u8 *d = vib_now ? vib_find((char *)c->x[1], 0, &n) : 0; if (!d) { orig_vfile(c); return; }
    m_set((void *)out, 0, 112); c->x[1] = out + 32; c->x[2] = P(d); c->x[3] = n; fn[F_VIBREAD](c); }      /* nn::hid::ParseVibrationFile(what it is, the rest, file, how long) */
static void on_vyaml(Ctx *c, void *u) { u32 n = 0; (void)u; u8 *d = vib_now ? vib_find((char *)c->x[1], 1, &n) : 0; if (d) AT(c->x[0], 0, u64) = P(d + 28); else orig_vyaml(c); }
static void vib_hooks(void) { if (!api->hook(G + 0x8a33ec, on_vfile, 0, &orig_vfile) || !api->hook(G + 0x1108160, on_vyaml, 0, &orig_vyaml)) api->log("star: the shaking of the controllers was not found\n"); }
/* the scripts ask in the middle of the step, the game is told after it. Kind 0 recorded, 1 in steps, 2 stop, 3 how strong */
static struct { int i, kind; f32 vol; char name[48]; } vib_ask[32]; static int vib_asks; static struct { int off; } vib_pl[4];
static void vib_say(void *o, int kind, const char *name, f32 vol) { int i = (int)((Obj *)o - heroes); if (i < 0 || i >= 4 || vib_asks >= 32 || (vib_pl[i].off && kind < 2)) return; vib_ask[vib_asks].i = i; vib_ask[vib_asks].kind = kind; vib_ask[vib_asks].vol = vol; cat(vib_ask[vib_asks].name, name ? name : "", "", 48); vib_asks++; }
static void vib_run(Ctx *c) { for (int k = 0; k < vib_asks; k++) { int i = vib_ask[k].i, kind = vib_ask[k].kind; u64 h = known[i], v = h ? peek(h + 400) : 0, q = v ? peek(v + 432) : 0; u32 n = 0; if (!q || AT(q, 44, int) == -1) continue;
        static int t; if (kind != 3 && t++ < 200) api->log("vib: %d player %d: %s%s%s\n", frames_, i + 1, kind == 2 ? "stop" : vib_ask[k].name, kind < 2 && !vib_find(vib_ask[k].name, kind, &n) ? ", not there" : "", AT(v, 440, int) == 2 || AT(v, 448, u8) ? ", shut off" : "");
        if (kind == 2) { plain(c, F_VIBSTOP, peek(q) + 1792, AT(q, 44, u32), 0); continue; } if (kind == 3) { call(c, F_VIBVOL, 2, (u64[]){q, fl(vib_ask[k].vol)}); continue; }
        if (!vib_find(vib_ask[k].name, kind, &n) || AT(v, 440, int) == 2 || AT(v, 448, u8)) continue; vib_now = 1; plain(c, kind ? F_VIBYAML : F_VIBFILE, q, P(vib_ask[k].name), 2); vib_now = 0; AT(v, 440, int) = 1; }
    vib_asks = 0; }
NAT("Scn.Step.Hero.VibrationCtrl.startFile(string)") { vib_say(a[0].p, 0, a[1].p, 1); } NAT("Scn.Step.Hero.VibrationCtrl.startYaml(string)") { vib_say(a[0].p, 1, a[1].p, 1); } NAT("Scn.Step.Hero.VibrationCtrl.stop()") { vib_say(a[0].p, 2, 0, 1); }
NAT("Scn.Step.Hero.VibrationCtrl.setVolume(float)") { vib_say(a[0].p, 3, 0, a[1].f); } NAT("Scn.Step.Hero.VibrationCtrl.setIgnoreRequest(bool)") { int i = (int)((Obj *)a[0].p - heroes); if (i >= 0 && i < 4) vib_pl[i].off = a[1].w & 1; }
