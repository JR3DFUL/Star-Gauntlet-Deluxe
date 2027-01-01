/* on Deluxe's screen: (1) the countdown Star Allies shows while Kirby lies there and can still be helped up (Scn.Step.Info.ReviveCountDown): his own layout, drawn right after Deluxe's HUD;
   (2) player two's place on the HUD with the partner's own face and name.
   Both come from one archive made by tools/makeui.py from the user's own files. The layout belongs to the HUD of the room: it is made when the fight begins and goes when the HUD goes */
#ifndef UI_CAST
#define UI_CAST 0      /* which line of ui_partner[] player two is */
#endif
/* one line for each partner: his name as Star Allies writes it (CharaName; the break as Deluxe has it for Bandana Waddle Dee), and the panes of the layout StarPartners that hold his face, the grey one, the white one */
static const struct { const u16 *name; const char *face, *grey, *white; } ui_partner[] = {
    {(const u16 *)L"Parasol\nWaddle Dee", "P_CountNum_1", "P_CountNum_2", "P_CountNum_3"},
    {(const u16 *)L"Knuckle Joe", "P_CountNum_4", "P_CountNum_5", "P_CountCircle"},
};
enum { U_NEW, U_FRAME, U_CALC, U_DRAW, U_KILL, U_DEL, U_GROUP, U_PLAY, U_PANE, U_TEXT, U_NAME, U_MAT, U_SETFRAME, U_RATE, U_TAIL, U_MOVING, U_TOTAL, U_PARTS, U_PARENT, NU };
static const u32 ui_at[NU] = {0x70f20c, 0x8ad9bc, 0x8ae474, 0x8af018, 0x8abe8c, 0x8ac9f8, 0x4bad7c, 0x8a7da0, 0x8acdf4, 0x8b1900, 0x7ead04, 0x713020, 0x70e64c, 0x70eb6c, 0x70e8f0, 0x70ddec, 0x70e530, 0x8ad478, 0x8ade1c}; static ImportFn uf[NU];
static u64 ui_hud, ui_rev, ui_pics, ui_panel; static u64 ui_grp[2][2], ui_mat[2], ui_tex[3], ui_was[2]; static volatile int ui_seen, ui_face, ui_grey;
static int ui_ncalc, ui_ndraw;
static u64 ask(Ctx *c, int k, u64 a, u64 b, u64 *second) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = a; c->x[1] = b; uf[k](c); u64 r = c->x[0]; if (second) *second = c->x[1]; for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return r; }      /* an inner function, its answer in the registers */
static u64 nat(Ctx *c, int k, int n, const u64 *a, u64 res) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; argb[1] = res; c->x[0] = P(&fakep); uf[k](c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return argb[1]; }
static u64 ui_layout(Ctx *c, u64 repos, u64 *mem, const char *name) { return nat(c, U_NEW, 3, (u64[]){repos, P(mem), P(name)}, 0); }
/* the texture place of a picture of a layout: PaneRef.Material(0), then the first of its textures */
static u64 ui_place(Ctx *c, u64 lay, const char *pane) { static u64 ref[2], out[3]; out[2] = 0; ref[0] = ask(c, U_PANE, lay, P(pane), &ref[1]); if (!ref[0]) return 0; nat(c, U_MAT, 2, (u64[]){P(ref), 0}, P(out)); u64 m = out[2]; if (!m || !(AT(m, 20, u32) & 3)) return 0; return AT(m, 24, u64) + 8; }
static void ui_text(Ctx *c, u64 lay, const char *pane, const u16 *text) { static u64 ref[2]; ref[0] = ask(c, U_PANE, lay, P(pane), &ref[1]); if (ref[0]) ask(c, U_TEXT, P(ref), P(text), 0); }
static void ui_name(Ctx *c) { ui_text(c, AT(ui_panel, 16, u64), "T_Name", ui_partner[UI_CAST].name); }

/* a layout archive for the fight that begins. The game writes into it, so each fight reads its own from the disk; it is given back ten seconds after the screen it belongs to has gone (the pictures are drawn a little
   longer), or, if a fight follows at once, when the fight after that one begins. k: which archive */
