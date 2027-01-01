/* room.c (part of hub.c): the game takes from Windows only the memory it really uses.
 *
 * On the console the game sets one block of 3.2 GB aside at its start and cuts all its heaps from it. Here that made about 9 GB promised and 7 GB in use for one Star Allies fight. Four things bring it down
 * (measured in a whole Whispy fight, 1280 x 720, no graphics programs prepared ahead: 4.2 GB promised, 1.6 to 2.1 GB in use):
 *  1. The block is given back to Windows at once and taken again in steps of 256 KB where something touches it (room_touch). Windows itself cannot do that while it reads a file, so the place of every file read is
 *     taken beforehand (the two reads the game calls).
 *  2. The game's heaps write every piece they give out full of one value (0x7fbfffff, "not a number"), a help for its makers. 71008c652c can be told to leave a piece as it is: large pieces are taken that way.
 *  3. A large piece that is given back (71008c67a4) loses its memory again.
 *  4. What nobody touches leaves real memory: pictures and shapes the graphics card has its own copy of, files read once for the whole game. A thread goes round and takes such pages out of the working set. No page
 *     loses what it holds, one that is used comes back with the next touch.
 * Windows can refuse a step: every program on the PC together may only promise as much as memory and paging file hold, and another program can use that up for a moment. Then the step is asked for again for up to
 * ROOM_WAIT seconds (10), and the log says so: once for the refusal with Windows' error code and the memory the PC could still promise, once for how it ended.
 * Switches: ROOM_BLOCK=0 (without 1), ROOM_SWEEP=0 (without 4), ROOM_AIM=<MB in use above which 4 works, 1600>. */
__declspec(dllimport) void Sleep(u32);
typedef struct { u64 base, abase; u32 aprot, part; u64 size; u32 state, prot, type, pad; } RoomArea;      /* MEMORY_BASIC_INFORMATION */
typedef struct { u32 cb, faults; u64 peak, now, q[6]; } RoomUse;                                              /* PROCESS_MEMORY_COUNTERS */
typedef struct { u32 code, flags; void *next, *at; u32 n, pad; u64 q[15]; } RoomFault;                        /* EXCEPTION_RECORD */
typedef struct { RoomFault *f; void *c; } RoomFaults;
static void *(*room_take_)(void *, u64, u32, u32); static int (*room_away)(void *, u64, u32); static u64 (*room_query)(const void *, RoomArea *, u64);
static int (*room_leave)(void *, u64), (*room_use)(void *, RoomUse *, u32), (*room_there)(void *, void *, u32); static u32 (*room_drop)(void *, u64);
static u32 room_num(const char *n, u32 v) {
    char b[16]; u32 k = GetEnvironmentVariableA(n, b, 16), r = 0;
    if (!k || k >= 16) return v;
    for (u32 i = 0; i < k; i++) { if (b[i] < '0' || b[i] > '9') return v; r = r * 10 + (u32)(b[i] - '0'); }
    return r; }

/* ---- 1: the block */
#define ROOM_STEP (256ull << 10)
static ImportFn room_block_, room_read_[2]; static u64 room_lo, room_hi; static volatile long room_touched;
/* A refused step. The handler may stand anywhere, also where somebody holds the log: it only notes, and room_says, a thread of its own, writes. state: 0 free, 1 being filled, 2 waiting,
 * 4 it was given after all, 5 it stays refused. */
typedef struct { volatile long state; int said, file; u32 error, mb, kb, ms; u64 at; } RoomNo;
static RoomNo room_no[32]; static u32 room_wait = 10000; static volatile long room_noes;
static u32 (*room_error)(void); static void (*room_error_)(u32); static int (*room_pc)(void *, u32);
static u32 room_free(void) {      /* MB the whole PC can still promise (PERFORMANCE_INFORMATION) */
    u64 p[13]; if (!room_pc || !room_pc(p, 104)) return 0;
    return p[2] > p[1] ? (u32)((p[2] - p[1]) * (p[10] >> 10) >> 10) : 0; }
