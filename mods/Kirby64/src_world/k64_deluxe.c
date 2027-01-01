/* k64_deluxe.c - the bosses of Kirby 64 (2000) in Deluxe: the half of k64_host.c that is different when the world comes from k64_world.c. Made after dl3_deluxe.c (Dream Land 3).
   K64_FIGHT=0..24: which fight (src/k64.c). The players of Deluxe play, one to four, with their own moves, breath, copies, damage and bars; the original's program tries each of them where it would try its own Kirby.
   K64_ROM = the player's own game, K64_COLOURS = the table made when the mod was made (tools/k64_carrier.py). Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
__declspec(dllimport) u32 GetEnvironmentVariableA(const char *, char *, u32); __declspec(dllimport) int SetEnvironmentVariableA(const char *, const char *);
#undef lost
#undef held
#define VIEW_ROWS 240.f     /* so many of the original's lines the screen shows: as many as its own did, 172 of them are the room */
#define VIEW_UP 32.f        /* lines free above it, for Deluxe's bar; below it comes Deluxe's panel, where the original has its own */
#define SIDE 10.f           /* how close to the picture's edges a player comes, in points */
#define END_MOST 4200       /* the original says itself when the beaten boss' end is over; measured offline up to 3222 frames (fight 2); so many at most, so that nothing can hang */
#define HBARS 6             /* the original's health */
#define STAR 52.f           /* Deluxe's points for a star: one of the original's */
#define ROOM_W 34           /* Deluxe's room, in blocks */
static f32 *place_of(u64 h) { return &AT(AT(h, 264, u64), 32, f32); }
static int hp_of(u64 h) { return AT(AT(h, 592, u64), 0, int); }
static int number(const char *name, int none, int top) { char b[16]; u32 n = GetEnvironmentVariableA(name, b, 16); int v = 0; if (n < 1 || n > 2) return none; for (u32 i = 0; i < n; i++) { if (b[i] < '0' || b[i] > '9') return none; v = v * 10 + b[i] - '0'; } return v > top ? none : v; }

