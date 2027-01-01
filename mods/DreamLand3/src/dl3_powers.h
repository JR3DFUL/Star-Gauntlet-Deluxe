/* dl3_powers.h - which of Deluxe's abilities gives the original Kirby of 1997 which of his own eight, and how it goes from room to room. Deluxe's numbers are explained in Dream Land 2's dl2_powers.h. Deluxe has nothing like his Broom ("Clean").
   The rooms of Deluxe and the fights of Dream Land 3 are two mods: the ability he carries is in DL3_POWER (1..8, empty = none), which the fight reads when it begins. */
enum { DL3_P_NONE, DL3_P_BURNING, DL3_P_STONE, DL3_P_ICE, DL3_P_NEEDLE, DL3_P_BROOM, DL3_P_PARASOL, DL3_P_SPARK, DL3_P_CUTTER, DL3_POWERS };
static int pickup_power(int ability) { switch (ability) { case 5: case 29: return DL3_P_BURNING; case 9: return DL3_P_STONE; case 18: case 32: return DL3_P_ICE; case 6: return DL3_P_NEEDLE; case 11: return DL3_P_PARASOL; case 8: return DL3_P_SPARK; case 2: return DL3_P_CUTTER; } return DL3_P_NONE; }
#ifdef GOOEY
#define DL3_POWER_IN "DL3_POWER2"      /* what Gooey carries */
#else
#define DL3_POWER_IN "DL3_POWER"
#endif
static int power_kept(void) { char b[4]; u32 n = GetEnvironmentVariableA(DL3_POWER_IN, b, 4); return n == 1 && b[0] >= '1' && b[0] <= '8' ? b[0] - '0' : DL3_P_NONE; }
static void power_keep(int p) { char b[2] = {(char)('0' + p), 0}; SetEnvironmentVariableA(DL3_POWER_IN, p < 1 || p > 8 ? 0 : b); }
/* what Gooey carries, where Kirby and he are in one module (the fight) */
static int gooey_kept(void) { char b[4]; u32 n = GetEnvironmentVariableA("DL3_POWER2", b, 4); return n == 1 && b[0] >= '1' && b[0] <= '8' ? b[0] - '0' : DL3_P_NONE; }
static void gooey_keep(int p) { char b[2] = {(char)('0' + p), 0}; SetEnvironmentVariableA("DL3_POWER2", p < 1 || p > 8 ? 0 : b); }
static const char *const power_name[DL3_POWERS] = {"none", "Burning", "Stone", "Ice", "Needle", "Broom", "Parasol", "Spark", "Cutter"};