static u32 room_says(void *u) {
    (void)u; u32 lines = 0;
    for (;; Sleep(10)) for (int i = 0; i < 32; i++) {
        RoomNo *n = &room_no[i]; long st = __atomic_load_n(&n->state, __ATOMIC_ACQUIRE);
        if (st < 2) continue;
        if (!n->said) {
            n->said = 1;
            if (++lines <= 200 || st == 5) api->log("room: Windows refused %u KB at block + %u KB (%s), error %u, the PC can still promise %u MB; refusal %d, asking again\n", n->kb, (u32)((n->at - room_lo) >> 10), n->file ? "for a file" : "first touch", n->error, n->mb, (int)room_noes); }
        if (st == 4) { if (lines <= 200) api->log("room: the %u KB at block + %u KB were given after %u ms\n", n->kb, (u32)((n->at - room_lo) >> 10), n->ms); }
        else if (st == 5) api->log("room: the %u KB at block + %u KB stay refused after %u ms (error %u, the PC can still promise %u MB). THE GAME CANNOT GO ON: this PC has no memory left to promise, please close other programs or let the paging file grow\n", n->kb, (u32)((n->at - room_lo) >> 10), n->ms, n->error, n->mb);
        else continue;
        n->said = 0; __atomic_store_n(&n->state, 0, __ATOMIC_RELEASE); } }