/* ---- the boss: Deluxe's unseen boss gets the original's size, only takes blows, and what they are worth goes to the original's program */
static ImportFn f_clear, f_body; static void pass_(Ctx *c, void *u) { (*(ImportFn *)u)(c); }
static void callf(Ctx *c, ImportFn f, int n, const u64 *a) { u64 keep[31]; if (!f) return; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; for (int i = 0; i < n; i++) argb[2 + i] = a[i]; fakef.args = argb + 2; argb[1] = 0; c->x[0] = (u64)&fakep; f(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; }
static void body(Ctx *c) {      /* a body only while the original can be struck; made anew when it comes back or has another size */
    u64 cl = peek(the_boss + 1080); if (!cl) return; static int had; static f32 hr; int b = kv.state == K64_RUN && kw_main_hit; if (frames_ < 3) { had = -1; if (frames_ < 2) return; }
    if (b && (had != 1 || kw_main_r > hr * 1.1f || kw_main_r < hr * .9f)) { hr = kw_main_r; static f32 from[2], to[2]; callf(c, f_clear, 1, (u64[]){cl}); callf(c, f_body, 5, (u64[]){cl, 0, fl(hr), P(from), P(to)}); static int n; if (n++ < 60) api->log("k64: %d his body: %d thousandths of a block, he is at %d %d of the picture\n", frames_, m_(hr), (int)kp_sx(&map, pool_o[0].pos.x), (int)kp_sy(&map, pool_o[0].pos.y)); had = 1; }
    else if (!b && had) { callf(c, f_clear, 1, (u64[]){cl}); had = 0; } call(c, F_HITONLY, 1, (u64[]){cl}); }
static int ability_now(void) { u64 h = hero_(), a = h ? peek(h + 544) : 0; return a ? (int)peek(a + 48) : 0; }
/* Deluxe's ability -> the original's (1 fire 2 stone 3 ice 4 needle 5 bomb 6 spark 7 cutter, 0 none of them) */
static const u8 kind_of_blow[33] = {[2] = 7, [5] = 1, [6] = 4, [7] = 6, [8] = 6, [9] = 2, [15] = 5, [18] = 3}; static const u8 gives[8] = {0, 5, 9, 18, 6, 15, 8, 2};      /* and back */
static int element_now(void) { int a = ability_now(); return a > 0 && a < 33 ? kind_of_blow[a] : 0; }
/* fight 5: he feels in each of his seven forms only that form's ability, or the piece he has thrown in it, spat back (801dbbcc: its table 801ef618 names the piece, 801ef5fc the ability). Each piece gives just that ability, so a star made of one counts as it; in all other fights a star has none, as in the original */
static u8 mouth_[4]; static int element_of(void) { int e = element_now(); return e || kw_fight != 5 ? e : mouth_[who]; }
static K64Told told; static struct { f32 v; int serial; } due_[4][SLOTS]; static struct { int given, early, late; f32 points; } blows;
static void strike(int slot, f32 v, int e) { if (told.nstrike < 8) told.strike[told.nstrike++] = (K64Strike){who, kw_thing[slot].slot, v, e, 0}; }
/* a blow of so many of Deluxe's points: a star of Deluxe's is a star of the original's, everything else by the same measure, given as soon as it is worth half a star. What is gathered belongs to the thing that was struck; a small thing, one that could be drawn in, feels every blow, as in the original */
static void blow(int cut, int slot) {
    if (cut <= 0) return; if (kv.state == K64_WAIT) blows.early++; else if (kv.state != K64_RUN) blows.late++; if (kv.state != K64_RUN) { api->log("k64: %d a blow of %d does not count now (state %d)\n", frames_, cut, kv.state); return; } int keep = who; who = hitter(); if (!slot) slot = kw_main; int small = slot != kw_main && pool_o[slot].vac_res == 0; if (due_[who][slot].serial != kw_thing[slot].serial) due_[who][slot].serial = kw_thing[slot].serial, due_[who][slot].v = 0; f32 v = due_[who][slot].v += (f32)cut / STAR; if (small || v >= .5f) { due_[who][slot].v = 0; strike(slot, v < 1 ? 1 : v, element_of()); blows.given++; blows.points += v; }
    static int n; if (n++ < 400) api->log("k64: %d player %d: a blow of %d, ability %d: %s, his bar %d of %d thousandths\n", frames_, who + 1, cut, ability_now(), small ? "given to a small thing" : v >= .5f ? "given" : "kept until there is more", m_(kv.hp), m_(kv.hp_max)); who = keep; }
static int star_on(int slot) { int keep = who; who = hitter(); if (kv.state == K64_RUN) strike(slot, 1, element_of()); who = keep; return 1; }
/* Deluxe's boss is armoured until it reels for the first time (two switches of its damage reactor): every blow would be worth nothing */
static void bare(void) { u64 b = kv.state <= K64_RUN ? AT(the_boss, 984, u64) : 0; if (b) AT(b, 20, u8) = 0, AT(b, 28, u8) = 0; }
static void health(Ctx *c) { (void)c; u32 *h = AT(the_boss, 1032, u32 *); if (!h || !whispy) return; bare(); read_off(); int cut = struck_; struck_ = 0; blow(cut, 0); static f32 was; if (kv.hp != was) { static int n; if (n++ < 300) api->log("k64: %d his bar goes from %d to %d of %d thousandths\n", frames_, m_(was), m_(kv.hp), m_(kv.hp_max)); was = kv.hp; } }

/* ---- the players */
static void loses(Ctx *c, u64 h) { safe_(c, h, 0); AT(AT(h, 592, u64), 0, int) = 1; call(c, F_HURT, 3, (u64[]){h, 1, 0}); }
/* what a touch costs: the original's points, of 6, as a share of the health he has here. Deluxe itself takes its own number first; its flinch and its moment of safety stay */
static void pain(Ctx *c) {
    if (!lost_[who]) return; u64 h = hero_(); if (!h) return; if (!struck_by || frames_ - struck_at >= 20) struck_by = 0; if (!struck_by && !hurt_[who].on) { int *hp = &AT(AT(h, 592, u64), 0, int);
        /* what strikes another player stands where that one is, and Deluxe lets it touch who is beside them too. The original asks for each player by himself: whom it has not touched gets it back at once */
        for (int i = 0; i < 4 && *hp > 0; i++) if (i != who && frames_ >= struck_at_[i] && frames_ - struck_at_[i] < 20) { f32 dx = heroes[i].pos.x - heroes[who].pos.x, dy = heroes[i].pos.y - heroes[who].pos.y; if (dx * dx + dy * dy > 9) continue; int was = *hp; *hp += lost_[who]; heroes[who].hp = *hp; bar_(c, h, 1); static int m; if (m++ < 60) api->log("k64: %d player %d stood beside player %d, who was struck: from %d back to %d\n", frames_, who + 1, i + 1, was, *hp); return; }
        api->log("k64: %d player %d hurt for %d by nothing of the original, %d left\n", frames_, who + 1, lost_[who], *hp); return; }
    Obj *k = ME; int m = hurt_[who].points, *hp = &AT(AT(h, 592, u64), 0, int), want = (m * k->hp_max + HBARS - 1) / HBARS, more = want - lost_[who]; hurt_[who].on = 0; api->log("k64: %d player %d hurt, %d of %d: %d of %d\n", frames_, who + 1, m, HBARS, want, k->hp_max); struck_by = 0; if (more <= 0 || *hp <= 0) return;
    if (*hp > more) { *hp -= more; k->hp = *hp; bar_(c, h, 0); } else loses(c, h); }
/* what strikes one player must not touch who stands beside them: these are safe for as long as it is there (Deluxe's own switch for that), unless the original touches them as well */
static void shields(Ctx *c) {
    for (int i = 0; i < 4; i++) { u64 h = i < nhero ? player_(i) : 0; int by = 0; if (!h) { shield_[i] = 0; continue; }
        if (kv.state == K64_RUN && !beaten && !striker_[i].made && !hurt_[i].on && hp_of(h) > 0 && !fallen_(h) && !heroes[i].captor) for (int j = 0; j < nhero; j++) if (j != i && striker_[j].made) { f32 dx = heroes[j].pos.x - heroes[i].pos.x, dy = heroes[j].pos.y - heroes[i].pos.y; if (dx * dx + dy * dy <= 9) by = j + 1; }
        if (by && !shield_[i] && !is_safe(h)) { shield_[i] = h; safe_(c, h, 1); static int n; if (n++ < 200) api->log("k64: %d player %d stands beside player %d, who is struck, and is kept out of it, health %d\n", frames_, i + 1, by, hp_of(h)); }
        else if (!by && shield_[i]) { shield_[i] = 0; safe_(c, h, 0); static int n; if (n++ < 200) api->log("k64: %d player %d can be struck again, health %d\n", frames_, i + 1, hp_of(h)); } } }
static KpRoom room_[4]; static int nobody_, fire_[4], shots_, fired_[4];
/* the last boss (fight 6): the original has its Kirby carried round it in the air, and he can only shoot. Everybody flies by himself, with Deluxe's own flight, and has a lowest place; B or Y is the original's shot, made by its own routine from where he is */
static int flies(void) { return kv.flying; }
/* what the players' breath has, and what they have swallowed, for the original's own thing to go the same way */
static void holding(void) { told.nheld = 0; for (int s = 20; s < SLOTS && told.nheld < 8; s++) { const Obj *o = &pool_o[s]; if (!o->live || !(kw_held[s].hold || o->dying)) continue; KpRoom r = kp_room(&map, &kv, o->pos.x, o->pos.y); if (r.ok) told.held[told.nheld++] = (K64Held){kw_thing[s].slot, kw_thing[s].serial, o->dying != 0, r.x, r.up, r.z}; } }
/* everybody's place in the room, from the picture that he stands in; the first who is up is where the original's own Kirby is put, and the camera with him */
static void outside(void) {
    int n = nhero < 1 ? 1 : nhero > 4 ? 4 : nhero, lead = -1; told.players = n; for (who = 0; who < n; who++) { u64 h = hero_(); Obj *k = ME; K64One *p = &told.p[who]; *p = (K64One){0}; if (!h || !k->live || fallen_(h) || k->hp < 1) { room_[who].ok = 0; fire_[who] = 0; continue; } f32 *l = place_of(h); if (flies()) { *p = (K64One){1, (u8)(is_safe(h) || hurt_[who].on || k->captor != 0), 0, 0, 0, 14, 0, 1, fire_[who], kp_sx(&map, l[0]), kp_sy(&map, l[1] + .5f)}; if (fire_[who]) shots_++, fired_[who]++; fire_[who] = 0; room_[who].ok = 0; if (lead < 0) lead = who; continue; } room_[who] = kp_room(&map, &kv, l[0], l[1]); const KpRoom *r = &room_[who]; if (!r->ok) continue;
        f32 u = map.per / r->unit; *p = (K64One){1, (u8)(is_safe(h) || hurt_[who].on || k->captor != 0), r->x, r->up, r->z, 14 < u * .45f ? 14 : u * .45f, u * .5f}; if (lead < 0) lead = who; }
    who = 0; told.follow = lead >= 0; nobody_ = lead < 0; if (lead >= 0) told.along = room_[lead].along, told.y = room_[lead].up; holding(); static int odd; odd ^= 1; sh_tell(&told, odd); told.nstrike = 0; }
/* the boss is beaten: his end runs on by itself, nobody is struck any more */
static void lets_end(void) { static int odd; for (int i = 0; i < 4; i++) told.p[i].safe = 1; odd ^= 1; told.nstrike = told.nheld = 0; sh_tell(&told, odd); }
static void pains(void) { K64Hurt q; while (sh_hurts(&q)) { if (kv.state != K64_RUN || q.who < 0 || q.who > 3 || hurt_[q.who].on) continue; int s = 0; for (int i = 20; i < SLOTS; i++) if (kw_thing[i].used && kw_thing[i].slot == q.by) s = i; hurt_[q.who].on = 1; hurt_[q.who].slot = s && s != kw_main ? s : kw_main; hurt_[q.who].points = q.strength < 1 ? 1 : (int)q.strength; hurt_[q.who].till = frames_ + 20; static int n; if (n++ < 300) api->log("k64: %d the original's %d touches player %d, %d of %d points\n", frames_, q.by, q.who + 1, hurt_[q.who].points, HBARS); } }

/* ---- the picture's own place, and the ground */
static f32 aloft_[4], slip_most, off_most; static int cleared, ends_;
/* after all has been moved by whole blocks, or somebody has been put elsewhere: Deluxe takes its players to their new places in one sweep, and the ground there would stop them on the way. For that step there is no ground, and they are put again, ten times at most (as in dl3_deluxe.c) */
static f32 stay_[4][2]; static int bare_; static void moved(void) { bare_ = 10; for (int i = 0; i < 4; i++) { u64 h = player_(i); if (h) { f32 *l = place_of(h); stay_[i][0] = l[0]; stay_[i][1] = l[1]; } } }
static void stay(void) { if (!bare_) return; int far = 0; for (int i = 0; i < 4; i++) { u64 h = player_(i); if (!h || fallen_(h)) continue; f32 *l = place_of(h), dx = l[0] - stay_[i][0], dy = l[1] - stay_[i][1]; if (dx * dx + dy * dy < 1) { if (dy < 0) l[1] = stay_[i][1]; continue; } far = 1; l[0] = l[3] = stay_[i][0]; l[1] = l[4] = stay_[i][1]; }
    if (!far) bare_ = 0; else if (!--bare_) { static int n; if (n++ < 20) api->log("k64: %d a player does not stay where he was put\n", frames_); } }
static void shift(f32 dx) { map.cx += dx; for (int i = 0; i < 4; i++) { u64 h = player_(i); if (!h) continue; f32 *l = place_of(h); l[0] += dx; l[3] += dx; heroes[i].pos.x += dx; } la_all_off(); moved(); static int n; if (n++ < 60) api->log("k64: %d the picture comes to the edge of Deluxe's room: all moves by %d blocks\n", frames_, (int)dx); }
/* some rooms go down by more than Deluxe's room has below his ground (fights 13 and 23: twelve blocks and more), and there Deluxe takes its Kirby for fallen out of the room: before anybody is that low, all moves up by whole blocks; and down again when the picture's upper edge comes too high */
#define ROOM_LOW 2.f
#define ROOM_TOP 46.f
static void lift(f32 dy) { map.cy += dy; map.level_y += dy; for (int i = 0; i < 4; i++) { u64 h = player_(i); if (!h) continue; f32 *l = place_of(h); l[1] += dy; l[4] += dy; aloft_[i] += dy; heroes[i].pos.y += dy; } la_all_off(); moved(); static int n; if (n++ < 60) api->log("k64: %d the picture comes to the %s of Deluxe's room: all moves by %d blocks\n", frames_, dy > 0 ? "bottom" : "top", (int)dy); }
static void lifts(void) { if (flies() || kv.state == K64_WAIT) return; f32 low = 1e9f; for (int i = 0; i < 4; i++) { u64 h = player_(i); if (h && hp_of(h) > 0 && !fallen_(h)) { f32 y = place_of(h)[1]; if (y < low) low = y; } } if (low > 1e8f) return; if (low < ROOM_LOW) lift((f32)(int)(ROOM_LOW + 12 - low)); else if (pic_t() > ROOM_TOP && low > ROOM_LOW + 14) lift(-(f32)(int)(low - ROOM_LOW - 12)); }
/* a new picture: the map follows the original's camera, and whoever stands on a place of the room goes with it */
static void picture(Ctx *c) {
    int fresh, s = sc_take(c, &fresh); if (fresh && s >= 0) kv_was = kv, kv = sh_view[s]; { int q = (int)sh_says; if (running && kw_mapped && q >= K64_OVER && kv.state != q && kv.state != K64_STOPPED) { kv.state = q; api->log("k64: %d the original has left the fight (state %d)%s\n", frames_, q, q == K64_STOPPED ? ": IT HAS LOST ITS WAY, this fight cannot go on" : ""); } }
    if (!fresh || s < 0 || !kw_mapped || kv.state == K64_WAIT) return; KpMap b = map; int lead = 0; while (lead < 3 && !room_[lead].ok) lead++; kp_next(&map, &kv_was, &kv, &room_[lead]);
    for (int i = 0; i < 4; i++) { u64 h = player_(i); f32 dx, dy; if (!h || !room_[i].ok || !kp_carry(&b, &kv_was, &map, &kv, &room_[i], &dx, &dy)) continue; f32 e = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy); if (e > slip_most) slip_most = e; if (e < .0005f) continue; f32 *l = place_of(h); l[0] += dx; l[1] += dy; l[3] += dx; l[4] += dy; heroes[i].pos.x += dx; heroes[i].pos.y += dy; }
    { int by = pic_l() < 1 ? (int)(ROOM_W - 1 - pic_r()) : pic_r() > ROOM_W - 1 ? -(int)(pic_l() - 1) : 0; if (by) shift((f32)by); /* 0: the picture is as wide as the room */ } lifts(); W.left = pic_l(); W.right = pic_r(); W.view = (Box2){{pic_l(), pic_b()}, {pic_r(), pic_t()}}; }
