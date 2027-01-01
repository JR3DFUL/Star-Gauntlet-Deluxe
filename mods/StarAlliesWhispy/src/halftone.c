/* halftone.c : the staging of a boss's entrance (Star Allies BossStagingUtil.StartHalftone and EndHalftone): the picture stands still for 140 frames, the boss is drawn in dots and lines before a moving plate, his flat
   shadow slides behind him and his name stands beside him. The scripts run as they are; here are the parts of the engine they switch, each with the place it was read at. halfpic.c draws it. The numbers and names come out
   of the player's own files (tools/stage_lines.py) */
typedef struct { int on, own_width, own_color, bg_on, sil_on, clock; f32 width, line[4], sil[4]; V2 offs, vel, at; char bg[32]; int list[4], flip, starts; struct { char name[32]; f32 frame, len; int n; } copy[4]; } Half; static Half dots;
#define HT(n) NAT("Scn.Step.Core.Halftone." n)
#define HB(n) NAT("Scn.Step.Sfx.HalftoneBg." n)
#define HALF_BG "Common/Sfx/HalftonePlate/BossDemoBg"
SELF("Scn.Step.Core.G3DScene.halftone()") SELF("Scn.Step.Sfx.Manager.halftoneBg()") SELF("Scn.Step.Component.halftoneStagingManager()") SELF("Scn.Step.PostEffect.Manager.silhouette()")
HT("setIsValid(bool)") { dots.on = a[1].w & 1; vm_logf("halftone %d", dots.on); } HT("isValid()const") RI(dots.on)
HT("setProgramLineWidth(float)") { dots.width = a[1].f; dots.own_width = 1; } HT("unsetProgramLineWidth()") { dots.own_width = 0; } HT("isValidProgramLineWidth()const") RI(dots.own_width)
HT("setProgramLineColor(const ref Hel.Util.Color4)") { m_cpy(dots.line, a[1].p, 16); dots.own_color = 1; } HT("unsetProgramLineColor()") { dots.own_color = 0; } HT("isValidProgramLineColor()const") RI(dots.own_color)
/* the moving plate: four copies one behind the other (252ab0, 252ef8, 2531dc). Copies 1, 2 and 4 play <name>A, 3 plays <name>B; the first two begin at their end, the third at two thirds of its length, the fourth at one third of
   the third's. They are drawn in the order of the list; when the second in the list has ended, the first goes to the end of it and begins anew, with B and A in turn */
static void hb_play(int i, int b) { cat(dots.copy[i].name, dots.bg, b ? "B" : "A", 32); dots.copy[i].frame = 0; dots.copy[i].n++; dots.copy[i].len = 1; for (int k = 0; k < nai; k++) if (s_eq(ai[k].path, HALF_BG) && s_eq(ai[k].name, dots.copy[i].name)) { dots.copy[i].len = ai[k].len; return; } vm_logf("the plate has no movement %s", dots.copy[i].name); }
static void hb_start(void) { dots.flip = 1; dots.starts++; for (int i = 0; i < 4; i++) dots.list[i] = i, hb_play(i, i == 2); dots.copy[0].frame = dots.copy[0].len; dots.copy[1].frame = dots.copy[1].len; dots.copy[2].frame = dots.copy[2].len * 2 / 3; dots.copy[3].frame = dots.copy[2].len / 3; }
static void hb_name(const char *n) { cp(dots.bg, n, 30); hb_start(); }
static void hb_step(void) { if (!dots.bg_on) return; if (!dots.bg[0]) hb_name("Main"); for (int i = 0; i < 4; i++) if (dots.copy[i].frame < dots.copy[i].len) { dots.copy[i].frame += 1; if (dots.copy[i].frame > dots.copy[i].len) dots.copy[i].frame = dots.copy[i].len; }
    int s = dots.list[1]; if (dots.copy[s].frame < dots.copy[s].len) return; int f = dots.list[0]; for (int i = 0; i < 3; i++) dots.list[i] = dots.list[i + 1]; dots.list[3] = f; hb_play(f, dots.flip); dots.flip ^= 1; }
