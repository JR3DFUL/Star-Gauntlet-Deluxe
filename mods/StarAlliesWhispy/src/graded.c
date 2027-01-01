/* graded.c : colour changes of the whole picture (PostEffect.ColorGradingAnim). Star Allies sends the picture through a formula; tools/boss_grades.py has made it into colour tables for Deluxe, and here the two that
   stand beside each other in time are picked, and how far it is between them. Deluxe mixes two tables by the distance of what is seen (kind 6, 8fcb0c: near at 3924, far at 3928): with both very far away the share is
   the same everywhere. Every frame it looks its tables up by the name at 3936 (8fdc6c). Included by star_whispy.c, only with GRADES */
#ifdef GRADES
extern char grade_name[32]; extern int grade_from, grade_loop; static struct { char name[32]; int len, stays, n, at[64], pair[64]; } gr[8]; static int ngr; static u64 gr_mine; static u8 gr_was[65]; static int gr_kind;
static void grades_reset(void) { gr_mine = 0; if (ngr) return; int n = 0; const char *s = (const char *)mod_read("data\\grades.txt", &n), *e = s + n; if (!s) return;
    while (s < e && ngr < 8) { int i = 0, v[3] = {0, 0, 0}; while (s < e && *s != ' ') { if (i < 31) gr[ngr].name[i++] = *s; s++; } gr[ngr].name[i] = 0; int k = -3; while (s < e && *s != '\n') { while (s < e && *s == ' ') s++; int x = 0; while (s < e && *s >= '0' && *s <= '9') x = x * 10 + *s++ - '0'; if (k < 0) v[k + 3] = x; else if (k < 128) (k & 1 ? gr[ngr].pair : gr[ngr].at)[k / 2] = x; k++; if (s < e && *s != ' ' && *s != '\n') s++; } s++; gr[ngr].len = v[0]; gr[ngr].stays = v[1]; gr[ngr].n = v[2] < 64 ? v[2] : 64; ngr++; }
    api->log("star: %d colour changes of the picture\n", ngr); }
/* which pair of tables, and the share of the later one; -1 = the picture is as it is */
static int grade_now(f32 *k) { if (!running || !here_() || !grade_name[0]) return -1; for (int g = 0; g < ngr; g++) if (s_eq(gr[g].name, grade_name) && gr[g].n) { int t = W.frame - grade_from, i = gr[g].n - 1; if (t < 0) t = 0; if (t >= gr[g].len) { if (grade_loop) t %= gr[g].len; else if (!gr[g].stays) return -1; else t = gr[g].len; }
        while (i > 0 && gr[g].at[i] > t) i--; int to = i + 1 < gr[g].n ? gr[g].at[i + 1] : gr[g].len; *k = to > gr[g].at[i] ? (f32)(t - gr[g].at[i]) / (f32)(to - gr[g].at[i]) : 0; return gr[g].pair[i]; } return -1; }
static ImportFn orig_grade; static void grade_(Ctx *c, void *u) {
    (void)u; u64 g = c->x[0]; f32 k = 0;
#ifdef MEASURE     /* which table every room asks for, also the rooms after this fight */
    { static char was[40] = "?"; static int told; char n[40]; for (int i = 0; i < 39; i++) n[i] = (char)AT(g, 3936 + i, u8); n[39] = 0; if (told < 200 && !(n[0] == 'S' && n[1] == 'a' && n[2] == 'L' && n[3] == 'B') && !s_eq(n, was)) { told++; cp(was, n, 40); api->log("measure: colour table asked for: %s, flag %d, kind %d, his fight %d\n", n[0] ? n : "none", AT(g, 8, u8), AT(g, 3920, int), here_()); } }
#endif
    int p = grade_now(&k); if (p >= 0 && gr_mine && gr_mine != g) p = -1;
    if (p < 0) { if (gr_mine == g) { gr_mine = 0; for (int i = 0; i < 64; i++) AT(g, 3936 + i, u8) = gr_was[i]; AT(g, 8, u8) = gr_was[64]; if (!gr_was[64]) AT(g, 3920, int) = gr_kind; /* what the picture goes by (b1cc94) */ api->log("star: %d the picture has its own colours again\n", frames_); } orig_grade(c); return; }
    if (!gr_mine) { gr_mine = g; for (int i = 0; i < 64; i++) gr_was[i] = AT(g, 3936 + i, u8); gr_was[64] = AT(g, 8, u8); gr_kind = AT(g, 3920, int); static int n; if (n++ < 20) api->log("star: %d the picture's colours change: %s, table %d (before: %d %.40s)\n", frames_, grade_name, p, gr_was[64], gr_was); }
    char n[8] = {'S', 'a', 'L', 'B', (char)('0' + p / 100), (char)('0' + p / 10 % 10), (char)('0' + p % 10), 0}; for (int i = 0; i < 8; i++) AT(g, 3936 + i, u8) = (u8)n[i]; AT(g, 8, u8) = 1; orig_grade(c);
    static int n6; if (n6++ < 3) api->log("star: %d kind %d, %d of a thousand of the later one\n", frames_, AT(g, 3920, int), m_(k)); AT(g, 3924, f32) = 1e7f * k; AT(g, 3928, f32) = -1e7f * (1 - k); }
static void grades_hook(void) { if (!api->hook(G + 0x8fdc6c, grade_, 0, &orig_grade)) api->log("star: the colour tables were not found\n"); }
#else
#define grades_reset()
#define grades_hook()
#endif
