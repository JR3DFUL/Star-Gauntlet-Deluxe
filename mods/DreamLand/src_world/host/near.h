/* near.h - whom a blow is for. What strikes a player (strikes()) is an enemy of Deluxe's set on that one, and it touches whoever stands beside them as well; the originals ask for each player by itself. The player's contact object
   (player + 448, then + 8) holds the notes of this frame's blows: how many at + 1688, the first at + 1696, 88 bytes each, and the last word of a note (+ 80) is the number of the attack; it begins with the place. Each of the three sets of attacks of a thing (+ 2576, + 4184,
   + 4984) has three such numbers (+ 72, + 80, + 88). Before the game answers the notes (0xf2e864), those of the striker set on somebody else are taken out: no loss, no flinch. The neighbour's note may come a frame after the struck
   player's, when the striker is gone already, so its numbers are remembered for a moment. Shared by the modules of Dream Land 1, 2, 3, Adventure and Kirby 64 */
static struct { u64 id[9]; int whose, at; } near_seen[16]; static int near_next; static ImportFn near_orig;
static void near_keep(void) {
    for (int i = 0; i < nhero && i < 4; i++) { u64 cl = striker_[i].made && striker_[i].e && alive(&striker_[i]) ? contact(striker_[i].e) : 0, id[9]; if (!cl) continue; static const int set[] = {2576, 4184, 4984}; int k = -1;
        for (int j = 0; j < 9; j++) id[j] = peek(cl + set[j / 3] + 72 + 8 * (j % 3));
        for (int q = 0; q < 16 && k < 0; q++) { int same = near_seen[q].whose == i + 1; for (int j = 0; j < 9 && same; j++) same = near_seen[q].id[j] == id[j]; if (same) k = q; }
        if (k < 0) { k = near_next++ & 15; near_seen[k].whose = i + 1; for (int j = 0; j < 9; j++) near_seen[k].id[j] = id[j]; } near_seen[k].at = frames_; } }
static int near_whose(u64 id) { if (id) for (int q = 0; q < 16; q++) if (near_seen[q].whose && frames_ >= near_seen[q].at && frames_ - near_seen[q].at < 20) for (int j = 0; j < 9; j++) if (near_seen[q].id[j] == id) return near_seen[q].whose; return 0; }
static void near_hurt(Ctx *c, void *u) {
    (void)u; u64 h = peek(c->x[0]), cl = h ? peek(h + 448) : 0; int p = -1; if (cl && running && here_() && the_boss) for (int i = 0; i < 4; i++) if (known[i] == h) p = i;
    if (p < 0 || own_(p) || peek(cl + 8 + 224) != peek(peek(the_boss + 1080) + 224)) { near_orig(c); return; }
    cl += 8; int n = AT(cl, 1688, int); if (n > 0 && n <= 16) { near_keep(); for (int i = 0; i < n;) { int w = near_whose(AT(cl, 1696 + 88 * i + 80, u64)); if (!w || w == p + 1) { i++; continue; }
        static int told; if (told++ < 300) api->log("near: %d player %d is spared: that blow is for player %d, health %d\n", frames_, p + 1, w, AT(AT(h, 592, u64), 0, int));
        for (int k = i; k + 1 < n; k++) for (int q = 0; q < 11; q++) AT(cl, 1696 + 88 * k + 8 * q, u64) = AT(cl, 1696 + 88 * (k + 1) + 8 * q, u64); n--; AT(cl, 1688, int) = n; } }
    near_orig(c); }
static void near_forget(void) { for (int q = 0; q < 16; q++) near_seen[q].whose = 0; }
static int near_hook(const KirbyModApi *a) { int ok = a->hook(G + 0xf2e864, near_hurt, 0, &near_orig); if (!ok) a->log("near: the function that hurts a player was not found\n"); return ok; }
