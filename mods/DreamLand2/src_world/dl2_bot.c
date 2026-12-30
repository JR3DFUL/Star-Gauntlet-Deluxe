/* dl2_bot.c - test builds only (-DTEST_BOT=n): presses player 1's buttons. 1 fights: takes apples in and spits them at the tree; 2 stands still; 3 walks and flies against every edge; 4 lets apples come and hits with what he has */
/* all bosses but Whispy, either Kirby: takes in what can be taken and gives it to the boss, keeps away from him otherwise; in the sky he flies at his height and blows puffs */
static void bot2(u64 st) {
    int f = frames_, x = 0, y = 0; u64 b = 0; static int since, was; f32 kx, ky; int full, right; if (dl_kirby) { kx = (f32)(dv.kx >> 8) / 16; ky = (f32)(DL2_GROUND_Y - 7 - (dv.ky >> 8)) / 16; full = dv.kstate == DL2_KS_FULL || dv.kstate == DL2_KS_FULLAIR; right = !dv.kfacing; } else { if (!hero_()) return; kx = heroes[0].pos.x - dl_left; ky = heroes[0].pos.y - W.ground; full = mouth_now() > 0; right = pix_hero_right(); }
    if (full != was) was = full, since = f; f32 bx = whispy->pos.x - dl_left, by = whispy->pos.y - W.ground - .5f, d = bx - kx, m = d < 0 ? -d : d, e = by - ky, best = 99, bd = 0;
    for (int i = 1; i < 13; i++) { Obj *o = &pool_o[i]; if (!o->live || !has(o->type, "Apple")) continue; f32 q = o->pos.x - dl_left - kx, n = q < 0 ? -q : q, v = o->pos.y - W.ground - .5f - ky; if (v > 1.7f || v < -1.2f) continue; if (n < best) best = n, bd = q; }
    if (dv.fight == DL2_F_WON) { for (int i = 0; i < dv.ngroup; i++) if (dv.group[i].kind == DL2_K_SPARKLE) { f32 q = rx(dv.group[i].x) - dl_left - kx; x = q > .3f ? 32767 : q < -.3f ? -32767 : 0; if (ry(dv.group[i].y) - W.ground > ky + 1 && f % 20 < 8) b = PAD_A; } }
    else if (dv.fight != DL2_F_RUN) ;
    else if (dl_boss == DL2_SWEET && !dl_kirby) { f32 t = bx > 5 ? bx - 1.7f : bx + 1.7f, q = t - kx; if (by > ky + .3f && f % 14 < 5) b = PAD_A; if (q > .4f) x = 32767; else if (q < -.4f) x = -32767; else if ((d > 0) != right) x = d > 0 ? 20000 : -20000; else if (f % 24 > 18) b = PAD_B; }
    else if (dl_boss == DL2_DARK || dl_boss == DL2_SWEET) { if (e > .3f && f % 14 < 5) { b = PAD_A; if (dl_kirby) y = 32767; } if (kx > 3) x = -32767; else if (kx < 1) x = 32767; else if (!right) x = 20000; else if (f % 40 > 34) b = PAD_B; }
    else if (full) { if ((d > 0) != right) x = d > 0 ? 20000 : -20000; else if (e > 1.2f) b = f % 50 < 14 ? PAD_A : f % 50 > 18 && f % 50 < 22 ? PAD_B : 0; else if (f - since > 24 && f % 20 < 4) b = PAD_B; }
    else if (best < 3) { if ((bd > 0) != right && best > .3f && f - since > 6) x = bd > 0 ? 20000 : -20000; else b = f - since > 20 ? PAD_B : 0; }
    else if (!dl_kirby && ky > 1.5f && e < -1) x = f % 200 < 100 ? 32767 : -32767;      /* down from a platform */
    else if (m < 3) { int in = d > 0 ? kx > 1.2f : kx < 8.8f; if (in) x = d > 0 ? -32767 : 32767; else { x = d > 0 ? 32767 : -32767; b = f % 40 < 16 ? PAD_A : 0; } }
    AT(st, 8, u64) = b; AT(st, 16, int) = x; AT(st, 20, int) = y; AT(st, 24, u64) = 0; }