typedef struct { void *mem[2]; } ArcRoom; static ArcRoom arcs_[2]; static u64 arcs_gone; __declspec(dllimport) u32 GetTickCount(void);
static u8 *arc_room(int k, const char *rel, int *len) { ArcRoom *a = &arcs_[k]; char p[500]; mod_file(p, 500, rel); void *f = CreateFileA(p, 0x80000000u, 1, 0, 3, 0, 0); if (f == (void *)-1) { api->log("star: cannot read %s\n", p); return 0; } u32 got = 0, z = GetFileSize(f, 0);
    if (a->mem[1]) mem_give(a->mem[1]); a->mem[1] = a->mem[0]; a->mem[0] = mem_take((u64)z + 0x2000); u8 *b = a->mem[0] ? (u8 *)((P(a->mem[0]) + 0xfff) & ~0xfffull) : 0; if (b) ReadFile(f, b, z, &got, 0); CloseHandle(f); *len = (int)got; arcs_gone = 0; return b && got == z ? b : 0; }
static void ui_memory_back(void) { u64 n = 0; for (int k = 0; k < 2; k++) for (int i = 0; i < 2; i++) if (arcs_[k].mem[i]) mem_give(arcs_[k].mem[i]), arcs_[k].mem[i] = 0, n++; arcs_gone = 0; if (n) api->log("star: the memory of %d layout archives is given back\n", (int)n); }
#include "lytpic.c"

