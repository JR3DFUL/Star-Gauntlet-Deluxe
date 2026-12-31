/* adv_bot.c - test builds only (-DTEST_BOT=n): presses player 1's buttons for either Kirby. 1 fights: takes in what can be taken and gives it to the boss, keeps away from him otherwise, follows a picture that moves; 2 stands still; 3 walks and flies against every edge */
#ifdef TEST_REAL
#include "adv_bot2.c"
#endif
static void bot(u64 st) {
#ifdef TEST_REAL
    if (!dl_kirby) { int x, y; u64 b; if (bot2(&x, &y, &b)) { AT(st, 8, u64) = b; AT(st, 16, int) = x; AT(st, 20, int) = y; AT(st, 24, u64) = 0; } return; }
#endif
    int f = frames_, x = 0, y = 0; u64 b = 0; static int since, was; if (TEST_BOT == 2) goto out;
#ifdef TEST_HANDSOFF      /* nothing is pressed any more once he is beaten */
    if (dv.fight >= ADV_F_WON) goto out;
#endif
    f32 kx, ky; int full, right;      /* blocks from the picture's left edge, and from its lower edge up */
    if (dl_kirby) { kx = (f32)((dv.kx - dv.cam_x) >> 8) / 16; ky = pic_t() - pic_b() - (f32)(((dv.ky - dv.cam_y) >> 8) + ADV_FEET) / 16; full = dv.kpose >= 0x10 && dv.kpose < 0x20; right = !dv.kfacing; } else { if (!hero_()) return; kx = heroes[0].pos.x - pic_l(); ky = heroes[0].pos.y - pic_b(); full = mouth_now() > 0; right = pix_hero_right(); }
    if (full != was) was = full, since = f; f32 bx = whispy->pos.x - pic_l(), by = whispy->pos.y - pic_b() - .5f, d = bx - kx, m = d < 0 ? -d : d, e = by - ky, best = 99, bd = 0;
    for (int i = 6; i < SLOTS; i++) { Obj *o = &pool_o[i]; if (!o->live || !has(o->type, "Apple")) continue; f32 q = o->pos.x - pic_l() - kx, n = q < 0 ? -q : q, v = o->pos.y - pic_b() - .5f - ky; if (v > 1.7f || v < -1.2f) continue; if (n < best) best = n, bd = q; }
    if (TEST_BOT == 3) { int t = f % 900; x = t < 200 ? 32767 : t < 400 ? -32767 : t < 650 ? 32767 : -32767; if (t >= 400) b = t % 16 < 6 ? PAD_A : 0; }
    else if (dv.fight == ADV_F_WON || dv.fight == ADV_F_INTRO) { for (int i = 0; i < dv.ngroup; i++) if (dv.group[i].kind == ADV_K_ITEM) { f32 q = rx(dv.group[i].x) - pic_l() - kx; x = q > .3f ? 32767 : q < -.3f ? -32767 : 0; if (ry(dv.group[i].y) - pic_b() > ky + 1 && f % 20 < 8) b = PAD_A; } }
    else if (dv.fight != ADV_F_RUN) ;
    else if (dl_boss == ADV_TURTLE && ky > 4) x = 32767;      /* down from the ledge where he comes in: the Turtle waits for that */
    else if (dl_boss == ADV_ORB || dl_boss == ADV_WIZARD) { if (e > .3f && f % 14 < 5) { b = PAD_A; if (dl_kirby) y = 32767; } if (kx > 4) x = -32767; else if (kx < 2) x = 32767; else if (!right) x = 20000; else if (f % 24 < 4) b |= PAD_B; }
    else if (dl_boss == ADV_MOLE) { x = kx < 6 ? 32767 : 0; if (f % 60 > 50) b = PAD_B; if (e > .3f && f % 14 < 5) { b = PAD_A; if (dl_kirby) y = 32767; } }
    else if (full) { if ((d > 0) != right) x = d > 0 ? 20000 : -20000; else if (e > 1.2f) b = f % 50 < 14 ? PAD_A : f % 50 > 18 && f % 50 < 22 ? PAD_B : 0; else if (f - since > 24 && f % 20 < 4) b = PAD_B; }
    else if (best < 4) { if ((bd > 0) != right && best > .3f && f - since > 6) x = bd > 0 ? 20000 : -20000; else b = f - since > 20 ? PAD_B : 0; }
    else if (m < 3) { int in = d > 0 ? kx > 2.6f : kx < 13; if (in) x = d > 0 ? -32767 : 32767; else { x = d > 0 ? 32767 : -32767; b = f % 40 < 16 ? PAD_A : 0; } }
out:
#ifdef TEST_LOOKS
    if (f % 240 >= 236) b |= PAD_MINUS;
#endif
    AT(st, 8, u64) = b; AT(st, 16, int) = x; AT(st, 20, int) = y; AT(st, 24, u64) = 0; }
