/* The boss rush menu on Magolor's screen. Talking to Magolor in the ship asks the game's ship event whether he can be talked to (CAN_TALK); here the menu opens instead of his talk, with the event's
 * own camera on his monitor (SEE_SCREEN, and SEE_SHIP back). What it is drawn with is a hidden part of the window for his talks (menu_layout.py): the game loads it, draws it and puts it away.
 * Included by hub.c. */
#define CAN_TALK 0x7100ddba78ull
#define TALK_TRY 0xea3b04u      /* the call of CAN_TALK when a player wants to talk; the other one is for the sign above him */
#define SEE_SCREEN 0x710077d4a8ull
#define SEE_SHIP 0x710077d5f8ull
#define FIND_PART 0x71008acdf4ull      /* (layout, name) -> two values: what SET_TEXT wants */
#define TALK_WINDOW 185136ull      /* in the stage's screens */
enum { ROWS = 20, COL = 10, TABS = 7 /* that many are seen at once; with more games they move along */, GAMES = 16, ORDERS = 5, PRESETS = 64, VISIBLE = 88, ALPHA = 89 };
typedef struct { u64 a, b; } Part;
static ImportFn orig_cantalk, orig_seescreen, orig_seeship, orig_find;
static struct { char id[28]; int game, variant, place, on, usual; } info[FIGHTS]; static struct { int year; u16 name[28]; } game[GAMES]; static int games, order_kind = 3, have_info;
static struct { u16 name[48]; int game /* -1: all */, kind /* 0 normal, 1 hard, 2 both, 3 the usual run */; } preset[PRESETS]; static int presets;
static const char *ORDER_NAME[ORDERS] = {"Chronological", "Original lists", "Sequence", "Random", "Grouped random"};
/* settings: name, setting for the mods, choices; the first one is the usual one */
typedef struct { const char *name, *env, *choice[4]; int n, now; } Setting; enum { S_GAME, S_YEAR, S_PAL, S_WIDE, S_LINE, S_HELP, S_WHO };
static Setting setting[] = {
    {"Boss name: game", "HUB_NAME_GAME", {"On", "Off"}, 2, 0}, {"Boss name: year", "HUB_NAME_YEAR", {"Off", "On"}, 2, 0}, {"Dream Land colors", "DL1_PALETTE", {"Green", "Gray", "Pink", "Blue"}, 4, 0},
    {"Dream Land widescreen", "DL1_WIDE", {"Off", "On"}, 2, 0}, {"Deluxe outlines", "HUB_OUTLINE", {"On", "Off"}, 2, 0}, {"Magolor helper", "HUB_HELPER", {"Off", "On"}, 2, 0}, {"Character name: year", "HUB_WHO_YEAR", {"On", "Off"}, 2, 0}};
enum { SETTINGS = sizeof setting / sizeof *setting };
static Part p_text[8 + TABS + 3 * ROWS]; enum { T_PRESET, T_ORDER, T_COUNT, T_HELP, T_TITLE, T_TAB = 8, T_MARK = T_TAB + TABS, T_NAME = T_MARK + ROWS, T_VALUE = T_NAME + ROWS };
static u64 p_root, p_talk, p_bar, p_tabcur, p_presetcur, p_ordercur, menu_window; static int menu_open, menu_ready, menu_frames;
static struct { int line /* 0 presets and order, 2 the games, 1 the list */, side, tab, at, drop /* 0 no, 1 presets, 2 order */, drop_at, dirty; } ui;
static int tabs_shown(void) { return games + 1 < TABS ? games + 1 : TABS; } static int tab_first(void) { int f = ui.tab - TABS / 2, m = games + 1 - tabs_shown(); return f < 0 ? 0 : f > m ? m : f; }      /* the chosen one in the middle, where there are more than fit */
static float tab_step(void) { int t = tabs_shown(); float s = t > 6 ? 180.f : 1180.f / t; return s > 260 ? 260 : s; }
static int name_game_on(void) { return setting[S_GAME].now == 0; } static int name_year_on(void) { return setting[S_YEAR].now == 1; }

static void ascii16(u16 *d, int n, const char *s) { int k = 0; while (s[k] && k < n - 1) d[k] = (u8)s[k], k++; d[k] = 0; }
static int cat16(u16 *d, int k, int n, const u16 *s) { while (*s && k < n - 1) d[k++] = *s++; d[k] = 0; return k; }
static int catn(u16 *d, int k, int n, const char *s) { while (*s && k < n - 1) d[k++] = (u8)*s++; d[k] = 0; return k; }
static int catnum(u16 *d, int k, int n, int v) { char t[12]; int m = 0; do t[m++] = (char)('0' + v % 10), v /= 10; while (v); while (m && k < n - 1) d[k++] = (u8)t[--m]; d[k] = 0; return k; }
static int same16(const u16 *a, const u16 *b) { while (*a && *a == *b) a++, b++; return *a == *b; }