/* ---- Scn.Step.Info.ReviveCountDown, with the names of its own fields. The game's functions behind Lyt.GroupRef and Lyt.Layout are Deluxe's own ones of the same names */
static struct { int mIsValid, mIsFirstFrame, mIsShowRequested, mIsShowAnim, mAnimIndex, mAnimIndexPrev; } rcd;
enum { GR_COUNT, GR_SHOWHIDE };      /* the groups "ReviveCountdown" and "ShowHide" */
static void gr_play(Ctx *c, int g, const char *anim) { ask(c, U_PLAY, P(ui_grp[g]), P(anim), 0); }
static void gr_frame(Ctx *c, int g, f32 f) { nat(c, U_SETFRAME, 2, (u64[]){P(ui_grp[g]), fl(f)}, 0); }
static void gr_rate(Ctx *c, int g, f32 f) { nat(c, U_RATE, 2, (u64[]){P(ui_grp[g]), fl(f)}, 0); }
static int gr_moving(Ctx *c, int g) { return (int)(nat(c, U_MOVING, 1, (u64[]){P(ui_grp[g])}, 0) & 255); }
static f32 gr_total(Ctx *c, int g) { union { u32 u; f32 f; } q; q.u = (u32)nat(c, U_TOTAL, 1, (u64[]){P(ui_grp[g])}, 0); return q.f; }
static void rcd_show(Ctx *c) { if (rcd.mIsShowRequested) return; rcd.mIsShowRequested = 1; if (gr_moving(c, GR_SHOWHIDE)) gr_rate(c, GR_SHOWHIDE, rcd.mIsShowAnim ? 1 : -1); else { gr_play(c, GR_SHOWHIDE, "Show"); rcd.mIsShowAnim = 1; } api->log("star: %d countdown: show\n", frames_); }
static void rcd_hide(Ctx *c) { if (!rcd.mIsShowRequested) return; rcd.mIsShowRequested = 0; if (gr_moving(c, GR_SHOWHIDE)) gr_rate(c, GR_SHOWHIDE, rcd.mIsShowAnim ? -1 : 1); else { gr_play(c, GR_SHOWHIDE, "Hide"); rcd.mIsShowAnim = 0; } api->log("star: %d countdown: hide\n", frames_); }
/* the constructor of GameStatusMint: Step/Body/ReviveCountdown, layout StepReviveCountdown, ShowHide at the end of "Show" */
static void ui_begin(Ctx *c) {
    ui_rev = ui_pics = ui_hud = ui_panel = 0; ui_seen = ui_face = ui_grey = 0; ui_ncalc = ui_ndraw = 0; for (int i = 0; i < NU; i++) if (!uf[i]) return;
    static int len;
    u64 gs = peek(peek(peek(the_boss) + 232) + 208), hud = gs ? peek(gs + 10720) : 0, res = hud ? peek(hud + 936) : 0, repos = res ? peek(res + 8) : 0; if (!repos) { api->log("star: the HUD was not found\n"); return; }
    lpics_begin(c, repos); u8 *b = arc_room(0, "data\\ui.arc", &len); if (!b) return;
    static u64 mem[2]; mem[0] = (u64)len; mem[1] = P(b); u64 rev = ui_layout(c, repos, mem, "StepReviveCountdown"); ui_pics = ui_layout(c, repos, mem, "StarPartners"); ui_hud = hud;
    static const char *const gn[2] = {"ReviveCountdown", "ShowHide"}; int ng = 0; for (int i = 0; i < 2; i++) { u64 r = rev ? peek(rev + 656) : 0; ui_grp[i][0] = rev; ui_grp[i][1] = r && peek(r + 32) ? ask(c, U_GROUP, peek(r + 32), P(gn[i]), 0) : 0; ng += ui_grp[i][1] != 0; }
    rcd.mIsValid = 0; rcd.mIsFirstFrame = 1; rcd.mIsShowRequested = 1; rcd.mIsShowAnim = 0; rcd.mAnimIndex = rcd.mAnimIndexPrev = -1; if (ng == 2) { ui_rev = rev; gr_play(c, GR_SHOWHIDE, "Show"); nat(c, U_TAIL, 1, (u64[]){P(ui_grp[GR_SHOWHIDE])}, 0); }
    u64 pan = peek(gs + 4448 + 26256); ui_panel = pan ? pan + 16 : 0;
    api->log("star: countdown layout %d, groups %d, count runs %d pictures, partner pictures %d, panel of player two %d\n", rev != 0, ng, ui_rev ? (int)gr_total(c, GR_SHOWHIDE) : -1, ui_pics != 0, ui_panel && peek(ui_panel) != 0);
}
static void ui_step(Ctx *c) {
#ifdef UI_TEST      /* test only: he falls a second time, and nobody helps */
    if (frames_ == 1500 && nhero > 1) { AT(AT(player_(0), 592, u64), 0, int) = 0; api->log("star: %d test: player 1 has no health again\n", frames_); }
#endif
    lpics_step(c); if (!ui_rev || frames_ < 2) return; struct Down *d = &down[0]; int revivable = d->on && !d->over && !won_(); static int was;
    /* StateDeadRevivable of the main player: onStart show(); procAnim: hide() while somebody's help is charging, otherwise show(); then the count. The state after it (StateDead) begins with hide() */
    if (revivable) { if (d->charge > 0) rcd_hide(c); else rcd_show(c);
        rcd.mAnimIndexPrev = rcd.mAnimIndex; rcd.mAnimIndex = d->left / 120;
        if (rcd.mAnimIndex >= 0 && rcd.mAnimIndex < 5) { static const char *const AnimName[5] = {"CountNum1", "CountNum2", "CountNum3", "CountNum4", "CountNum5"};
            if (rcd.mAnimIndex != rcd.mAnimIndexPrev) { gr_play(c, GR_COUNT, AnimName[rcd.mAnimIndex]); sound_play(0x010001f5, -2, 1); api->log("star: %d countdown: %s of %d, %d left\n", frames_, AnimName[rcd.mAnimIndex], (int)gr_total(c, GR_COUNT), d->left); }
            gr_frame(c, GR_COUNT, (1 - (f32)(d->left % 120) / 120) * gr_total(c, GR_COUNT)); } }
    else if (was && d->over) rcd_hide(c);
    was = revivable;
    /* GameStatusMint, its part for the countdown: the words once, seen only while the main player can be helped up and not while everything stands still (OStop.Kind.All), then updateFrame */
    if (rcd.mIsFirstFrame) { rcd.mIsFirstFrame = 0; int kind = (int)peek(peek(player_(0) + 544) + 48);      /* ReviveCountdownText for Kirby, ReviveCountdown_HelperText with the name put in for anybody else */
        ui_text(c, ui_rev, "T_Text", kind == 35 ? (const u16 *)L"Save P1 Meta Knight!" : kind == 36 ? (const u16 *)L"Save P1 King Dedede!" : kind == 37 ? (const u16 *)L"Save P1 Bandana Waddle Dee!" : kind == 38 ? (const u16 *)L"Save P1 Magolor!" : (const u16 *)L"Save Kirby!"); }
    rcd.mIsValid = revivable && W.stop <= 0; if (rcd.mIsValid != ui_seen) api->log("star: %d countdown %s\n", frames_, rcd.mIsValid ? "seen" : "away"); ui_seen = rcd.mIsValid;
    static f32 one = 1; ask(c, U_FRAME, ui_rev, P(&one), 0);
}
static void ui_faces(Ctx *c) {
    if (!ui_pics || !ui_panel || !peek(ui_panel)) return; int on = friend_want && own_(1);
    if (on && !ui_face) { u64 st = peek(ui_panel + 208); ui_mat[0] = ui_place(c, st, "P_WaitW"); ui_mat[1] = ui_place(c, st, "P_WhiteFaceW"); const char *n[3] = {ui_partner[UI_CAST].face, ui_partner[UI_CAST].grey, ui_partner[UI_CAST].white}; int got = 0; for (int i = 0; i < 3; i++) { u64 p = ui_place(c, ui_pics, n[i]); ui_tex[i] = p ? AT(p, 0, u64) : 0; got += ui_tex[i] != 0; }
        api->log("star: %d partner's face: %d pictures, %d places\n", frames_, got, (ui_mat[0] != 0) + (ui_mat[1] != 0)); if (got < 3 || !ui_mat[0] || !ui_mat[1]) { ui_panel = 0; return; } ui_was[0] = AT(ui_mat[0], 0, u64); ui_was[1] = AT(ui_mat[1], 0, u64); ui_face = 1; ui_name(c); }
    u64 h = player_(1); ui_grey = down[1].on || heroes[1].hp <= 0 || (h && fallen_(h));      /* his panel's "Dead" shows the grey one */
}
/* the HUD's own turn to work out and to draw: his after it, on top */
static void ui_calc(Ctx *c, void *u) {
    (void)u; u64 l = c->x[0]; int me = l && l == ui_hud; if (arcs_gone && !ui_hud && (u32)(GetTickCount() - (u32)arcs_gone) > 10000) ui_memory_back();
    if (me && ui_face) { if (!here_()) { ui_face = 0; for (int i = 0; i < 2; i++) AT(ui_mat[i], 0, u64) = ui_was[i]; ask(c, U_NAME, ui_panel, 37, 0); api->log("star: player two's place is Deluxe's again\n"); }      /* 37: his ability number, Bandana Waddle Dee */
        else { u64 a = ui_tex[ui_grey ? 1 : 0]; for (int i = 0; i < 2; i++) { u64 t = AT(ui_mat[i], 0, u64), n = i ? ui_tex[2] : a; if (t != ui_tex[0] && t != ui_tex[1] && t != ui_tex[2]) ui_was[i] = t; AT(ui_mat[i], 0, u64) = n; } } }
    uf[U_CALC](c); if (me && ui_rev && ui_seen && here_()) { ask(c, U_CALC, ui_rev, 0, 0); if (ui_ncalc++ == 0) api->log("star: countdown worked out\n"); }
    if (me) lpics_do(c, U_CALC, 0);
}
static void ui_draw(Ctx *c, void *u) { (void)u; u64 l = c->x[0], x = c->x[1]; uf[U_DRAW](c); if (l && l == ui_hud) lpics_do(c, U_DRAW, x); if (l && l == ui_hud && ui_rev && ui_seen && here_()) { ask(c, U_DRAW, ui_rev, x, 0); if (ui_ndraw++ == 0) api->log("star: countdown drawn\n"); } }
static void ui_kill(Ctx *c, void *u) { (void)u; if (c->x[0] && c->x[0] == ui_hud) { lpics_kill(c); u64 a = ui_rev, b = ui_pics; ui_hud = ui_rev = ui_pics = ui_panel = 0; ui_face = ui_seen = 0; if (a) ask(c, U_DEL, a, 0, 0); if (b) ask(c, U_DEL, b, 0, 0); arcs_gone = GetTickCount(); api->log("star: the HUD goes, the countdown with it\n"); } uf[U_KILL](c); }
static void ui_named(Ctx *c, void *u) { (void)u; u64 p = c->x[0]; uf[U_NAME](c); if (ui_face && p == ui_panel) ui_name(c); }
static void ui_pass(Ctx *c, void *u) { uf[(int)(u64)u](c); }
static void ui_hooks(void) { for (int i = 0; i < NU; i++) if (!api->hook(G + ui_at[i], i == U_CALC ? ui_calc : i == U_DRAW ? ui_draw : i == U_KILL ? ui_kill : i == U_NAME ? ui_named : ui_pass, (void *)(u64)i, &uf[i])) { uf[i] = 0; api->log("star: screen function %d not found\n", i); } }
