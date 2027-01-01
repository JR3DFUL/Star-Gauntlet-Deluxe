/* dl3_friends.h - the friend on whom the original Kirby of 1997 rides goes along from room to room, as his ability does (dl3_powers.h): DL3_FRIEND 0 Rick, 1 Kine, 2 Coo, 3 Nago, 4 ChuChu, 5 Pitch (the original's own order), empty none.
   Kirby's health is that of both, as in the original: there is nothing else to be kept */
static int friend_kept(void) { char b[4]; u32 n = GetEnvironmentVariableA("DL3_FRIEND", b, 4); return n == 1 && b[0] >= '0' && b[0] <= '5' ? b[0] - '0' : -1; }
static void friend_keep(int f) { char b[2] = {(char)('0' + f), 0}; SetEnvironmentVariableA("DL3_FRIEND", f < 0 || f > 5 ? 0 : b); }
static const char *const friend_names[7] = {"nobody", "Rick", "Kine", "Coo", "Nago", "ChuChu", "Pitch"};
#define friend_name(f) friend_names[(f) + 1]
