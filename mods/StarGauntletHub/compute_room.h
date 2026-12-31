/* compute_room.h : keeps the game from ending with code 6, "more than 256 storage buffers written by compute in one batch" (seen in the second half of Mr. Dooter EX, and reached in Mr. Dooter's too: an effect started again in every picture).
 * Redream holds what compute shaders write in a table of 256 entries. Before every dispatch it asks whether the batch has 2048 dispatches or buffers of the last batch are pending, and if so writes all of them back (cb_sync in runtime/nvn_vk_draw.c). Here the question gets a third part: are fewer than 16 entries left, the most one dispatch can need? As long as there are, nothing at all is different.
 * Why nothing else notices: modules start before the game's first instruction and before the renderer exists (boot.c), so no thread is in those 20 bytes; right behind them the way without cb_sync meets the way that comes back from calling it, so no register a call may change is in use there; the stack is aligned and has the 32 bytes a call needs, as for cb_sync itself.
 * It is put into the running program only, and only into the one exe it was made for (time stamp and the 20 bytes that stand there); a newer Redream has more entries and needs none of this. Needs kernel32; own code. */
#ifndef COMPUTE_ROOM
#define COMPUTE_ROOM
typedef struct { uint64_t a[3], busy, b[6]; int32_t state, c; uint64_t d[14]; } CrEntry;      /* 200 bytes, as in that exe */
_Static_assert(sizeof(CrEntry) == 200, "an entry has 200 bytes");
static volatile CrEntry *cr_entry; static volatile uint64_t *cr_done; static volatile int32_t *cr_dispatches, *cr_pending, cr_used;
static int cr_ask(void) {      /* in the render thread, in place of the old question; not 0 = write them back now. What that frees can be used once the next dispatch has asked again */
    if (*cr_dispatches == 2048) return 2048;
    if (*cr_pending) return 1;
    uint64_t done = *cr_done; int left = 0; for (int i = 0; i < 256; i++) if (!cr_entry[i].state && cr_entry[i].busy <= done && ++left == 16) return 0;
    cr_used++; return 1; }
static const char *compute_room(void *kernel32) {
    static const uint8_t was[20] = {0x8b, 0x05, 0xcd, 0x16, 0xf6, 0x02, 0x3d, 0, 8, 0, 0, 0x74, 9, 0x83, 0x3d, 0xa3, 0xc3, 0xf3, 0x02, 0};
    uint8_t now[20] = {0xff, 0x15, 2, 0, 0, 0, 0xeb, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0x85, 0xc0, 0x66, 0x90};      /* call the address behind it, step over the address, test eax; the jump that follows stays */
    char *exe; { uint64_t peb; __asm__("movq %%gs:0x60, %0" : "=r"(peb)); exe = *(char **)(peb + 16); }
    if (*(uint32_t *)(exe + *(uint32_t *)(exe + 60) + 8) != 0x6aee9acf) return "another Redream, not needed or not known";
    uint8_t *p = (uint8_t *)exe + 0x8885d; for (int i = 0; i < 20; i++) if (p[i] != was[i]) return "other code there, left alone";
    int (*protect)(void *, uint64_t, uint32_t, uint32_t *) = (int (*)(void *, uint64_t, uint32_t, uint32_t *))GetProcAddress(kernel32, "VirtualProtect"); uint32_t old;
    cr_entry = (CrEntry *)(exe + 0x213b5c0); cr_done = (uint64_t *)(exe + 0x214c1a0); cr_dispatches = (int32_t *)(exe + 0x2fe9f30); cr_pending = (int32_t *)(exe + 0x2fc4c14);
    uint64_t f = (uint64_t)cr_ask; for (int i = 0; i < 8; i++) now[8 + i] = (uint8_t)(f >> 8 * i);
    if (!protect || !protect(p, 20, 0x40, &old)) return "not allowed to";
    for (int i = 0; i < 20; i++) ((volatile uint8_t *)p)[i] = now[i];
    protect(p, 20, old, &old); int (*flush)(void *, const void *, uint64_t) = (int (*)(void *, const void *, uint64_t))GetProcAddress(kernel32, "FlushInstructionCache"); if (flush) flush((void *)-1, p, 20);
    return "in place"; }
#endif
