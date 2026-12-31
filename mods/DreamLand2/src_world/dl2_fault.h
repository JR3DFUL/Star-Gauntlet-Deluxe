/* dl2_fault.h - test only (-DTEST_FAULT): says where an access violation happened, before anything else sees it. The game's own report needs a stack it can walk; without one the process just ends. */
typedef struct { u32 code, flags; void *next; u64 at; u32 n, pad; u64 info[15]; } FaultRec;
typedef struct { FaultRec *rec; u8 *ctx; } FaultPtrs;
static u32 (*fault_thread)(void);
static int (*fault_module)(u32, const void *, void **);
static u32 (*fault_name)(void *, char *, u32);
static int fault_busy, fault_n;
static void fault_say(const char *what, u64 a) {
    static char n[300]; void *m = 0; n[0] = 0; if (a > 0x10000 && fault_module(6, (void *)a, &m) && m) fault_name(m, n, 300);
    int k = 0; for (int i = 0; n[i]; i++) if (n[i] == '\\') k = i + 1; api->log("fault: %s %llx = %s + %llx\n", what, a, n + k, m ? a - (u64)m : 0ull); }
static int fault_seen(FaultPtrs *p) {
    if (p->rec->code != 0xc0000005 && p->rec->code != 0xc00000fd && p->rec->code != 0xc0000374) return 0;
    if (fault_busy || fault_n >= 12) return 0; fault_busy = 1; fault_n++;
    u64 *r = (u64 *)(p->ctx + 0x78);      /* rax rcx rdx rbx rsp rbp rsi rdi r8..r15 rip */
    api->log("fault: %d, code %x, thread %d, %s %llx, frame %d\n", fault_n, p->rec->code, fault_thread(), p->rec->info[0] ? "writing" : "reading", p->rec->info[1], frames_); fault_say("at", p->rec->at);
    api->log("fault: rax %llx rcx %llx rdx %llx rbx %llx rsp %llx rbp %llx rsi %llx rdi %llx r8 %llx r9 %llx\n", r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9]);
    static u64 w[64]; u64 got = 0; if (px_rpm && px_rpm((void *)-1, (void *)r[4], w, sizeof w, &got)) for (int i = 0, n = 0; i < 64 && n < 14; i++) { void *m = 0; if (w[i] > 0x10000 && fault_module(6, (void *)w[i], &m) && m) { n++; fault_say("stack", w[i]); } }
    fault_busy = 0; return 0; }
static void fault_start(void) {
    void *k = LoadLibraryA("kernel32.dll"); fault_module = (int (*)(u32, const void *, void **))GetProcAddress(k, "GetModuleHandleExA"); fault_name = (u32 (*)(void *, char *, u32))GetProcAddress(k, "GetModuleFileNameA");
    fault_thread = (u32 (*)(void))GetProcAddress(k, "GetCurrentThreadId");
    void *(*add)(u32, int (*)(FaultPtrs *)) = (void *(*)(u32, int (*)(FaultPtrs *)))GetProcAddress(k, "AddVectoredExceptionHandler"); void *h = add ? add(1, fault_seen) : 0; api->log("fault: handler %d\n", h != 0); }
