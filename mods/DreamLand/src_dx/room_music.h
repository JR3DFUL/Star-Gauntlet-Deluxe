/* room_music.h - Deluxe's own music is silent while an original fights: only the original's is heard.
   The boss room asks for its music by itself, by no script: 10f9a90(requestor, ?, name, rank) with rank 0, when it is loaded and when it opens. That requestor is stopped (10f9944) as soon as the original begins, and in the next
   step of the fight should the room ask again. Only a running fight that is not won yet stops it, so the next room's music plays. Use: rm_asked in the module's hook on 10f9a90, rm_quiet when the fight begins, rm_keep in every
   step until the boss is beaten. Copyright (C) 2026 Star Gauntlet Deluxe contributors. SPDX-License-Identifier: GPL-3.0-or-later */
static u64 rm_from; static u32 rm_when; static int rm_due; static ImportFn rm_stop;
static void rm_asked(u64 from, int rank) { if (!rank) rm_from = from, rm_when = GetTickCount(), rm_due = 1; }
static void rm_quiet(Ctx *c) {
    static int n; rm_due = 0; if (!rm_from || !rm_stop) { if (n++ < 20) api->log("music: no room has asked yet, nothing to stop\n"); return; } u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = rm_from; c->x[1] = c->x[2] = 0; rm_stop(c); for (int i = 0; i < 31; i++) c->x[i] = keep[i];
    if (n++ < 20) api->log("music: Deluxe's own is stopped, %d ms after the room asked for it\n", (int)(GetTickCount() - rm_when)); }
static void rm_keep(Ctx *c) { if (rm_due) rm_quiet(c); }