/* "name * game (year)": the name of a boss as the settings want it */
static void boss_title(int i, const u16 *base, u16 *d, int n) { static const u16 mark[] = {' ', 0x2605, ' ', 0}; int k = 0, g = info[i].game, room = n - 1; u16 tail[48]; int t = 0; tail[0] = 0; if (have_info && name_game_on()) t = cat16(tail, cat16(tail, 0, 48, mark), 48, game[g].name); if (have_info && name_year_on()) t = catn(tail, t, 48, " ("), t = catnum(tail, t, 48, game[g].year), t = catn(tail, t, 48, ")");
    while (base[k] && !(base[k] == ' ' && base[k + 1] == 0x2605) && k < room - t) d[k] = base[k], k++; d[k] = 0; cat16(d, k, n, tail); }

/* The characters that exist in several versions. The character select (its texts: start_hub.py) shows game and year, "Kirby * Dream Land (1992)"; the player display the name with the year, "Kirby (1992)". Without the
 * setting for the years: "Kirby * Dream Land" and "Kirby" */
static const struct { const char *game; int year, who; } WHO[] = {{"Dream Land", 1992, C_1992}, {"Dream Land 2", 1995, C_1995}, {"Adventure", 1993, C_1993}, {"Dream Land 3", 1997, C_1997}, {"Dream Land 3", 1997, C_GOOEY}}; enum { WHOS = sizeof WHO / sizeof *WHO };
static int cat_year(u16 *d, int k, int n, int y) { k = catn(d, k, n, " ("); k = catnum(d, k, n, y); return catn(d, k, n, ")"); }
static const u16 *who_title(const u16 *s) { static const u16 mark[] = {' ', 0x2605, ' ', 0}; static u16 out[64]; if (setting[S_WHO].now) return s;
    for (int i = 0; i < WHOS; i++) { u16 full[48]; catn(full, cat16(full, catn(full, 0, 48, WHO[i].who == C_GOOEY ? "Gooey" : "Kirby"), 48, mark), 48, WHO[i].game); if (!same16(full, s)) continue; cat_year(out, cat16(out, 0, 64, s), 64, WHO[i].year); static int n; if (n++ < 5) api->log("hub: the name of a character is shown\n"); return out; } return s; }
/* the name in a player's display; f: who he is (0: Deluxe's own Kirby, who has a year as well: there are several of him) */
static const u16 *panel_name(int p, int f, const u16 *s) { static u16 out[4][48]; u16 *d = out[p & 3]; if (f == C_DEE || f == C_DEE2) { ascii16(d, 48, "Waddle Dee"); return d; } if (f == C_JOE) { ascii16(d, 48, "Knuckle Joe"); return d; }
    if (f == C_GOOEY) { ascii16(d, 48, "Gooey"); return d; }
    for (int i = 0; i < WHOS && !setting[S_WHO].now; i++) if (WHO[i].who == f) { cat_year(d, cat16(d, 0, 40, s), 48, WHO[i].year); return d; } if (!f && !setting[S_WHO].now) { cat_year(d, cat16(d, 0, 40, s), 48, 2023); return d; } return s; }

/* ---- what is to be fought */
static int heads(int g, int *out) { int n = 0; for (int i = 0; i < fights; i++) if (!fight[i].after && (g < 0 || info[i].game == g)) { if (out) out[n] = i; n++; } return n; }      /* a second form belongs to the one before it */
static int in_preset(const int k, int i) { int g = preset[k].game, t = preset[k].kind; if (t == 3) return info[i].usual; if (g >= 0 && info[i].game != g) return 0; int v = info[i].variant /* 3: in the longer list of its game only */; return t == 2 || (t == 1 ? v == 1 : v == 0 || (v == 3 && g < 0)); }
static int preset_now(void) { for (int k = 0; k < presets; k++) { int ok = 1; for (int i = 0; i < fights && ok; i++) if (!fight[i].after && !in_preset(k, i) != !info[i].on) ok = 0; if (ok) return k; } return -1; }
static void take_preset(int k) { for (int i = 0; i < fights; i++) info[i].on = !fight[i].after && in_preset(k, i); }
static void presets_start(void) { static const char *KIND[3] = {"", " Hard", " Both"}; ascii16(preset[0].name, 48, "Star Gauntlet"); preset[0].game = -1; preset[0].kind = 3; presets = 1;
    for (int g = 0; g < games; g++) { int n = 0, h = 0, own = 0, more = 0; for (int i = 0; i < fights; i++) if (info[i].game == g) own = !fight[i].hub, n += info[i].variant == 0, h += info[i].variant == 1, more += info[i].variant == 3;
        for (int t = 0; t < 3; t++) if ((t == 0 ? n : t == 1 ? h : (n && h) || more) && presets < PRESETS - 3) { int k = cat16(preset[presets].name, 0, 48, game[g].name); catn(preset[presets].name, k, 48, own ? t == 0 ? " Arena" : t == 1 ? " True Arena" : " Both" : more && t != 1 ? t ? " Extended" : " Original" : KIND[t]); preset[presets].game = g; preset[presets++].kind = t; } }
    static const char *ALL[3] = {"Base, all games", "Hard / True / EX, all games", "All"}; for (int t = 0; t < 3; t++) ascii16(preset[presets].name, 48, ALL[t]), preset[presets].game = -1, preset[presets++].kind = t; }