static void ground_(Ctx *c) { if (!cleared) cleared = pix_solid_begin(); if (kv.water || flies() || bare_) { la_ground(c, 0, 0); return; }      /* nobody stands there: swims(), in_air() */ static LaColumn p[66 * K64_FLOORS]; la_ground(c, p, la_columns(&map, &kv, px_floor(pic_l()) - 1, pic_r() + 1, p, 66 * K64_FLOORS)); }
/* a room under water. Before the game lets a player swim it asks 8c238c (the room's land manager, a point, a layer) whether there is water at that point: in the original's picture there is, everywhere. The moves are Deluxe's own then */
static u64 wet_man; static ImportFn orig_wet; static void wet(Ctx *c, void *u) { u64 man = c->x[0], at = c->x[1]; int lay = (int)c->x[2]; (void)u; f32 x = 0, y = 0; int mine = kv.water && wet_man && man == wet_man && !lay && at && running && GetTickCount() - last_tick < 1500; if (mine) x = AT(at, 0, f32), y = AT(at, 4, f32); orig_wet(c);
    if (mine && x > pic_l() - 1 && x < pic_r() + 1 && y > pic_b() - 1 && y < pic_t() + 1) c->x[0] = 1; }
/* the original's current takes everybody with it, each by what it is at his place (a step of the original is two frames), and the room's own walls hold him: they are asked from his middle, in four ways */
static int carried_, held_up; static void swims(Ctx *c) {
    (void)c; u64 h = hero_(); if (!h || fallen_(h) || (beaten && hp_of(h) <= 0)) return; f32 *l = place_of(h); const K64Free *q = &kv.free[who]; f32 a = kp_x(&map, 10 + SIDE), b = kp_x(&map, 310 - SIDE), t = pic_t() - .9f, g = pic_b(); KpRoom r = kp_room(&map, &kv, l[0], l[1]); if (!r.ok) { if (l[0] < a) l[0] = a; if (l[0] > b) l[0] = b; return; }
    f32 u = r.unit / map.per; if (!beaten) l[0] += kv.flow[who].along * .5f * u, l[1] += kv.flow[who].up * .5f * u; if (!beaten && (kv.flow[who].along || kv.flow[who].up)) carried_++;
    if (q->ok) { f32 d = (r.x - q->x) * q->wx + (r.z - q->z) * q->wz, x0 = l[0] - d * u, y0 = l[1] - r.up * u; if (q->back < 1e8f && x0 - (q->back - 14) * u > a) a = x0 - (q->back - 14) * u; if (q->on < 1e8f && x0 + (q->on - 14) * u < b) b = x0 + (q->on - 14) * u; if (q->low > -1e8f && y0 + q->low * u > g) g = y0 + q->low * u; if (q->high < 1e8f && y0 + (q->high - 28) * u < t) t = y0 + (q->high - 28) * u; }
    f32 x = l[0], y = l[1]; if (a <= b) { if (l[0] < a) l[0] = a; if (l[0] > b) l[0] = b; } if (g <= t) { if (l[1] < g) l[1] = g; if (l[1] > t) l[1] = t; } if (x != l[0] || y != l[1]) held_up++; }