static int room_ask(u64 at, u64 size, int file) {      /* Windows said no: ask again for a while */
    u32 error = room_error ? room_error() : 0, t0 = GetTickCount(), ms = 0; RoomNo *n = 0; int ok = 0;
    __atomic_add_fetch(&room_noes, 1, __ATOMIC_RELAXED);
    for (int i = 0; i < 32 && !n; i++) { long none = 0; if (__atomic_compare_exchange_n(&room_no[i].state, &none, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) n = &room_no[i]; }
    if (n) { n->file = file; n->error = error; n->mb = room_free(); n->kb = (u32)(size >> 10); n->at = at; __atomic_store_n(&n->state, 2, __ATOMIC_RELEASE); }
    while (!ok && ms < room_wait) { Sleep(20); ok = room_take_((void *)at, size, 0x1000, 4) != 0; if (!ok && room_error) error = room_error(); ms = GetTickCount() - t0; }
    if (n) {
        n->ms = ms; if (!ok) { n->error = error; n->mb = room_free(); }
        __atomic_store_n(&n->state, ok ? 4 : 5, __ATOMIC_RELEASE);
        for (int i = 0; !ok && i < 100 && __atomic_load_n(&n->state, __ATOMIC_ACQUIRE) == 5; i++) Sleep(10); }      /* the line has to be out before the game ends */
    return ok; }
static int room_have(u64 from, u64 to, int file) {      /* takes the steps from..to lies in; what is taken already stays as it is */
    if (!room_lo || to <= room_lo || from >= room_hi) return 1;
    from &= ~(ROOM_STEP - 1); to = (to + ROOM_STEP - 1) & ~(ROOM_STEP - 1);
    if (from < room_lo) from = room_lo;
    if (to > room_hi) to = room_hi;
    return room_take_((void *)from, to - from, 0x1000, 4) || room_ask(from, to - from, file); }
static long room_touch(RoomFaults *e) {
    RoomFault *f = e->f;
    if (f->code != 0xC0000005u || f->n < 2 || f->q[0] == 8 || f->q[1] < room_lo || f->q[1] >= room_hi) return 0;      /* not ours */
    u32 error = room_error ? room_error() : 0; int ok = room_have(f->q[1], f->q[1] + 1, 0); if (room_error_) room_error_(error);      /* the error code belongs to whoever was interrupted */
    if (!ok) return 0;
    __atomic_add_fetch(&room_touched, 1, __ATOMIC_RELAXED); return -1; }
static void room_block(Ctx *c, void *u) {
    (void)u; u64 to = c->x[0]; room_block_(c);
    if ((u32)c->x[0] || room_lo) return;
    u64 b = PEEK(to, u64); RoomArea a;
    if (!b || room_query((void *)b, &a, sizeof a) != sizeof a || a.base != b || a.size < (1ull << 30)) return;
    if (!room_away((void *)b, a.size, 0x4000)) { api->log("room: the block stays as it was\n"); return; }
    room_hi = b + a.size; __atomic_store_n(&room_lo, b, __ATOMIC_SEQ_CST);
    api->log("room: a block of %u MB is taken only where it is used\n", (u32)(a.size >> 20)); }
static void room_r0(Ctx *c, void *u) { (void)u; room_have(c->x[2], c->x[2] + c->x[3], 1); room_read_[0](c); }
static void room_r1(Ctx *c, void *u) { (void)u; room_have(c->x[3], c->x[3] + c->x[4], 1); room_read_[1](c); }
static u32 room_empty(void *p, u64 n) {      /* 0: done */
    u64 a = (u64)p;
    if (room_lo && a >= room_lo && a + n <= room_hi) return room_away(p, n, 0x4000) ? 0 : 1;
    return room_drop ? room_drop(p, n) : 1; }

/* ---- 2 and 3: large pieces of the heaps. 71008c652c (heap, size, alignment, from behind?, leave it as it is?), 71008c692c (heap, size, alignment), 71008c67a4 (heap, piece). The size of a piece stands 24 bytes
 * before it; that is looked at once more with the first pieces, and nothing is given back if it is not so. */
#define ROOM_FROM (1u << 20)
#define ROOM_BACK (256u << 10)
static ImportFn room_get, room_get2, room_give; static int room_n, room_head;
static void room_(Ctx *c) {
    u32 size = (u32)c->x[1]; c->x[4] |= 1; room_get(c);
    u64 p = c->x[0], from = (p + 4095) & ~4095ull, to = (p + size) & ~4095ull;
    if (!p) return;
    if (room_n < 12) { int at = PEEK(p - 24, u64) == size ? 24 : 0; room_head = !room_n ? at : at == room_head ? at : 0; if (!room_head) api->log("room: the size of a piece is not where it was expected\n"); }
    if (to > from) room_empty((void *)from, to - from);
    room_n++; }
static void room_one(Ctx *c, void *u) { (void)u; if ((u32)c->x[1] < ROOM_FROM) { room_get(c); return; } room_(c); }
static void room_two(Ctx *c, void *u) { (void)u; if ((u32)c->x[1] < ROOM_FROM) { room_get2(c); return; } c->x[3] = 0; c->x[4] = 0; room_(c); }
static void room_out(Ctx *c, void *u) {
    (void)u; u64 p = c->x[1];
    if (p && room_head) { u64 n = PEEK(p - 24, u64), from = (p + 4095) & ~4095ull, to = (p + n) & ~4095ull; if (n >= ROOM_BACK && n < (1ull << 30) && to > from) room_empty((void *)from, to - from); }
    room_give(c); }

/* ---- 4: the working set. A part of 2 MB that was taken out and is back at the next visit is in use: it is left alone for 1, 3, 7 ... 63 visits. Below the aim nothing is done at all. */
#define ROOM_PART (2ull << 20)
static struct { u8 rest, wait, out; } room_part[16384]; static u64 room_page[1024];
static u32 room_vow(void) { u64 u[11]; *(u32 *)u = 80; return room_use((void *)-1, (RoomUse *)u, 80) ? (u32)(u[9] >> 20) : 0; }
static u32 room_mb(void) { RoomUse u; u.cb = sizeof u; return room_use((void *)-1, &u, sizeof u) ? (u32)(u.now >> 20) : 0; }
static u32 room_in(u64 p, u64 n) {      /* how many of the pages are in memory */
    u32 k = (u32)(n >> 12), r = 0; if (k > 512) k = 512;
    for (u32 i = 0; i < k; i++) { room_page[2 * i] = p + ((u64)i << 12); room_page[2 * i + 1] = 0; }
    if (!room_there((void *)-1, room_page, k * 16)) return 0;
    for (u32 i = 0; i < k; i++) r += room_page[2 * i + 1] & 1;
    return r; }
static u32 room_round(void *u) {
    (void)u; u32 aim = room_num("ROOM_AIM", 1600), rounds = 0, mb = 0; Sleep(300);
    for (;;) {
        u64 at = 0x10000; u32 t0 = GetTickCount(), before = room_mb(), left = 0, out = 0, did = 0; RoomArea a;
        if (before <= aim) { Sleep(200); continue; }
        while (at < 0x7ffffffe0000ull && room_query((void *)at, &a, sizeof a) == sizeof a) {
            u64 end = a.base + a.size; if (end <= at) break;
            if (a.state == 0x1000 && a.type == 0x20000 && !(a.prot & 0x1f1) && a.size >= (256u << 10)) for (u64 p = a.base; p < end; ) {      /* private, ordinary memory only */
                u64 to = (p & ~(ROOM_PART - 1)) + ROOM_PART; if (to > end) to = end;
                u32 h = (u32)((p >> 21) * 0x9e3779b1u) >> 18, in;
                if (!(did & 7)) mb = room_mb();
                if (mb <= aim) break;
                int hurry = mb > aim + 800;
                if (room_part[h].rest && !hurry) { room_part[h].rest--; left++; p = to; continue; }
                in = room_in(p, to - p);
                if (in > 8) {
                    did++;
                    if (room_part[h].out && in > 48 && !hurry) { u32 w = room_part[h].wait * 2 + 1; room_part[h].wait = room_part[h].rest = (u8)(w > 63 ? 63 : w); room_part[h].out = 0; left++; }
                    else { room_part[h].out = 1; room_leave((void *)p, to - p); out += in; if (!hurry) Sleep(4); else if (!(did & 7)) Sleep(1); } }
                p = to; }
            if (mb && mb <= aim) break;
            at = end; }
        if (++rounds <= 3 || rounds % 200 == 0) api->log("room: round %u took %u ms, %u MB in use before, %u after, %u MB taken out, %u parts left alone; %u MB promised, %d first touches\n", rounds, GetTickCount() - t0, before, room_mb(), out >> 8, left, room_vow(), (int)room_touched);
        Sleep(300); mb = 0; } }

static void room_start(void) {
    void *k = LoadLibraryA("kernel32.dll"), *(*first)(u32, void *) = (void *(*)(u32, void *))GetProcAddress(k, "AddVectoredExceptionHandler");
    room_take_ = (void *(*)(void *, u64, u32, u32))GetProcAddress(k, "VirtualAlloc"); room_away = (int (*)(void *, u64, u32))GetProcAddress(k, "VirtualFree"); room_query = (u64 (*)(const void *, RoomArea *, u64))GetProcAddress(k, "VirtualQuery");
    room_leave = (int (*)(void *, u64))GetProcAddress(k, "VirtualUnlock"); room_use = (int (*)(void *, RoomUse *, u32))GetProcAddress(k, "K32GetProcessMemoryInfo"); room_there = (int (*)(void *, void *, u32))GetProcAddress(k, "K32QueryWorkingSetEx");
    room_drop = (u32 (*)(void *, u64))GetProcAddress(k, "DiscardVirtualMemory");
    room_error = (u32 (*)(void))GetProcAddress(k, "GetLastError"); room_error_ = (void (*)(u32))GetProcAddress(k, "SetLastError"); room_pc = (int (*)(void *, u32))GetProcAddress(k, "K32GetPerformanceInfo");
    room_wait = room_num("ROOM_WAIT", 10) * 1000;
    if (first && room_take_ && room_away && room_query && room_num("ROOM_BLOCK", 1)) {      /* nn::fs::ReadFile (handle, offset, to, size) and (read, handle, offset, to, size) */
        int n = !!api->hook(0x710110a5d0ull, room_r0, 0, &room_read_[0]) + !!api->hook(0x7101109590ull, room_r1, 0, &room_read_[1]);
        if (n < 2) api->log("room: the file reads were not found, the block stays as it was\n");
        else { CreateThread(0, 65536, room_says, 0, 0, 0); first(1, (void *)room_touch); if (!api->hook(0x710110a810ull, room_block, 0, &room_block_)) api->log("room: the block was not found\n"); } }
    if (!api->hook(0x71008c652cull, room_one, 0, &room_get) || !api->hook(0x71008c692cull, room_two, 0, &room_get2) || !api->hook(0x71008c67a4ull, room_out, 0, &room_give)) api->log("room: the game's heaps were not found\n");
    if (room_query && room_leave && room_use && room_there && room_num("ROOM_SWEEP", 1)) CreateThread(0, 65536, room_round, 0, 0, 0); }