/* the run: the chosen ones in the chosen order; first forms only, the caller adds what always follows */
static void mix(int *a, int n) { for (int i = n - 1; i > 0; i--) { int k = (int)roll((u32)i + 1), q = a[i]; a[i] = a[k]; a[k] = q; } }
static int run_list(int *out) { int n = 0; static int turn[FIGHTS], key[FIGHTS]; int seen[GAMES] = {0};
    for (int i = 0; i < fights; i++) if (!fight[i].after && info[i].on) { out[n] = i; turn[i] = seen[info[i].game]++; key[i] = 0; n++; }
    if (order_kind == 3) { mix(out, n); return n; }
    for (int j = 0; j < n; j++) { int i = out[j]; key[i] = order_kind == 0 ? game[info[i].game].year * 1000 + info[i].place : order_kind == 1 ? info[i].game * 1000 + info[i].place : turn[i] * 1000 + (order_kind == 4 ? 0 : game[info[i].game].year - 1980); }
    if (order_kind == 4) mix(out, n); for (int j = 1; j < n; j++) { int i = out[j], k = j; while (k > 0 && key[out[k - 1]] > key[i]) out[k] = out[k - 1], k--; out[k] = i; } return n; }

/* ---- kept in a small text file next to the hub */
static void menu_path(char *p) { put(p, 300, mods_dir, "\\StarGauntletHub\\", "menu.txt"); }
__declspec(dllimport) int WriteFile(void *, const void *, u32, u32 *, void *);
static void menu_save(void) { static char b[34 * FIGHTS + 1024]; int k = 0; char p[300]; menu_path(p); 
#define ADD(s) do { for (const char *q_ = (s); *q_ && k < (int)sizeof b; q_++) b[k++] = *q_; } while (0)
    char d[2] = {0}; ADD("order "); d[0] = (char)('0' + order_kind); ADD(d); ADD("\n"); for (int i = 0; i < SETTINGS; i++) { ADD("set "); ADD(setting[i].env); ADD(" "); d[0] = (char)('0' + setting[i].now); ADD(d); ADD("\n"); }
    for (int i = 0; i < fights; i++) if (!fight[i].after) { ADD(info[i].on ? "on " : "off "); ADD(info[i].id); ADD("\n"); }
    void *f = CreateFileA(p, 0x40000000u, 0, 0, 2, 0x80, 0); u32 n = 0; if (f == (void *)-1) { api->log("hub: the menu's choices cannot be kept\n"); return; } WriteFile(f, b, (u32)k, &n, 0); CloseHandle(f); }
static int word(const char **q, const char *w) { const char *p = *q; while (*w) if (*p++ != *w++) return 0; *q = p; return 1; }
static void menu_load(void) { char p[300]; u32 n = 0; menu_path(p); const char *b = (const char *)read_all(p, &n), *e = b + n; if (!b || !n) return; int some = 0; static u8 keep[FIGHTS]; for (int i = 0; i < fights; i++) keep[i] = (u8)info[i].on;
    for (const char *q = b; q < e;) { const char *l = q; if (word(&q, "order ") && *q >= '0' && *q < '0' + ORDERS) order_kind = *q - '0'; else { q = l; int on = word(&q, "on ") ? 1 : (q = l, word(&q, "off ")) ? 0 : -1; if (on >= 0) for (int i = 0; i < fights; i++) { const char *t = q; if (!fight[i].after && word(&t, info[i].id) && (*t == '\n' || *t == '\r')) info[i].on = on; }
            if (on < 0 && (q = l, word(&q, "set "))) for (int i = 0; i < SETTINGS; i++) { const char *t = q; if (word(&t, setting[i].env) && *t++ == ' ' && *t >= '0' && *t < '0' + setting[i].n) setting[i].now = *t - '0'; } }
        while (q < e && *q != '\n') q++; q++; }
    for (int i = 0; i < fights; i++) some |= info[i].on; if (!some) for (int i = 0; i < fights; i++) info[i].on = keep[i]; }