static void bot(u64 st) {
    if (TEST_BOT != 2) { bot2(st); return; }
    int bot_kind = TEST_BOT == 8 ? (frames_ < 900 ? 7 : 6) : TEST_BOT;      /* 5 slides, 6 swallows an apple and uses the ability at the tree (TEST_ABILITY), 7 uses it on apples, 8 first 7, then 6 */
    u64 b = 0; int x = 0, y = 0, f = frames_; static int since, last_full;
    if (dl_kirby) { int kx = dv.kx >> 8, ky = dv.ky >> 8, full = dv.kstate == DL2_KS_FULL || dv.kstate == DL2_KS_FULLAIR; if (bot_kind == 1 && dv.fight == DL2_F_RUN) { if (full != last_full) since = f, last_full = full;
            if (full) { if (dv.kfacing) x = 32767; else if (f - since > 20 && f % 16 < 4) b = PAD_B; }
            else { int best = 999, d = 0; for (int i = 0; i < dl_nhaz; i++) if (dl_haz[i].inhalable && (dl_haz[i].y >> 8) > 320) { int e = (dl_haz[i].x >> 8) - kx, m = e < 0 ? -e : e; if (m < best && (dl_haz[i].x >> 8) < 108) best = m, d = e; } if (best < 38) { if ((d < 0) != dv.kfacing && best > 6) x = d < 0 ? -32767 : 32767; else b = PAD_B; } else if (kx < 36) x = 32767; else if (kx > 64) x = -32767; } }
        else if (bot_kind == 1 && dv.fight == DL2_F_WON) for (int i = 0; i < dv.ngroup; i++) if (dv.group[i].kind == DL2_K_SPARKLE) { int sx = dv.group[i].x >> 8, sy = dv.group[i].y >> 8; x = sx > kx + 4 ? 32767 : sx < kx - 4 ? -32767 : 0; if (ky > sy + 4) y = 32767; } }
    else { u64 h = hero_(); if (!h) return; f32 kx = heroes[0].pos.x - dl_left, ky = heroes[0].pos.y - W.ground; int full = mouth_now() > 0, right = pix_hero_right(); if (full != last_full) since = f, last_full = full;
        if (bot_kind == 7 && ability_now()) { f32 best = 99, d = 0; for (int i = 1; i < 13; i++) { Obj *o = &pool_o[i]; if (!o->live || !has(o->type, "Apple") || o->pos.y - W.ground > 1.4f) continue; f32 e = o->pos.x - dl_left - kx, m = e < 0 ? -e : e; if (m < best) best = m, d = e; } if (kx < 2.2f && f % 90 < 60) x = 20000; else if (best < 5) { if ((d > 0) != right) x = d > 0 ? 20000 : -20000; else { b = f % 60 < 54 ? PAD_B : 0; static int n, l; if (f % 8 == 0 && f != l && n++ < 120 && (l = f)) for (int i = 1; i < 13; i++) if (car[i].made && pool_o[i].live) { u64 q = contact(car[i].e); api->log("bot: %d B %d right %d, apple %d at %d %d from him, stand-in there %d %d, body %d %d, ability %d, his health %d\n", f, (int)b, right, i, m_(pool_o[i].pos.x - heroes[0].pos.x), m_(pool_o[i].pos.y - heroes[0].pos.y), m_(car[i].x - pool_o[i].pos.x), m_(car[i].y - pool_o[i].pos.y), q ? (int)(peek(q + 240) & 255) : -1, q ? (int)(peek(q + 240) >> 8 & 255) : -1, ability_now(), dv.boss_health); } } } else if (kx < 3) x = 20000; else if (kx > 4) x = -20000; }
        else if (bot_kind == 6 && ability_now()) { if (kx < 3.6f) x = 32767; else if (kx > 5) x = -32767; else if (!right) x = 20000; else b = f % 60 < 40 ? PAD_B : 0; }
        else if (bot_kind >= 6 && full) y = f - since > 30 ? -32767 : 0;
        else if (bot_kind == 1 || bot_kind == 4 || bot_kind >= 6) { if (full) { if (!right) x = 20000; else if (f - since > 40 && f % 24 < 4) b = PAD_B; } else if (dv.fight == DL2_F_RUN) { f32 best = 99, d = 0; for (int i = 1; i < 13; i++) { Obj *o = &pool_o[i]; if (!o->live || !has(o->type, "Apple") || (o->pos.y - W.ground > 2.2f && !dl_held[i].hold) || o->pos.x > dl_left + 6.8f) continue; f32 e = o->pos.x - dl_left - kx, m = e < 0 ? -e : e; if (m < best) best = m, d = e; }
                if (best < 3.2f) { if ((d > 0) != right && best > .3f && !dl_held[0].hold) x = d > 0 ? 20000 : -20000; else b = f - since > 30 ? PAD_B : 0; } else if (kx < 2.5f) x = 32767; else if (kx > 4) x = -32767; }
            else if (dv.fight == DL2_F_WON && bot_kind == 4) for (int i = 0; i < dv.ngroup; i++) if (dv.group[i].kind == DL2_K_SPARKLE) { f32 e = rx(dv.group[i].x) - dl_left - kx; x = e > .3f ? 32767 : e < -.3f ? -32767 : 0; if (ry(dv.group[i].y) > heroes[0].pos.y + .5f && f % 20 < 8) b = PAD_A; } }
        if (bot_kind == 5) { int t = f % 60; y = t < 12 ? -32767 : 0; b = t >= 6 && t < 10 ? PAD_A : 0; if (t >= 28 && t < 50) x = kx > 3 ? -32767 : 0; if (t >= 50) x = 20000; }      /* slides against the tree and whatever lies there */
        if (bot_kind == 3) { int t = f % 900; x = t < 200 ? 32767 : t < 400 ? -32767 : t < 650 ? 32767 : -32767; if (t >= 400) b = t % 16 < 6 ? PAD_A : 0; } (void)ky; }
#ifdef TEST_LOOKS
    if (f % 240 >= 236) b |= PAD_MINUS;
#endif
#ifdef TEST_PAUSE
    if (f >= TEST_PAUSE && f < TEST_PAUSE + 4) b |= PAD_PLUS;
#endif
    AT(st, 8, u64) = b; AT(st, 16, int) = x; AT(st, 20, int) = y; AT(st, 24, u64) = 0; }
