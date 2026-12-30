/* dl1_powers.h - which of Deluxe's pickups gives the original Kirby which of his own powers, and how it goes from room to room.
   Fire is the superspicy curry, Mike his Mike, Bomb his bomb; the mint leaf is cold and a leaf: Ice and Leaf. (Deluxe's numbers: its table of abilities at 0x15e75b8 of the program.)
   The rooms of Deluxe and the fights of Dream Land are two mods: the power he carries is in DL1_POWER (1..4; empty = none).
   In a rest room (DL1_KEEP is set by the boss run) he only takes it along: with a Mike or a bomb in his mouth he cannot fly up to the door, and the clocks of curry and leaf would run. */
static int pickup_power(int ability) { return ability == 5 || ability == 29 ? DL1_P_CURRY : ability == 25 || ability == 33 ? DL1_P_MIKE : ability == 15 ? DL1_P_BOMB : ability == 3 || ability == 18 || ability == 32 ? DL1_P_MINT : DL1_P_NONE; }
static int power_kept(void) { char b[4]; u32 n = GetEnvironmentVariableA("DL1_POWER", b, 4); return n == 1 && b[0] >= '1' && b[0] <= '4' ? b[0] - '1' : DL1_P_NONE; }
static void power_keep(int p) { char b[2] = {(char)('1' + p), 0}; SetEnvironmentVariableA("DL1_POWER", p < 0 ? 0 : b); }
static int power_resting(void) { char b[4]; return GetEnvironmentVariableA("DL1_KEEP", b, 4) != 0; }
static const char *const power_name[4] = {"superspicy curry", "Mike", "bomb", "mint leaf"};
static int power_due = DL1_P_NONE, power_had = DL1_P_NONE;
/* once per frame, after the original's step: gives him what is due as soon as the original lets him have it; what is used up is gone in the next room too */
static void powers(Dl1 *d, void (*log)(const char *, ...), int frame) {
    int now = dl1_power(d);
    if (power_due != DL1_P_NONE) { if (now == power_due) power_due = DL1_P_NONE; else if (frame % 4 == 0 && dl1_give(d, power_due)) log("dl1: %d he gets the %s\n", frame, power_name[power_due]), power_due = DL1_P_NONE; }
    if (now != power_had) { log("dl1: %d his power: %s, %d frames\n", frame, now < 0 ? "none" : power_name[now], dl1_power_left(d)); if (power_due == DL1_P_NONE && !power_resting()) power_keep(now); power_had = now; } }