/* in the air. Who is lost stays where he was for 60 frames and then falls out of the picture; after the win nobody sinks (as in dl3_deluxe.c) */
#define LOST_STILL 60
#define LOWEST 176.f        /* the lowest point of the picture for the feet: the original's own Kirby comes down to 165 with his middle */
static int won_air[4], lost_air[4];
static void tell_floor(f32 y) { char t[12]; int v = (int)(y * 1000), n = 0, k = 1; if (v < 1) return; while (k * 10 <= v) k *= 10; for (; k; k /= 10) t[n++] = (char)('0' + v / k % 10); t[n] = 0; SetEnvironmentVariableA("STAR_FLOOR", t); }      /* for a walk module beside this one, whose original Kirby falls by himself */
static void in_air(void) {
    u64 h = hero_(); if (!h) return; f32 *l = place_of(h), a = kp_x(&map, 10 + SIDE), b = kp_x(&map, 310 - SIDE), t = pic_t() - .9f, g = kp_y(&map, LOWEST); if (hp_of(h) <= 0 || fallen_(h)) { if (!won_air[who]) { if (lost_air[who]++ < LOST_STILL) l[1] = aloft_[who]; return; } } else lost_air[who] = 0;
    if (kv.state == K64_WON || kv.state == K64_OVER) { won_air[who]++; if (l[1] < aloft_[who]) l[1] = aloft_[who]; } if (l[0] < a) l[0] = a, ends_++; if (l[0] > b) l[0] = b, ends_++; if (l[1] > t) l[1] = t; if (l[1] < g) l[1] = g; aloft_[who] = l[1]; if (!who) tell_floor(g); }
/* the picture's edges and the ends of the path: nobody is ever out of it. Who is below the picture is put on the ground again. Also after the win, for as long as the players can still run about: Deluxe's own floor is gone in this room */
static void edges(Ctx *c) {
    if (flies()) { in_air(); return; } if (kv.water) { swims(c); return; } u64 h = hero_(); if (!h || fallen_(h) || (beaten && hp_of(h) <= 0)) return; f32 *l = place_of(h), a = kp_x(&map, 10 + SIDE), b = kp_x(&map, 310 - SIDE), t = pic_t() - .9f; int f = -1, e = -1; for (int i = 0; i < K64_PLACES; i++) if (kv.place[i].path) { if (f < 0) f = i; e = i; } if (f >= 0) { f32 p = kp_x(&map, kv.place[f].sx), q = kp_x(&map, kv.place[e].sx); if (p > a) a = p; if (q < b) b = q; }
    if (l[0] < a) l[0] = a, ends_++; if (l[0] > b) l[0] = b, ends_++; if (l[1] > t) l[1] = t; int y; f32 off; int on = kp_column(&map, &kv, l[0], &y, &off); f32 g = (f32)y + off;
    { KpFloor q[K64_FLOORS]; int m = kp_floors(&map, &kv, l[0], q); for (int i = 0; i < m; i++) if (!q[i].through && l[1] < q[i].y && l[1] > q[i].y - 1.2f) { if (q[i].y - l[1] > off_most) off_most = q[i].y - l[1]; l[1] = q[i].y; break; } }      /* on a slanted ground the picture's ground is a little higher than the piece he stands on */
    /* a floor is deeper than the picture shows: he falls on at its lower edge until the camera, which follows the first who is up, has come after him; another player whom it does not follow is put back after a second and a half */
    { KpFloor q[K64_FLOORS]; int m = kp_floors(&map, &kv, l[0], q), deep = 0, lead = 0; static int held[4]; while (lead < 3 && !room_[lead].ok) lead++; for (int i = 0; i < m; i++) deep |= q[i].y < pic_b() - .2f; if (l[1] > pic_b() + 1) held[who] = 0; if (!beaten && deep && l[1] < pic_b() + .1f && (who == lead || held[who] < 90)) { if (!held[who]++) { static int n; if (n++ < 60) api->log("k64: %d player %d falls on below the picture, %d blocks more\n", frames_, who + 1, (int)(l[1] - q[m - 1].y)); } l[1] = pic_b() + .1f; return; } }
    if (!bare_ && l[1] < pic_b() - .5f) { f32 best = 1e9f, to = l[0], up = on ? g : pic_b(); for (f32 x = a; x < b; x += .5f) if (kp_column(&map, &kv, x, &y, &off) && (x > l[0] ? x - l[0] : l[0] - x) < best) best = x > l[0] ? x - l[0] : l[0] - x, to = x, up = (f32)y + off; l[0] = l[3] = to; l[1] = l[4] = up + 1; moved(); static int n; if (n++ < 40) api->log("k64: %d player %d was below the picture, put to %d %d\n", frames_, who + 1, m_(to), m_(up)); } }
static ImportFn orig_swallow; static void swallow(Ctx *c, void *u) { (void)u; u64 q = c->x[0], e = running && q ? peek(q + 40) : 0; if (e) for (int i = 0; i < 4; i++) if (striker_[i].made && striker_[i].e == e) AT(e, 68, int) = 0; orig_swallow(c); }
/* who has swallowed it: the nearest. What it would give stays in his next star (element_of) */
static void gulp(Obj *o) { f32 best = 1e9f; int at = 0; for (int i = 0; i < nhero; i++) { f32 dx = heroes[i].pos.x - o->pos.x, dy = heroes[i].pos.y - o->pos.y, d = dx * dx + dy * dy; if (heroes[i].live && d < best) best = d, at = i; } mouth_[at] = kw_power[slot_of(o)]; api->log("k64: %d player %d has swallowed %d, it gives %d\n", frames_, at + 1, slot_of(o), mouth_[at]); }
static int ability_of(Obj *o) { return gives[kw_power[slot_of(o)] & 7]; }
static ImportFn orig_dead; static void dead_check(Ctx *c, void *u) { (void)u; idle++; u64 h = peek(c->x[0]); if (here_() && h && whispy && (kv.state == K64_WON || kv.state == K64_OVER)) for (int i = 0; i < 4; i++) if (known[i] == h && hp_of(h) <= 0) AT(AT(h, 592, u64), 0, int) = 1; orig_dead(c); }      /* nobody falls any more once he is beaten */