/* Deluxe's outlines are a kind of material of their own (IsOutline) with a drawing step of their own: DRAW_STEP(model, view, step), step 3. Without outlines that step does nothing */
#define DRAW_STEP 0x71008791b0ull
#define OUTLINE_STEP 3
static ImportFn orig_draw; static int no_lines; static void on_draw(Ctx *c, void *u) { (void)u; if (no_lines && (u32)c->x[2] == OUTLINE_STEP) return; orig_draw(c); }
static void settings_tell(void) { no_lines = setting[S_LINE].now == 1; for (int i = 0; i < SETTINGS; i++) set_env(setting[i].env, (char[2]){(char)('0' + setting[i].now), 0}); }

/* ---- on the screen */
static void show(u64 pane, int on) { if (pane) PEEK(pane + VISIBLE, u8) = (u8)((PEEK(pane + VISIBLE, u8) & ~1) | (on != 0)); }
static int pane_place;      /* where a part keeps its place, found out from one whose place is known */
static void move_to(u64 pane, float x, float y) { if (pane && pane_place) { PEEK(pane + pane_place, float) = x; PEEK(pane + pane_place + 4, float) = y; PEEK(pane + VISIBLE, u8) |= 16; } }
static void say(Ctx *c, int t, const u16 *s) { static u16 was[8 + TABS + 3 * ROWS][64]; if (!p_text[t].b) return; int k = 0; if (menu_ready == 2 && same16(was[t], s)) return; k = cat16(was[t], 0, 64, s); u64 x0 = c->x[0], x1 = c->x[1]; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = (u64)&p_text[t]; c->x[1] = (u64)was[t]; orig_settext(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; (void)x0; (void)x1; (void)k; }
static void say8(Ctx *c, int t, const char *s) { u16 w[64]; ascii16(w, 64, s); say(c, t, w); }
static int list_count(void) { if (ui.drop) return ui.drop == 1 ? presets : ORDERS; return ui.tab == games ? SETTINGS : heads(ui.tab, 0); }
static void draw(Ctx *c) { u16 w[64]; int now = preset_now(), k = catn(w, 0, 64, "Preset:  "); if (now >= 0) cat16(w, k, 64, preset[now].name); else catn(w, k, 64, "Custom"); say(c, T_PRESET, w); k = catn(w, 0, 64, "Order:  "); catn(w, k, 64, ORDER_NAME[order_kind]); say(c, T_ORDER, w);
    int shown_tabs = tabs_shown(), from = tab_first(); float step = tab_step(); for (int i = 0; i < TABS; i++) { float x = (i - (shown_tabs - 1) / 2.f) * step; int g = i + from; show(p_text[T_TAB + i].b, i < shown_tabs); if (i < shown_tabs) { { u16 t[40]; const char *own = "Settings"; int here = g == ui.tab && ui.line == 2 && !ui.drop, q = catn(t, 0, 40, here || (!i && g) ? "< " : ""); q = g < games ? cat16(t, q, 40, game[g].name) : catn(t, q, 40, own); catn(t, q, 40, here || (i == TABS - 1 && g < games) ? " >" : ""); say(c, T_TAB + i, t); } move_to(p_text[T_TAB + i].b, x, 217); if (g == ui.tab) move_to(p_tabcur, x, 216); } }
    show(p_presetcur, ui.line == 0 && ui.side == 0 && !ui.drop); show(p_ordercur, ui.line == 0 && ui.side == 1 && !ui.drop); int n = list_count(), at = ui.drop ? ui.drop_at : ui.at, first = at / ROWS * ROWS; static int list[FIGHTS]; if (!ui.drop && ui.tab < games) heads(ui.tab, list);
    show(p_bar, ui.line == 1 || ui.drop); int r = at - first; move_to(p_bar, r < COL ? -300.f : 300.f, 157.f - 46 * (r % COL));
    for (int i = 0; i < ROWS; i++) { int j = first + i, on = j < n; show(p_text[T_MARK + i].b, on); show(p_text[T_NAME + i].b, on); show(p_text[T_VALUE + i].b, on && !ui.drop && ui.tab == games); if (!on) continue; int lit = 1; static const u16 STAR[2] = {0x2605, 0}, HOLLOW[2] = {0x2606, 0}, NONE[1] = {0};
        if (ui.drop == 1) say(c, T_NAME + i, preset[j].name), lit = j == now; else if (ui.drop == 2) say8(c, T_NAME + i, ORDER_NAME[j]), lit = j == order_kind; else if (ui.tab == games) say8(c, T_NAME + i, setting[j].name), say8(c, T_VALUE + i, setting[j].choice[setting[j].now]), lit = 2; else { u16 *q = fight[list[j]].name; int m = 0; while (q[m] && !(q[m] == ' ' && q[m + 1] == 0x2605) && m < 60) w[m] = q[m], m++; w[m] = 0; say(c, T_NAME + i, w); lit = info[list[j]].on; }
        say(c, T_MARK + i, lit == 2 ? NONE : lit ? STAR : HOLLOW); if (p_text[T_NAME + i].b) PEEK(p_text[T_NAME + i].b + ALPHA, u8) = lit || ui.drop ? 255 : 130; }
    int all = heads(-1, 0), on = 0; for (int i = 0; i < fights; i++) on += info[i].on != 0; k = catnum(w, 0, 64, on); k = catn(w, k, 64, " of "); k = catnum(w, k, 64, all); k = catn(w, k, 64, " bosses chosen"); if (n > ROWS) k = catn(w, k, 64, "    page "), k = catnum(w, k, 64, first / ROWS + 1), k = catn(w, k, 64, " of "), catnum(w, k, 64, (n + ROWS - 1) / ROWS); say(c, T_COUNT, w);
    say8(c, T_HELP, ui.drop ? "A: choose    B: back" : ui.line == 2 ? "Left / Right: game    Down: its bosses    B: done" : ui.line == 0 ? "A: open the list    L / R: game    B: done" : ui.tab == games ? "A: change    L / R: game    B: done" : "A: on / off    X: all / none    L / R: game    B: done"); menu_ready = 2; }
#define SHIP_EVENT 0x710168f148ull      /* the ship event its scripts work on; the game sets it only while they run */
static u64 the_event; static void run_native(Ctx *c, ImportFn f) { if (!the_event) return; u64 keep[31], was = PEEK(SHIP_EVENT, u64); for (int i = 0; i < 31; i++) keep[i] = c->x[i]; PEEK(SHIP_EVENT, u64) = the_event; f(c); PEEK(SHIP_EVENT, u64) = was; for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static void menu_show(Ctx *c, int on) { menu_open = on; menu_frames = 0; if (!on) { menu_save(); settings_tell(); } show(p_talk, !on); show(p_root, on); u64 r = menu_window ? PEEK(menu_window + 656, u64) : 0; if (r) show(PEEK(r + 24, u64), on); run_native(c, on ? orig_seescreen : orig_seeship); if (on) { ui.drop = 0; draw(c); } api->log("hub: the boss menu %s\n", on ? "opens" : "closes"); }
static void menu_key(Ctx *c, u64 k) { int n = list_count(); int *at = ui.drop ? &ui.drop_at : &ui.at; if (!k) return;
    if (k & 2) { if (ui.drop) ui.drop = 0; else { menu_show(c, 0); return; } }
    else if (k & 1) { if (ui.drop == 1) take_preset(ui.drop_at), ui.drop = 0; else if (ui.drop == 2) order_kind = ui.drop_at, ui.drop = 0; else if (ui.line == 0) { int p = preset_now(); ui.drop = 1 + ui.side; ui.drop_at = ui.side ? order_kind : p < 0 ? 0 : p; } else if (ui.line == 2) ui.line = 1, ui.at = 0; else if (ui.tab == games) setting[ui.at].now = (setting[ui.at].now + 1) % setting[ui.at].n, settings_tell(); else { static int l[FIGHTS]; heads(ui.tab, l); info[l[ui.at]].on = !info[l[ui.at]].on; } }
    else if (k & 4 && !ui.drop && ui.tab < games) { static int l[FIGHTS]; int m = heads(ui.tab, l), some = 0; for (int i = 0; i < m; i++) some += !info[l[i]].on; for (int i = 0; i < m; i++) info[l[i]].on = some != 0; }
    else if ((k & 0xc0 || (k & 0x5000 && ui.line == 2)) && !ui.drop) { ui.tab = (ui.tab + (k & 0x4080 ? 1 : games)) % (games + 1); ui.at = 0; }
    else if (k & 0x2000) { if (ui.line == 1 || ui.drop) { if (*at % COL) --*at; else if (!ui.drop && *at % ROWS < COL + 1) ui.side = *at % ROWS >= COL, ui.line = 2; else if (*at) --*at; } else if (ui.line == 2) ui.line = 0; }
    else if (k & 0x8000) { if (!ui.drop && ui.line == 0) ui.line = 2; else if (!ui.drop && ui.line == 2) { ui.line = 1; ui.at = ui.at / ROWS * ROWS + (ui.side && n > ui.at / ROWS * ROWS + COL ? COL : 0); if (ui.at >= n) ui.at = 0; } else if (*at + 1 < n) ++*at; }
    else if (k & 0x4000) { if (!ui.drop && ui.line == 0) ui.side = 1; else if (*at + COL < n) *at += COL; else if (*at / COL != (n - 1) / COL) *at = n - 1; }
    else if (k & 0x1000) { if (!ui.drop && ui.line == 0) ui.side = 0; else if (*at >= COL) *at -= COL; }
    draw(c); }
/* The mouse in the menu. The game itself knows none, so Windows is asked: where the arrow is in this program's window, and the game's 2D picture is the 16:9 middle of it. menu_layout.py has the places, 1920 x 1080 with
 * the middle at 0, 0. Left: choose what lies under the arrow; right: back. A click on the count at the bottom turns the page */
typedef struct { int32_t x, y; } MPoint; typedef struct { int32_t l, t, r, b; } MRect; static struct { u64 (*front)(void); u32 (*of)(u64, u32 *); int (*where)(MPoint *), (*in)(u64, MPoint *), (*size)(u64, MRect *); int16_t (*key)(int); u32 (*me)(void); int ok; } ms;
static void mouse_start(void) { void *u = LoadLibraryA("user32.dll"), *k = LoadLibraryA("kernel32.dll"); if (!u || !k) return; ms.front = (void *)GetProcAddress(u, "GetForegroundWindow"); ms.of = (void *)GetProcAddress(u, "GetWindowThreadProcessId"); ms.where = (void *)GetProcAddress(u, "GetCursorPos"); ms.in = (void *)GetProcAddress(u, "ScreenToClient");
    ms.size = (void *)GetProcAddress(u, "GetClientRect"); ms.key = (void *)GetProcAddress(u, "GetAsyncKeyState"); ms.me = (void *)GetProcAddress(k, "GetCurrentProcessId"); ms.ok = ms.front && ms.of && ms.where && ms.in && ms.size && ms.key && ms.me; }
static int mouse_at(float *x, float *y, int *b) {
#ifdef BOT      /* test only: HUB_MOUSEBOT=<x>,<y>,<button>;...: a made-up mouse, one step every second, its button down for a sixth of it */
    static char m[400]; static int have = -1; if (have < 0) have = GetEnvironmentVariableA("HUB_MOUSEBOT", m, 400) - 1u < 398; if (have) { int step = menu_frames / 60 - 1, v[3] = {0, 0, 0}, k = 0, neg = 0; const char *q = m; for (int i = 0; i < step; i++) while (*q && *q++ != ';') ; if (step < 0 || !*q) return 0;
        for (; *q && *q != ';'; q++) if (*q == ',') { if (neg) v[k] = -v[k]; neg = 0; if (k < 2) k++; } else if (*q == '-') neg = 1; else v[k] = v[k] * 10 + *q - '0'; *x = (float)v[0]; *y = (float)v[1]; int f = menu_frames % 60; *b = f >= 20 && f < 30 ? v[2] : 0; static int told = -1; if (f >= 50 && told != step) { told = step; int on = 0; for (int i = 0; i < fights; i++) on += info[i].on != 0; api->log("hub: mouse step %d at %d %d, button %d: tab %d, line %d side %d, place %d, list %d place %d, preset %d, order %d, %d bosses, setting one %d\n", step, v[0], v[1], v[2], ui.tab, ui.line, ui.side, ui.at, ui.drop, ui.drop_at, preset_now(), order_kind, on, setting[0].now); } return 1; }
#endif
    MPoint p; MRect r; u32 id = 0; u64 w; if (!ms.ok || !(w = ms.front())) return 0; ms.of(w, &id); if (id != ms.me() || !ms.where(&p) || !ms.in(w, &p) || !ms.size(w, &r) || r.r < 16 || r.b < 9) return 0; float high = (float)r.b; if (r.r * 9 < r.b * 16) high = r.r * 9 / 16.f; if (p.x < 0 || p.y < 0 || p.x >= r.r || p.y >= r.b) return 0;
    *x = (p.x + .5f - r.r / 2.f) * 1080 / high; *y = (r.b / 2.f - p.y - .5f) * 1080 / high; *b = (ms.key(1) < 0) | (ms.key(2) < 0) << 1; return 1; }
#define NEAR(v, m, half) ((v) > (m) - (half) && (v) < (m) + (half))
/* returns whether the mouse has a button down: the buttons it also is for the game (graphics.ini, mouse = on) do not count then */
static int menu_mouse(Ctx *c, int first_frames) { static float lx, ly; static int lb, quiet; float x, y; int b, n = list_count(), hit = 0; if (!mouse_at(&x, &y, &b)) { lb = 3; return 0; } int press = b & ~lb, moved = NEAR(x, lx, 2) && NEAR(y, ly, 2) ? 0 : 1; lb = b; if (b) quiet = 12; else if (quiet) quiet--; if (first_frames) { lx = x; ly = y; return quiet; } if (moved) lx = x, ly = y; if (!moved && !press) return quiet;
    int *at = ui.drop ? &ui.drop_at : &ui.at, first = *at / ROWS * ROWS, was_line = ui.line, was_side = ui.side, was_at = *at, col = NEAR(x, -300, 295) ? 0 : NEAR(x, 300, 295) ? 1 : -1, row = (int)((158 + 23 - y) / 46 + 100) - 100;
    if (press & 2) { menu_key(c, 2); return quiet; }
    if (col >= 0 && y < 181 && row >= 0 && row < COL && first + col * COL + row < n) { *at = first + col * COL + row; if (!ui.drop) ui.line = 1; hit = 1; }
    else if (!ui.drop && col >= 0 && NEAR(y, 284, 31)) { ui.line = 0; ui.side = col; hit = 1; }
    else if (press & 1 && !ui.drop && NEAR(y, 216, 30)) { float s = tab_step(); int t = (int)(x / s + tabs_shown() / 2.f + 100) - 100; if (t >= 0 && t < tabs_shown()) { ui.tab = t + tab_first(); ui.at = 0; ui.line = 2; hit = 2; } }
    else if (press & 1 && NEAR(y, -318, 26) && n > ROWS) { *at = first + ROWS < n ? first + ROWS : 0; hit = 2; }
    else if (press & 1 && ui.drop) { ui.drop = 0; hit = 2; }
    if (press & 1 && hit == 1) menu_key(c, 1); else if (hit == 2 || (hit && (was_line != ui.line || was_side != ui.side || was_at != *at))) draw(c); return quiet; }
/* the controllers while the menu is open: it alone hears them. Their state: +8 buttons, +16 and +24 the sticks */
static int menu_pad(Ctx *c, u64 st, int who) { static u64 held[2]; static int since; static u64 shut[2]; int h = who == 32; u64 b = PEEK(st + 8, u64); if (who != 0 && who != 32) { if (menu_open) PEEK(st + 8, u64) = 0, PEEK(st + 16, u64) = PEEK(st + 24, u64) = 0; return menu_open; }
    if (!menu_open) { held[h] = b; shut[h] &= b; PEEK(st + 8, u64) &= ~shut[h]; return 0; } int32_t *s = (int32_t *)(st + 16); if (s[0] < -18000) b |= 0x1000; if (s[0] > 18000) b |= 0x4000; if (s[1] > 18000) b |= 0x2000; if (s[1] < -18000) b |= 0x8000; b = (b & 0xffff) | (b >> 4 & 0xf000); menu_frames++; u64 k = b & ~held[h]; if (b & 0xf000 && b == held[h]) { if (++since > 24 && since % 5 == 0) k = b & 0xf000; } else if (b) since = 0; held[h] = b; if (menu_frames < 20) k = 0;
    PEEK(st + 8, u64) = 0; PEEK(st + 16, u64) = PEEK(st + 24, u64) = 0; if (who == 0 && menu_mouse(c, menu_frames < 20)) k &= ~0xfull; if (menu_open) menu_key(c, k); if (!menu_open) shut[0] = shut[1] = 0xff; return 1; }      /* a button that is still down when the menu closes counts again only after it was let go */

static u64 find(Ctx *c, u64 lay, const char *name, Part *p) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = lay; c->x[1] = (u64)name; orig_find(c); Part r = {c->x[0], c->x[1]}; for (int i = 0; i < 31; i++) c->x[i] = keep[i]; if (p) *p = r; return r.b; }
static void menu_setup(Ctx *c, u64 screens) { menu_open = menu_ready = 0; for (u32 i = 0; i < sizeof p_text / sizeof *p_text; i++) p_text[i].b = 0; u64 w = menu_window = have_info && screens ? PEEK(screens + TALK_WINDOW, u64) : 0; if (!w || !PEEK(w + 656, u64)) return;
    p_root = find(c, w, "RB_Root", 0); if (!p_root) { api->log("hub: the boss menu's part of Magolor's window is not there\n"); return; } p_talk = find(c, w, "N_MahoroaWin", 0); p_bar = find(c, w, "RB_Bar", 0); p_tabcur = find(c, w, "RB_TabCur", 0); p_presetcur = find(c, w, "RB_PresetCur", 0); p_ordercur = find(c, w, "RB_OrderCur", 0);
    find(c, w, "RB_Preset", &p_text[T_PRESET]); find(c, w, "RB_Order", &p_text[T_ORDER]); find(c, w, "RB_Count", &p_text[T_COUNT]); find(c, w, "RB_Help", &p_text[T_HELP]); find(c, w, "RB_Title", &p_text[T_TITLE]);
    char n[8] = "RB_Tab0"; for (int i = 0; i < TABS; i++) n[6] = (char)('0' + i), find(c, w, n, &p_text[T_TAB + i]); for (int k = 0; k < 3; k++) for (int i = 0; i < ROWS; i++) { char m[8] = "RB_M00"; m[3] = "MNV"[k]; m[4] = (char)('0' + i / 10); m[5] = (char)('0' + i % 10); find(c, w, m, &p_text[T_MARK + k * ROWS + i]); }
    pane_place = 0; for (int o = 16; o < 200 && !pane_place; o += 4) if (PEEK(p_tabcur + o, float) == 0 && PEEK(p_tabcur + o + 4, float) == 216) pane_place = o; menu_ready = 1; { static const u16 T[] = {0x2605, ' ', 'S', 't', 'a', 'r', ' ', 'G', 'a', 'u', 'n', 't', 'l', 'e', 't', ' ', 0x2605, 0}; say(c, T_TITLE, T); }; show(p_root, 0);
    int miss = 0; for (int i = 0; i < (int)(sizeof p_text / sizeof *p_text); i++) miss += (i < 5 || i >= 8) && !p_text[i].b; api->log("hub: the boss menu is ready: %d games, %d presets, %d parts missing, places at %d\n", games, presets, miss, pane_place); }
/* Magolor as a helper: a part of the room (+208: +0 the room, +8 on) that the pause menu switches; the game has him in the story only. What asks for him looks at the room's mode every time (+1688: 0 and 1 the
 * story, +1700: 1 the extra part), so a fight room says story from its start on */
static void helper_room(u64 stage) { u64 q = PEEK(stage, u64), h = PEEK(stage + 208, u64); if (!q || !h || chosen < 0) return; int k = PEEK(q + 1684, int32_t); if (k != room_for(chosen)) return; static int told; if (told != k) told = k, api->log("hub: room %d has mode %d, part %d, helper %d\n", k, PEEK(q + 1688, int32_t), PEEK(q + 1700, int32_t), PEEK(h + 8, u8));
    if (setting[S_HELP].now == 1) PEEK(h + 8, u8) = 1, PEEK(q + 1688, int32_t) = 0, PEEK(q + 1700, int32_t) = 0; }
static void on_cantalk(Ctx *c, void *u) { (void)u; u32 from = (u32)c->x[30]; u64 ev = c->x[0]; orig_cantalk(c); if (!(c->x[0] & 1) || !menu_ready || room_now != SHIP_ALL) return; the_event = ev; if (menu_open) { c->x[0] = 0; return; } if (from != TALK_TRY) return;      /* asked every frame; the button is looked at afterwards */
    u64 pad = PEEK(c->x[19] + 400, u64); if (pad && PEEK(pad + 268, u32) >> 20 & 1) { menu_show(c, 1); c->x[0] = 0; } }
static void pass(Ctx *c, void *u) { (*(ImportFn *)u)(c); }
/* HUB_MENU: a line a fight (as in HUB_RUN): id, game, variant (0 normal, 1 hard, 2 other), place in its game's list, on. HUB_GAMES: a line a game: year, name */
static void menu_start(const KirbyModApi *a) { static char t[32768]; char *q = t; u32 n = GetEnvironmentVariableA("HUB_MENU", t, sizeof t); int i = 0; if (n < 1 || n >= sizeof t) return;
    for (; *q && i < fights; i++) { int k = 0, v[4] = {0}; while (*q && *q != ',' && k < 27) info[i].id[k++] = *q++; for (int j = 0; j < 4 && *q == ','; j++) { q++; while (*q >= '0' && *q <= '9') v[j] = v[j] * 10 + *q++ - '0'; } info[i].game = v[0]; info[i].variant = v[1]; info[i].place = v[2]; info[i].on = info[i].usual = v[3]; while (*q && *q != '\n') q++; if (*q) q++; }
    n = GetEnvironmentVariableA("HUB_GAMES", t, sizeof t); if (n < 1 || n >= sizeof t || i != fights) { a->log("hub: the menu's lists do not fit: %d of %d fights\n", i, fights); return; } for (q = t; *q && games < GAMES; games++) { while (*q >= '0' && *q <= '9') game[games].year = game[games].year * 10 + *q++ - '0'; if (*q) q++; int k = 0; while (*q && *q != '\n') { if (k < 27) game[games].name[k++] = (u8)*q; q++; } if (*q) q++; }
    for (i = 0; i < fights; i++) if (info[i].game >= games) return; have_info = 1; mouse_start(); presets_start(); menu_load(); settings_tell();
    if (!a->hook(CAN_TALK, on_cantalk, 0, &orig_cantalk) || !a->hook(FIND_PART, pass, &orig_find, &orig_find) || !a->hook(SEE_SCREEN, pass, &orig_seescreen, &orig_seescreen) || !a->hook(SEE_SHIP, pass, &orig_seeship, &orig_seeship) || !a->hook(DRAW_STEP, on_draw, 0, &orig_draw)) have_info = 0, a->log("hub: the boss menu's hooks failed\n"); }