HB("setIsValid(bool)") { dots.bg_on = a[1].w & 1; if (dots.bg_on && !dots.bg[0]) hb_name("Main"); } HB("isValid()const") RI(dots.bg_on) HB("changeAnim(string)") { hb_name(a[1].p); vm_logf("halftone plate %s", dots.bg); }
/* the flat shadow (1a51c4): it slides by its speed in every frame while it is on; the shift is a share of what the camera sees, and it is the camera that is shifted (1ba978) */
NAT("Scn.Step.CharaUtil.HalftoneStagingManager.startSilhouetteAnim(const ref Hel.Vector2,const ref Hel.Vector2)") { dots.offs = *(V2 *)a[1].p; dots.vel = *(V2 *)a[2].p; dots.sil_on = 1; } NAT("Scn.Step.CharaUtil.HalftoneStagingManager.endSilhouetteAnim()") { dots.sil_on = 0; }
NAT("Scn.Step.PostEffect.Silhouette.setColor(const ref Hel.Util.Color4)") { m_cpy(dots.sil, a[1].p, 16); } NAT("Scn.Step.PostEffect.Silhouette.setOffset(const ref Hel.Vector2)") { dots.at = *(V2 *)a[1].p; }
static void sil_step(void) { if (!dots.sil_on) return; dots.offs.x += dots.vel.x; dots.offs.y += dots.vel.y; dots.at = (V2){dots.offs.x * (W.view.hi.x - W.view.lo.x), dots.offs.y * (W.view.hi.y - W.view.lo.y)}; }
NAT("Scn.Step.Arena.Manager.setTimerPause(bool)") { dots.clock = a[1].w & 1; }
/* colours: bytes over 255 (748d4), and out of the screen's curve by the power of 2.2, the fourth as it is (74cd4) */
static f32 pow22(f32 x) { if (x <= 0) return 0; f32 r = x; for (int i = 0; i < 40; i++) { f32 r2 = r * r, r4 = r2 * r2; if (r4 * r < 1e-30f) break; r -= (r4 * r - x) / (5 * r4); } return x * x * r; }      /* x^2 * x^(1/5) */
NAT("Hel.Util.Color4.degamma()const") { f32 *d = a[0].p, *s = a[1].p; d[0] = pow22(s[0]); d[1] = pow22(s[1]); d[2] = pow22(s[2]); d[3] = s[3]; } NAT("Hel.Util.Color4b.this(int,int,int,int)") { u8 *d = a[0].p; for (int i = 0; i < 4; i++) d[i] = (u8)a[1 + i].w; }
NAT("Hel.Util.Color4b.toRGBAf()") { f32 *d = a[0].p; u8 *s = a[1].p; for (int i = 0; i < 4; i++) d[i] = s[i] * (1 / 255.f); }
/* a file of settings, opened by its name (12b204): its lines in anims.txt are "yaml:<file>", "<path>=<value>" */
static f32 num_of(const char *s) { f32 v = 0, k = 1; int neg = *s == '-'; if (neg) s++; for (; *s >= '0' && *s <= '9'; s++) v = v * 10 + *s - '0'; if (*s == '.') for (s++; *s >= '0' && *s <= '9'; s++) v += (*s - '0') * (k /= 10); return neg ? -v : v; }
static Yn *yaml_file(const char *name) { static struct { char name[64]; Yn *y; } had[8]; static int n, gen; if (gen != ui_gen + 1) gen = ui_gen + 1, n = 0; for (int i = 0; i < n; i++) if (s_eq(had[i].name, name)) return had[i].y; char c[96]; cat(c, "yaml:", name, 96); Yn *top = y_text(""); int lines = 0;
    for (int i = 0; i < nai; i++) { if (!s_eq(ai[i].path, c)) continue; lines++; const char *q = ai[i].name; Yn *y = top; while (*q) { char k[48]; int j = 0; while (*q && *q != '.' && *q != '=' && j < 47) k[j++] = *q++; k[j] = 0; int leaf = *q == '='; if (*q) q++; Yn *v = y_at(y, k); if (v == &y_none) { if (y->n >= YMAX) { vm_logf("too many entries in %s", name); break; } char *kk = vm_alloc(48); cp(kk, k, 48); v = y_text(""); y_put(y, kk, v); } y = v; if (leaf) { v->s = q; v->f = num_of(q); break; } } }
    if (!lines) vm_logf("settings not given: %s", name); if (n < 8) cp(had[n].name, name, 64), had[n++].y = top; return top; }
YN("this(string)") { YD(0) = yaml_file(a[1].p); } YN("opIndexGet(int)const") { Yn *y = YD(1); YD(0) = y && a[2].i >= 0 && a[2].i < y->n ? y->v[a[2].i] : &y_none; }
/* his name and what he is called: "msg:<label>" */
NAT("App.Message.TextBossName(string)") { static u16 w[8][64]; static int k; u16 *d = w[k++ & 7]; int n = 0; char c[80]; cat(c, "msg:", a[1].p, 80); const char *q = 0; for (int i = 0; i < nai && !q; i++) if (s_eq(ai[i].path, c)) q = ai[i].name; if (!q) vm_logf("no text %s", (const char *)a[1].p); for (; q && *q && n < 63; q++) if (*q == '\\' && q[1] == 'n') d[n++] = '\n', q++; else d[n++] = (u8)*q; d[n] = 0; a[0].p = d; }
/* the page with the plate of his name (Info.BossNameStaging) is the script's own: it is made when it is first asked for, and has its turn in every frame while it is valid, also while everything stands still */
#define NAME_PAGE "Scn.Step.Info.BossNameStaging"
static void *name_page(void) { static int no; u32 h = vm_hash(NAME_PAGE); void *p = ui_of(h); if (p || no == ui_gen + 1) return p; Cls *c = vm_cls_of(h); Fn *f = vm_fn(NAME_PAGE, "this(Ui.System)"); if (!c || !f || nui_mas == 16) { no = ui_gen + 1; vm_logf("no page for his name"); return 0; }
    void *o = vm_alloc(vm_size(c->name)); ui_mas[nui_mas].type = h; ui_mas[nui_mas].c = c; ui_mas[nui_mas++].o = o; Reg q[2] = {{.p = o}, {.p = &W}}; vm_call(f, 2, q); return o; }
static void name_step(void) { void *p = ui_of(vm_hash(NAME_PAGE)); if (!p) return; for (int i = 0; i < ninval; i++) if (invals[i]->o == p && !invals[i]->off) { method(p, NAME_PAGE, "procInfo()", (Reg){0}, 1); if (!invals[i]->off) method(p, NAME_PAGE, "procReadyToDraw()", (Reg){0}, 1); return; } }
/* what goes on in every frame, whether the things stand still or not (the kinds that stop: Hero, Item, Chara, Block, the gimmicks, the ground's decoration; not the camera, not the picture, not the interface) */
static void half_step(void) { hb_step(); sil_step(); name_step(); }
static void half_reset(void) { m_set(&dots, 0, sizeof dots); }