/* ---- the picture */
static void curtains(void) {      /* round the original's picture there is nothing; what Deluxe's players have beyond its edges is not seen there either */
    static u8 one[8 * 40]; static const u32 dark[2] = {0, 0x000000}; if (!one[0]) for (int i = 0; i < 320; i++) one[i] = 1; f32 l = pic_l(), r = pic_r(), b = pic_b(), z = 3; PixThing t = {one, 8, 40, dark, 2, 77, {l - 4, b - 8, z}, 1, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(140, &t); t.at.x = r + 4; pix_draw(141, &t); PixThing d = {one, 40, 8, dark, 2, 78, {(l + r) * .5f, b - 8, z}, 1, 0, PIX_LOOK_SPRITE, 0, 0}; pix_draw(142, &d); d.at.y = pic_t(); pix_draw(143, &d); }
static int showing; static void show_off(const char *why) { sh_leave(); if (!showing) return; showing = 0; sc_on = 0; pix_ortho(0, 0, 0); pix_view(0, 0, 0); pix_hide_stage(0); pix_hide_boss(0); api->log("k64: the picture is the game's again (%s)\n", why); }
static u32 place_tick; static ImportFn orig_place, orig_new; static void place(Ctx *c, void *u) { (void)u; place_tick = GetTickCount(); if (showing && (!running || peek(c->x[0]) != boss_home)) show_off("another place's camera"); orig_place(c); }
static void new_kirby(Ctx *c, void *u) { u64 m = c->x[0]; (void)u; if (running && (!px_hero || !px_body() || m == px_body())) { running = 0; boss_home = 0; show_off("a new room"); } orig_new(c); }
static void show(Ctx *c) {
    int on = running && the_boss && boss_home && px_comp == boss_home && kw_mapped; if (!on) { if (showing) { show_off("no fight here"); pix_begin(c); pix_end(c); } return; } if (!showing) { showing = 1; api->log("k64: %d the original's picture is on\n", frames_); }
    f32 rows = VIEW_ROWS / map.per; pix_ortho(1, rows, 0); pix_view(1, map.cx, pic_t() + VIEW_UP / map.per - rows / 2); pix_hide_stage(1); pix_hide_boss(1); pix_hide_kirby(0); sc_on = 1; pix_begin(c); pix_backdrop(0, -20); sc_place(c, (PixV3){map.cx, map.cy, 0}, 172 / map.per, -3, 2); curtains(); pix_end(c); }
static int won_at, clock_off, skip_may, skip_press; static u8 plus_[5];
#define SKIP_FROM 300
enum { PAD_A = 1, PAD_B = 2, PAD_X = 4, PAD_Y = 8, PAD_L = 0x40, PAD_R = 0x80, PAD_ZL = 0x100, PAD_ZR = 0x200, PAD_PLUS = 0x400, PAD_MINUS = 0x800, PAD_LEFT = 0x1000, PAD_UP = 0x2000, PAD_RIGHT = 0x4000, PAD_DOWN = 0x8000 };
#ifdef TEST_BOT
static int mouth_now(void) { u64 h = hero_(), m = h ? peek(h + 528) : 0; return m ? (int)peek(m + 40) : 0; }
static int is_kirby(u64 h) { return h && AT(h, 140, int) < 4; }
static int looks_right(void) { u64 h = hero_(); if (!who) return pix_hero_right(); u64 m = is_kirby(h) ? peek(peek(h + 304) + 24) : 0, q = m ? peek(m + 5784) : 0; return q ? (int)(peek(q) & 255) : ME->right; }
#include "k64_bot.c"
#endif
static ImportFn orig_pads; static void pads(Ctx *c, void *u) { (void)u; int id = AT(c->x[1], 0, int); u64 st = c->x[0]; (void)st; orig_pads(c); if (showing && place_tick && (int)(GetTickCount() - place_tick) > 1500) show_off("the room is not drawn any more"); (void)id;
#ifdef TEST_BOT
    int i = id == 32 ? 0 : id; if (i >= 0 && i < nhero && running && !beaten && peek(the_boss) == boss_home && GetTickCount() - last_tick < 250) bot(i, st);
#endif
    /* while the ending may be skipped, + skips it; Deluxe would open its pause menu for it, so it does not get that press, nor the rest of it until the button is let go */
    { static u64 had[5]; int q = id == 32 ? 4 : id; if (q >= 0 && q < 5) { u64 b = AT(st, 8, u64), now = b & ~had[q]; had[q] = b; if (!(b & PAD_PLUS)) plus_[q] = 0; if ((now & PAD_PLUS) && skip_may && running && !beaten && peek(the_boss) == boss_home && GetTickCount() - last_tick < 250) plus_[q] = 1, skip_press = 1; if (plus_[q]) AT(st, 8, u64) = b & ~(u64)PAD_PLUS; } }
    { static u64 was[5]; int q = id == 32 ? 4 : id, j = id == 32 ? 0 : id; if (q < 0 || q > 4 || j > 3) return; u64 b = AT(st, 8, u64), now = b & ~was[q]; was[q] = b; if (!running || beaten || !flies() || j >= nhero || peek(the_boss) != boss_home || GetTickCount() - last_tick > 250) return; if (now & (PAD_B | PAD_Y)) fire_[j] = 1; AT(st, 8, u64) = b & ~(u64)(PAD_B | PAD_Y); }
}

/* ---- start, every frame, end */
/* a long ending may be skipped, from SKIP_FROM frames after health 0 on, by any player, with Deluxe's own part for that (its button, its sign): 28 = is it on, 24 = 4 when somebody has pressed. Nothing skips by itself */
static void skip_on(Ctx *c, int on) { u64 k = peek(the_boss); if (!k || on == skip_may) return; skip_may = on; skip_press = 0; call(c, F_SKIP_ON, 2, (u64[]){k, (u64)on}); u64 s = peek(peek(k + 232) + 0x27b50); api->log("k64: %d the ending %s be skipped (part %d, on %d, state %d, buttons %x)\n", frames_, on ? "may" : "can no longer", s != 0, s ? (int)(peek(s + 3628) & 255) : 0, s ? (int)(u32)peek(s + 3624) : 0, s ? (u32)peek(s + 3640) : 0); }
static int skipped(void) { u64 k = peek(the_boss), s = k ? peek(peek(k + 232) + 0x27b50) : 0; return skip_may && (skip_press || (s && (int)(u32)peek(s + 3624) == 4)); }
/* how the original has held or pushed its Kirby, and how far the room has slid under the players all the same */
static void slide_log(void) { api->log("k64: %d the original has held or pushed its Kirby in %d steps, by %d units in all; the room has slid by %d\n", frames_, kv.pushed, (int)kv.pulled, (int)kv.slid); }
/* Some fights have several parts, and the original fills the bar again for each: Acro and HR-H two, Adeleine three paintings and then herself, Dedede two (counted in the player's own ROM). Only when the last one is at 0 does the clock stop
   and may the ending be skipped */
static int part_, empty_; static int parts_of(int fight) { return fight == 8 ? 4 : fight == 2 || fight == 4 || fight == 9 ? 2 : 1; }
static void over(Ctx *c) {
    if (kv.state == K64_RUN && empty_) { empty_ = 0; part_++; api->log("k64: %d part %d of %d begins\n", frames_, part_ + 1, parts_of(kw_fight)); if (clock_off && !beaten) { api->log("k64: %d ONE PART MORE THAN KNOWN\n", frames_); skip_on(c, 0); clock_off = won_at = 0; } }
    if (kv.state != K64_WON && kv.state != K64_OVER) return; empty_ = 1; if (kv.state == K64_WON && part_ + 1 < parts_of(kw_fight)) return; if (!clock_off) { clock_off = 1; won_at = frames_; call(c, F_WON, 1, (u64[]){the_boss}); call(c, F_TIME, 1, (u64[]){arena()}); api->log("k64: %d fight %d: his health is 0, the clock stops; blows %d worth %d thousandths, before the fight %d, after it %d\n", frames_, kw_fight, blows.given, m_(blows.points), blows.early, blows.late); }
    if (beaten) return; int end = kv.state == K64_OVER; const char *why = "the original's own end seen"; if (!end && frames_ - won_at >= SKIP_FROM) skip_on(c, 1); if (!end && skipped()) end = 1, why = "A PLAYER SKIPPED HIS END"; if (!end && frames_ - won_at > END_MOST) end = 1, why = "THE LIMIT CUT HIS END"; if (!end) return; skip_on(c, 0); W.nev = 1; W.ev[0].what = EV_CLEAR; beaten = 1;
    u32 *h = AT(the_boss, 1032, u32 *); h[2] = 0; h[6] = 0; h[0] = 0; if (!flies()) slide_log(); api->log("k64: %d fight %d is won (health %d, %s; from health 0 to his end %d frames), over to the game\n", frames_, kw_fight, m_(kv.hp), why, frames_ - won_at); call(c, F_OVER, 2, (u64[]){arena(), 1}); }
static ImportFn orig_name; static void name_(Ctx *c, void *u) { (void)u; orig_name(c); }
static void bar_on(Ctx *c) { if (the_gauge || kv.state != K64_RUN || !orig_name || !orig_gauge) return; u64 k = peek(the_boss), d = k ? peek(peek(peek(k + 232) + 208) + 10800) : 0; if (!d) return; u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = d; c->x[1] = 0; orig_name(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i]; the_gauge = d; gauge_was = -1; api->log("k64: %d his bar and name are up, %d of %d thousandths\n", frames_, m_(kv.hp), m_(kv.hp_max)); }
/* what Deluxe's Whispy, who plays his own entrance unseen, starts from his script is not to be heard, nor are his effects to be seen */
static int unseen_sound(u64 r) { (void)r; return 0; }
#include "../../DreamLand/src_dx/room_music.h"
static ImportFn orig_tune; static void room_tune(Ctx *c, void *u) { (void)u; u64 from = c->x[0]; int rank = (int)c->x[3]; orig_tune(c); rm_asked(from, rank); }
static int in_boss; static ImportFn orig_se; static void no_se(Ctx *c, void *u) { (void)u; if (in_boss && here_() && !beaten) return; orig_se(c); }
static ImportFn orig_fx0; static void no_fx(Ctx *c, void *u) { (void)u; if (running && the_boss && c->x[0] >= the_boss && c->x[0] < the_boss + 0x2000) { c->x[0] = 0; return; } orig_fx0(c); }
/* everybody begins where the original's Kirby does, the others a little behind him; the game itself still sets them to its own places in the first frames */
static f32 start_x; static void put_all(void) { for (int i = 0; i < 4; i++) { u64 h = player_(i); if (!h) continue; f32 *l = place_of(h), x = start_x - .8f * (f32)i; if (x < pic_l() + 1) x = pic_l() + 1; l[0] = l[3] = x; l[1] = l[4] = flies() ? kp_y(&map, kv.ksy) - .5f : kv.enter ? kp_y(&map, kv.ksy) + .05f : map.level_y + .02f; } }
/* the original's Kirby falls or rides into some rooms, and the ways out close behind him only then: so long everybody is where he is */
static int coming(void) { static int was; int in = kv.enter != 0; if (in) start_x = kp_x(&map, kv.ksx); if (was && !in) api->log("k64: %d he is in the room now, the players are free\n", frames_); was = in; return in; }
#define K64_SND_LIBS
#include "k64_snd.c"
static void begin(Ctx *c); static void each_frame(Ctx *c, void *u) {
    u64 boss = AT(c->x[0], 8, u64); (void)u; in_boss = boss == the_boss; orig_each(c); in_boss = 0; if (boss != the_boss || !ready || !running) return; idle = 0; last_tick = GetTickCount(); frames_++; boss_home = AT(the_boss, 0, u64); wet_man = peek(boss_home + 280); for (int i = 0; i < 4; i++) known[i] = player_(i); u64 r, a = px_clock(&r); static u64 at; static f32 sum, worst, own; static int fn_, slow, hold; if (at && frames_ > 30) { f32 ms = (f32)(a - at) * 1000 / (f32)r; sum += ms; fn_++; if (ms > worst) worst = ms; slow += ms > 20; hold += ms > 40; } at = a;
    sa_frame(); stay(); picture(c); if (coming() || frames_ <= 12) put_all(); ground_(c); heroes_in(); pains(); each(pain, c); if (!beaten) health(c); each(edges, c);
#ifdef TEST_BOT
    { static int aid = -1; if (aid < 0) aid = number("K64_AID", 1, 1); if (aid && !beaten) for (int i = 0; i < nhero; i++) { u64 h = player_(i); if (h && !fallen_(h) && hp_of(h) > 0 && hp_of(h) * 2 < heroes[i].hp_max) { who = i; AT(AT(h, 592, u64), 0, int) = heroes[i].hp_max; heroes[i].hp = heroes[i].hp_max; bar_(c, h, 0); static int n; api->log("k64: %d test: player %d gets his health back, time %d\n", frames_, i + 1, ++n); } } who = 0; }
    { static int p = -1, without[4]; if (p < 0) p = number("K64_KEEP", number("HUB_ABILITY", 0, 32), 32); if (p && !beaten && frames_ > 60) for (int i = 0; i < nhero; i++) { u64 h = player_(i), q = h ? peek(h + 544) : 0; who = i; if (!q || fallen_(h) || hp_of(h) < 1 || ability_now() || mouth_now()) { without[i] = 0; continue; } if (++without[i] < 90) continue; without[i] = 0;
        plain(c, F_POWER, q, (u64)p, 0); AT(q, 128, int) = 2; AT(q, 140, u8) = 1; plain(c, F_POWER_ON, q, 0, 0); AT(q, 72, int) = 1; u64 all = peek(peek(peek(h) + 232) + 208), g = all ? peek(all + (u64)AT(h, 148, int) * 4448 + 26256) : 0; if (g) plain(c, F_POWER_NAME, g, (u64)p, 0); static int n; api->log("k64: %d test: player %d gets ability %d again, time %d\n", frames_, i + 1, ability_now(), ++n); } who = 0; }
#endif
    if (!beaten) { if (kv.state == K64_WON) lets_end(); else outside(); } kw_objects();
    { static int f; if (kv.state != f || frames_ == 1) api->log("k64: %d the original's fight: state %d, his bar %d of %d thousandths, Kirby %d\n", frames_, kv.state, m_(kv.hp), m_(kv.hp_max), heroes[0].hp); f = kv.state; } if (kv.state == K64_STOPPED) { static int n; if (!n++) api->log("k64: %d THE ORIGINAL HAS LOST ITS WAY: this fight cannot go on\n", frames_); }
    if (!beaten) { bar_on(c); counter(c); rm_keep(c); } over(c); if (beaten) { shields(c); return; } { f32 *l = &AT(AT(boss, 864, u64), 32, f32); l[0] = whispy->pos.x; l[1] = whispy->pos.y; } body(c); carriers(c); if (kv.state == K64_RUN) each(strikes, c); shields(c);
    own += (f32)(px_clock(0) - a) * 1000 / (f32)r;
    if (frames_ == 30) api->log("k64: %d players: %d; his health is the original's own %d thousandths, the same for any number of players; a blow of %d of Deluxe's points is one of his\n", frames_, nhero, m_(kv.hp_max), (int)STAR);
    if (!flies() && frames_ % 1200 == 0) slide_log();
#ifndef SHIP
    if (flies() && frames_ % 240 == 1) api->log("k64: %d flying: presses %d (%d %d %d %d), shots in the air %d %d %d %d, the original's Kirby at %d %d, player 1 at %d %d of the picture\n", frames_, shots_, fired_[0], fired_[1], fired_[2], fired_[3], kv.shots[0], kv.shots[1], kv.shots[2], kv.shots[3], (int)kv.ksx, (int)kv.ksy, (int)told.p[0].sx, (int)told.p[0].sy);
    if (kv.water && frames_ % 240 == 1) { api->log("k64: %d water: the current has carried somebody in %d frames, a wall has held somebody in %d\n", frames_, carried_, held_up); carried_ = held_up = 0; }
    if (frames_ % 240 == 0) { f32 m = (f32)(sh_stats.steps ? sh_stats.steps : 1), d = (f32)(sh_stats.drawn ? sh_stats.drawn : 1); for (int i = 0; i < nhero; i++) { who = i; if (!hero_()) continue; f32 *l = place_of(hero_()); int y; f32 o = 0; int on = kp_column(&map, &kv, l[0], &y, &o); api->log("k64: %d player %d on the picture %d %d, over the ground %d thousandths, health %d, ability %d, safe %d\n", frames_, i + 1, (int)kp_sx(&map, l[0]), (int)kp_sy(&map, l[1]), on ? m_(l[1] - (f32)y - o) : -9999, heroes[i].hp, ability_now(), is_safe(hero_())); } who = 0;
        api->log("k64: %d frames %d of %d us, longest %d, over 20 ms %d, over 40 ms %d, our part %d us; steps %d: machine %d us, drawing %d, writing %d, longest %d, late %d, size %d; shown %d, none free %d, two at once %d; slip %d, lifted %d, ends %d; land made %d moved %d gone %d none %d; things %d, the original's Kirby at %d %d\n", frames_, fn_, fn_ ? m_(sum / (f32)fn_) : 0, m_(worst), slow, hold, fn_ ? m_(own / (f32)fn_) : 0, sh_stats.steps, m_(sh_stats.machine / m), m_(sh_stats.draw / d), m_(sh_stats.write / d), m_(sh_stats.most), sh_stats.late, sh_scale,
            sc_stats.shown, sc_stats.late, sc_stats.twice, m_(slip_most), m_(off_most), ends_, la_stats.made, la_stats.moved, la_stats.gone, la_stats.none, kv.nthing, (int)kv.ksx, (int)kv.ksy);
#ifdef TEST_BOT
        { static u32 told_; for (u32 z = ds_out / 48000; told_ < z && told_ < 1200; told_++) { f32 v[4] = {0}; for (int i = 0; i < 2; i++) v[i] = ds_root(ds_sec[told_].in[i] / 32006), v[2 + i] = ds_root(ds_sec[told_].out[i] / 48000); api->log("k64: SOUND %d in %d %d %08x out %d %d at the limit %d, volume %d\n", (int)told_, (int)v[0], (int)v[1], ds_sec[told_].hash, (int)v[2], (int)v[3], ds_sec[told_].clip, ds_vol); } }
#endif
        api->log("k64: %d sound: peak %d, ran dry %d, too full %d, in stock %d, played %d\n", frames_, ds_peak, ds_gaps, ds_over, (int)(ds_w - ds_r), (int)ds_r); ds_peak = 0; sum = worst = own = slip_most = off_most = 0; fn_ = slow = hold = ends_ = 0; m_set(&sh_stats, 0, sizeof sh_stats); m_set(&sc_stats, 0, sizeof sc_stats); m_set(&la_stats, 0, sizeof la_stats); }
#endif
}
static u8 *rom_; static int rom_n; static int opened;
static u8 *file_named(const char *name, int *n) { static char path[600]; u32 k = GetEnvironmentVariableA(name, path, 600); if (!k || k >= 600) { api->log("k64: %s is not set\n", name); return 0; } u8 *b = slurp(path, n); if (!b) api->log("k64: cannot read the file of %s\n", name); return b; }
/* the machine is brought to the fight's beginning on its own threads, while the game loads the room */
static int ready_files(void) { if (!rom_) rom_ = file_named("K64_ROM", &rom_n); return rom_ && sc_have_colours; }
static int prepare(void) { if (!ready_files()) return 0; sh_heard = k64_heard; k64_sound_start(api->log); for (int i = 0; i < 400 && !sh_close(); i++) Sleep(5); if (sh_state != SH_SHUT) return 0; sh_open(rom_, (u32)rom_n, kw_fight); return opened = 1; }
static void begin(Ctx *c) {
    f32 hy = AT(the_boss, 56, f32); W.ground = (f32)(int)(hy + .5f); m_set(heroes, 0, sizeof heroes); boss_home = AT(the_boss, 0, u64); heroes_in(); if (!opened) prepare(); u32 t = GetTickCount(); if (px_comp == boss_home) { px_c = c; for (int i = 0; i <= PX_ONE; i++) px_make(c, i); }
    static K64Told none; m_set(&none, 0, sizeof none); int f = 0, s = -1; while (sh_state == SH_LOADING && GetTickCount() - t < 20000) Sleep(5); while (sh_state == SH_READY && GetTickCount() - t < 24000) { s = sc_take(c, &f); if (f && s >= 0 && sh_view[s].state == K64_RUN) break; f = 0; sh_tell(&none, sh_want - sh_done < 1); Sleep(4); }
    whispy = kw_begin(); running = sh_state == SH_READY && f; if (!running) { api->log("k64: the original does not run (state %d, picture %d)\n", (int)sh_state, s); return; } rm_quiet(c); kv = sh_view[s]; kp_first(&map, &kv, 17, W.ground); map.cx = 17; kw_mapped = 1; start_x = kp_x(&map, kv.ksx); m_set(&told, 0, sizeof told); m_set(&blows, 0, sizeof blows); for (int i = 0; i < 4; i++) m_set(due_[i], 0, sizeof due_[i]), room_[i].ok = 0; opened = 0; cleared = 0; bare_ = 0; la_forget(); ground_(c);
    u32 *h = AT(the_boss, 1032, u32 *); last_hp = h ? (int)h[0] : 0; unit = h && h[1] ? (f32)whispy->hp_full / (f32)h[1] : 1; pix_boss_still(1); kw_objects(); whispy->pos = (V3){17, W.ground + 3, 0}; int ms = (int)(GetTickCount() - t); Sleep(540);      /* Redream's fast loading has to run out */
    api->log("k64: fight %d on after %d ms, %d thousandths of a point to a block, the picture %d by %d, ground at %d, the original's Kirby at %d %d; Deluxe gives him %d of %d\n", kw_fight, ms, m_(map.per), m_(300 / map.per), m_(172 / map.per), m_(map.level_y), (int)kv.ksx, (int)kv.ksy, last_hp, h ? (int)h[1] : 0); }
static void fresh(void) {      /* before every fight, the first and all others */
    boss_home = 0; running = 0; frames_ = 0; idle = 0; sa_reset(); whispy = 0; beaten = clock_off = won_at = skip_may = skip_press = partner_wait = part_ = empty_ = 0; for (int i = 0; i < 4; i++) known[i] = 0, shield_[i] = 0, lost_[i] = held_[i] = 0, striker_[i] = (Carrier){0}, struck_by_[i] = 0, struck_at_[i] = -99, hurt_[i].on = 0, idle_[i] = wait_[i] = 0, mouth_[i] = 0, fire_[i] = fired_[i] = won_air[i] = lost_air[i] = 0; shots_ = 0; for (int i = 0; i < 96; i++) car[i] = (Carrier){0}; }
static void wait_begin(Ctx *c, void *u) { struck_ = 0; the_gauge = 0; gauge_was = 1; the_boss = c->x[1]; his_ability = boss_home = 0; (void)u; orig_wait_begin(c); fresh(); u64 par = AT(the_boss, 768, u64); if (par) AT(AT(par, 8, u64), 68, f32) = -1000.0f; }
static void wait_step(Ctx *c, void *u) { (void)u; if (!running && ready) begin(c); orig_wait(c); }
static int load(int later) {
    kw_fight = number("K64_FIGHT", 7, K64_FIGHTS - 1); if (!sc_have_colours) { int n = 0; u8 *t = file_named("K64_COLOURS", &n); if (t && n == (int)sizeof sc_colour) memcpy(sc_colour, t, sizeof sc_colour), sc_have_colours = 1; if (t) unslurp(t); } if (later) { api->log("k64: colours %d, the rest when a fight comes\n", sc_have_colours); return sc_have_colours; } int ok = prepare(); api->log("k64: rom %d bytes, colours %d, fight %d is being prepared: %d\n", rom_n, sc_have_colours, kw_fight, ok); return ok; }
__declspec(dllexport) void star_options(void) { running = 0; show_off("another fight"); opened = 0; ready = load(0); }      /* for the boss hub: another boss (K64_FIGHT), between two fights */
__declspec(dllexport) void star_leave(Ctx *c) { (void)c; running = 0; show_off("a boss of another game"); opened = 0; for (int i = 0; i < 400 && !sh_close(); i++) Sleep(5); if (sh_state == SH_SHUT && rom_) unslurp(rom_), rom_ = 0; api->log("k64: everything given back: %d\n", !rom_); }      /* for the boss hub: another game is next; the machine, its pictures and the rom are not kept (some 50 MB) */
__declspec(dllexport) void kirby_mod_main(const KirbyModApi *a) {
    api = a; int bad = 0; pix_start(a); sc_start(a); la_start(a); pix_frame = show; for (int i = 0; i < NF; i++) bad += !a->hook(G + fn_at[i], through, (void *)(u64)i, &fn[i]);
    bad += !a->hook(G + 0x7940b4, pass_, &f_clear, &f_clear); bad += !a->hook(G + 0x793f64, pass_, &f_body, &f_body);
    bad += !a->hook(G + 0xafecf4, no_trail, 0, &orig_trail); bad += !a->hook(G + 0x10fcd98, no_spin, 0, &orig_spin); bad += !a->hook(G + 0xd06b10, no_crash, 0, &orig_crash); bad += !a->hook(G + 0x7844a4, no_sweep, 0, &orig_sweep); bad += !a->hook(G + 0xc7dc8c, show_enemies, 0, &orig_show);
    bad += !a->hook(G + 0xe721e0, dead_check, 0, &orig_dead); bad += !a->hook(G + 0xf9873c, gauge, 0, &orig_gauge); bad += !a->hook(G + 0xf97ffc, name_, 0, &orig_name); bad += !a->hook(G + 0xafecf4, no_fx, 0, &orig_fx0); bad += !a->hook(G + 0xcf47a8, swallow, 0, &orig_swallow); bad += !a->hook(G + 0x8c238c, wet, 0, &orig_wet); bad += !a->hook(G + 0x110a6a0, pads, 0, &orig_pads);
    bad += !a->hook(G + 0xb26764, place, 0, &orig_place); bad += !a->hook(G + 0xf0f5b8, new_kirby, 0, &orig_new); bad += !a->hook(G + 0x764edc, no_se, 0, &orig_se); bad += !a->hook(G + 0xab6260, wait_begin, 0, &orig_wait_begin); bad += !a->hook(G + 0xab649c, wait_step, 0, &orig_wait); bad += !a->hook(G + 0xab2c20, each_frame, 0, &orig_each); bad += !a->hook(G + 0x10f9a90, room_tune, 0, &orig_tune); bad += !a->hook(G + 0x10f9944, pass_, &rm_stop, &rm_stop);
    ready = load(GetEnvironmentVariableA("K64_WAIT", 0, 0) != 0); a->log("k64: ready %d, %d of the game's functions not found\n", ready, bad); }
