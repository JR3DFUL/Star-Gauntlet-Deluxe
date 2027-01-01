/* Helping somebody up is X held for 70 frames (players.c). Deluxe itself does two things after 40 frames of a held X: it opens the window of the stored item (the box of the hero manager, +2424, dx f32c30), for which the whole
   fight stands still, and players two to four leap to player one (dx ef6ec0, e545a4). So while somebody who has fallen lies within reach of a player who holds X, and from then on until he lets go of it, his frames count from
   nothing, only for him: those of the leap as the game's own Hero.CommandManager.resetHoldFrame does it (dx e44d88: player +1200, +128), those of the box where it counts them (+152 whose X it is, +156 how many, +160 so far) */
static int helping_(int i) { if (!running || i < 0 || i >= nhero || heroes[i].hp <= 0 || down[i].on) return 0; for (int j = 0; j < nhero; j++) if (j != i && down[j].on && !down[j].over) { f32 x = heroes[i].pos.x - heroes[j].pos.x, y = heroes[i].pos.y - heroes[j].pos.y; if (x * x + y * y < 9) return 1; } return 0; }
static void hold_back(void) {
    static int since[4]; u64 hm = home_ && !room_gone ? peek(home_ + 384) : 0, box = hm ? peek(hm + 2424) : 0;
    for (int i = 0; i < 4; i++) { u64 h = player_(i), p = h ? peek(h + 400) : 0; if (!p || !(AT(p, 268, u32) & 0x400)) { since[i] = 0; continue; } if (!since[i] && !(since[i] = helping_(i))) continue;
        u64 m = peek(h + 1200); if (m && i) AT(m, 128, u32) = 0; if (box && AT(box, 152, int) == i) AT(box, 160, u32) = 0; } }
