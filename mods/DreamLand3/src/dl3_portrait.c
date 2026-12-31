/* dl3_portrait.c - used when the mod is made, on the player's PC and from the player's own ROM: the state from which every fight begins, and the bosses in their stages for the "up next" display of the
   rest rooms. The original's program plays the fight; taken is a real moment of it: the pose the boss shows most often, near the middle, with the stage around it and without Kirby and what is being thrown.
   Pictures are 0xAARRGGBB, 256 wide; what comes out is game data and stays on that PC. */
#include "dl3.h"
static Dl3 pd; static Dl3View pv; static struct { u32 h; int n, cost, at; } pose[256];
__declspec(dllexport) u32 dl3_make_start(const u8 *rom, u32 size, u8 *to, u32 max) { return dl3_is_rom(rom, size) && dl3_prepare(&pd, rom, size) ? dl3_pack(&pd, to, max) : 0; }
/* the figure the picture is about: Ado herself and not her painting, the two big ones of Pon & Con */
static int figure(const Dl3Group *g) { int b = pd.boss; if (g->kind != DL3_K_BOSS || (g->type != T_BOSS && g->type != T_MIDBOSS)) return 0; return b == DL3_ADO ? g->number == 0x300 : b == DL3_PONCON ? (g->number & 255) == 0 || (g->number & 255) == 2 : 1; }
static int seen(const Dl3Group *g) { return g->kind == DL3_K_BOSS || g->kind == DL3_K_ENEMY || (g->kind == DL3_K_OTHER && g->type != 6); }
static int boss_box(int *b, u32 *hash) { int n = 0; b[0] = b[1] = 9999; b[2] = b[3] = -9999; *hash = 0; for (int i = 0; i < pv.ngroup; i++) { const Dl3Group *g = &pv.group[i]; if (!figure(g)) continue; n++; *hash += g->hash;
    if (g->minx < b[0]) b[0] = g->minx; if (g->miny < b[1]) b[1] = g->miny; if (g->maxx > b[2]) b[2] = g->maxx; if (g->maxy > b[3]) b[3] = g->maxy; } return n; }
static u32 over(u32 a, u32 b) { u32 al = b >> 24; if (!al) return a; if (al == 255) return b; return (((a ^ b) & 0xfefefeu) >> 1) + (a & b & 0xffffffu) | 0xff000000u; }
/* one picture with one player from outside, who is not drawn, cannot be hurt and stays where the boss comes to the middle of the picture */
static int go(void) { Dl3Player p = {(s16)(pv.cam_x + 48), (s16)(pv.cam_y + (pv.play_h ? pv.play_h / 2 : 96)), 5, 5, 1, 1, 1, 3}; dl3_outside(&pd, 1, &p); return dl3_step(&pd, 0, &pv); }
static int begin_(const u8 *rom, u32 size, const u8 *start, u32 n, int boss) { memset(&pv, 0, sizeof pv); return dl3_start_boss(&pd, rom, size, start, n, boss, 0); }
static int ab_(int v) { return v < 0 ? -v : v; }
/* out: 256 x 224; box: the boss in it, left, top, right, bottom (the last two exclusive). -> how many lines are filled, 0 = not done */
__declspec(dllexport) int dl3_portrait(const u8 *rom, u32 size, const u8 *start, u32 n, int boss, u32 *out, int *box) {
  int best = -1, run = 0, two = boss == DL3_PONCON; if (boss < 0 || boss >= DL3_BOSSES || !begin_(rom, size, start, n, boss)) return 0; memset(pose, 0, sizeof pose);
  for (int i = 0; i < 4000 && run < 1500; i++) { int b[4], k, j = 0; u32 h; if (go() > DL3_F_RUN) break; if (pv.fight != DL3_F_RUN || pv.dark) continue; run++; k = boss_box(b, &h); if (!k || (two && k < 2) || (pv.events & DL3_E_BOSS_HURT)) continue; if (b[0] < 0 || b[1] < 0 || b[2] > 256 || b[3] > pv.play_h) continue; if (two) h = 0;
    int c = ab_((b[0] + b[2]) / 2 - 150) + ab_((b[1] + b[3]) / 2 - pv.play_h / 2) / 2 + (two ? b[2] - b[0] + b[3] - b[1] : 0); while (j < 255 && pose[j].n && pose[j].h != h) j++; if (!pose[j].n) pose[j].h = h, pose[j].cost = 1 << 30; if (pose[j].h != h) continue; pose[j].n++; if (c < pose[j].cost) pose[j].cost = c, pose[j].at = i; }
  for (int j = 0; j < 256; j++) if (pose[j].n && (best < 0 || pose[j].n > pose[best].n)) best = j; if (best < 0 || !begin_(rom, size, start, n, boss)) return 0; for (int i = 0; i <= pose[best].at; i++) go(); { u32 h; if (!boss_box(box, &h) || (!two && h != pose[best].h)) return 0; }
  static u8 z[DL3_PLAY_H][256]; static u32 fig[DL3_PLAY_H][256]; memset(z, 0, sizeof z);
  for (int i = pv.ncell - 1; i >= 0; i--) { const Dl3Cell *c = &pv.cell[i]; if (c->group >= pv.ngroup || !seen(&pv.group[c->group])) continue; for (int r = 0; r < c->size; r++) for (int k = 0; k < c->size; k++) { int x = c->x + k, y = c->y + r, q = c->px[r * c->size + k]; if (!q || x < 0 || y < 0 || x > 255 || y >= pv.play_h) continue; z[y][x] = (u8)(1 + c->depth); fig[y][x] = pv.colour[c->pal + q]; } }
  for (int y = 0; y < pv.play_h; y++) for (int x = 0; x < 256; x++) { int q = z[y][x]; u32 t = pv.far_used ? pv.far_[y][x] : 0; if (q == 1 || q == 2) t = fig[y][x]; t = over(t, pv.back[y][x]); if (q == 3) t = fig[y][x]; t = over(t, pv.mid[y][x]); if (q == 4) t = fig[y][x]; out[y * 256 + x] = over(t, pv.front[y][x]) | 0xff000000u; }
  return pv.play_h; }
