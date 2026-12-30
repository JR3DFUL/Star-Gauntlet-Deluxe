/* dl2_powers.h - which of Deluxe's abilities gives the original Kirby of 1995 which of his own seven, and how it goes from room to room.
   Deluxe's numbers (its table of names at 0x15e75b8 of the program, 0 = Normal): 1 Sword, 2 Cutter, 3 Leaf, 4 Whip, 5 Fire, 6 Needle, 7 Beam, 8 Spark, 9 Stone, 10 Sleep, 11 Parasol, 12 Water, 13 Highjump, 14 Tornado, 15 Bomb, 16 Spear,
   17 Hammer, 18 Ice, 19 Wing, 20 Ninja, 21 Fighter, 22 Sand, 23 Mecha, 24 Crash, 25 Mike, 26 Festival, 27 Landia, 28 to 32 the Super Abilities Sword, Fire, Beam, Hammer, Ice. The seven that both games have go over, the others give him nothing.
   The rooms of Deluxe and the fights of Dream Land 2 are two mods: the ability he carries is in DL2_POWER (0..6, empty = none), which the fight reads when it begins. His abilities have no clock and last until he drops or loses them. */
static int pickup_power(int ability) { switch (ability) { case 5: case 29: return DL2_P_BURNING; case 11: return DL2_P_PARASOL; case 9: return DL2_P_STONE; case 2: return DL2_P_CUTTER; case 6: return DL2_P_NEEDLE; case 8: return DL2_P_SPARK; case 18: case 32: return DL2_P_ICE; } return DL2_P_NONE; }
static int power_kept(void) { char b[4]; u32 n = GetEnvironmentVariableA("DL2_POWER", b, 4); return n == 1 && b[0] >= '0' && b[0] <= '6' ? b[0] - '0' : DL2_P_NONE; }
static void power_keep(int p) { char b[2] = {(char)('0' + p), 0}; SetEnvironmentVariableA("DL2_POWER", p < 0 ? 0 : b); }
static const char *const power_name[DL2_POWERS] = {"Burning", "Parasol", "Stone", "Cutter", "Needle", "Spark", "Ice"};
