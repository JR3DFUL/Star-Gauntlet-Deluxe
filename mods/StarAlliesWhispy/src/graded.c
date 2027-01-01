/* graded.c : colour changes of the whole picture (PostEffect.ColorGradingAnim). Star Allies sends the picture through a formula with five numbers; tools/grade_shader.py has put the original's own code for it into
   Deluxe's colour shader, as the kinds below zero. Here the numbers of this step are worked out as the original does (24fb1c: straight from one entry of the animation to the next) and handed over.
   A stage looks up once a picture which colours it has (b1193c): it asks the light of the room for a name (b4c228, 384 letters); there goes a name that is always in the file, so that the picture is coloured at all.
   The pass itself (8fcb0c) copies four words of its own (+3680 kind, +3684, +3688, +3692) for the shader; behind its first call (505e14) they become ours, and afterwards what they were. The third one is no number,
   for the pass would otherwise take the greater one of the second and the third.
   If the setup could not make the shader, grades.txt has no "formula" at its start and names tables instead (tools/boss_grades.py): the formula worked out for 16 x 16 x 16 colours. Deluxe mixes two tables by the
   distance of what is seen (kind 6: near at 3924, far at 3928): with both very far away the share is the same everywhere. Included by star_whispy.c, only with GRADES */
#ifdef GRADES
extern char grade_name[32]; extern int grade_from, grade_loop; static struct { char name[32]; int len, stays, n, wait[8], v[8][5]; } gr[8]; static struct { char name[32]; int len, stays, n, at[64], pair[64]; } gt[8]; static int ngr, gr_tables; static u64 gr_mine;
static int grade_int(const char **s, const char *e) { int x = 0, neg = 0; while (*s < e && **s == ' ') (*s)++; if (*s < e && **s == '-') neg = 1, (*s)++; while (*s < e && **s >= '0' && **s <= '9') x = x * 10 + *(*s)++ - '0'; return neg ? -x : x; }
static void tables_read(const char *s, const char *e) {
    while (s < e && ngr < 8) { int i = 0, v[3] = {0, 0, 0}; while (s < e && *s != ' ') { if (i < 31) gt[ngr].name[i++] = *s; s++; } gt[ngr].name[i] = 0; int k = -3; while (s < e && *s != '\n') { while (s < e && *s == ' ') s++; int x = 0; while (s < e && *s >= '0' && *s <= '9') x = x * 10 + *s++ - '0'; if (k < 0) v[k + 3] = x; else if (k < 128) (k & 1 ? gt[ngr].pair : gt[ngr].at)[k / 2] = x; k++; if (s < e && *s != ' ' && *s != '\n') s++; } s++; gt[ngr].len = v[0]; gt[ngr].stays = v[1]; gt[ngr].n = v[2] < 64 ? v[2] : 64; ngr++; }
    api->log("star: %d colour changes of the picture, by tables\n", ngr); }
static void grades_reset(void) { gr_mine = 0; if (ngr) return; int n = 0; const char *s = (const char *)mod_read("data\\grades.txt", &n), *e = s + n; if (!s) return; if (*s != 'f') { gr_tables = 1; tables_read(s, e); return; } while (s < e && *s++ != '\n') {}
    while (s < e && ngr < 8) { int i = 0; while (s < e && *s != ' ') { if (i < 31) gr[ngr].name[i++] = *s; s++; } gr[ngr].name[i] = 0; gr[ngr].len = grade_int(&s, e); gr[ngr].stays = grade_int(&s, e); gr[ngr].n = grade_int(&s, e);
        for (int k = 0; k < gr[ngr].n && k < 8; k++) { gr[ngr].wait[k] = grade_int(&s, e); for (int j = 0; j < 5; j++) gr[ngr].v[k][j] = grade_int(&s, e); } while (s < e && *s != '\n') s++; s++; if (gr[ngr].n > 0 && gr[ngr].n <= 8) ngr++; }
    api->log("star: %d colour changes of the picture\n", ngr); }
/* which pair of tables, and the share of the later one; -1 = the picture is as it is */
static int table_now(f32 *k) { if (!running || !here_() || !grade_name[0]) return -1; for (int g = 0; g < ngr; g++) if (s_eq(gt[g].name, grade_name) && gt[g].n) { int t = W.frame - grade_from, i = gt[g].n - 1; if (t < 0) t = 0; if (t >= gt[g].len) { if (grade_loop) t %= gt[g].len; else if (!gt[g].stays) return -1; else t = gt[g].len; }
        while (i > 0 && gt[g].at[i] > t) i--; int to = i + 1 < gt[g].n ? gt[g].at[i + 1] : gt[g].len; *k = to > gt[g].at[i] ? (f32)(t - gt[g].at[i]) / (f32)(to - gt[g].at[i]) : 0; return gt[g].pair[i]; } return -1; }
/* the five numbers of this step (1/16384); 0 = the picture is as it is */
static int grade_now(int *v) { if (!running || !here_() || !grade_name[0]) return 0; for (int g = 0; g < ngr; g++) if (s_eq(gr[g].name, grade_name)) { int t = W.frame - grade_from, i = 0; if (t < 0) t = 0;
        if (t >= gr[g].len) { if (grade_loop && gr[g].len > 0) t %= gr[g].len; else if (!gr[g].stays) return 0; else t = gr[g].len; }
        while (i < gr[g].n - 1 && t >= gr[g].wait[i]) t -= gr[g].wait[i++]; f32 k = i < gr[g].n - 1 ? (f32)t / gr[g].wait[i] : 0; const int *a = gr[g].v[i], *b = gr[g].v[k > 0 ? i + 1 : i]; for (int j = 0; j < 5; j++) { f32 x = a[j] + (b[j] - a[j]) * k; v[j] = (int)(x < 0 ? x - 0.5f : x + 0.5f); } return 1; } return 0; }
static ImportFn orig_grade, orig_gname, orig_gpass, orig_gfirst; static int gr_on, gr_v[5], gr_p = -1; static f32 gr_k; static u64 gr_pass;
static void gname_(Ctx *c, void *u) {
    (void)u; u64 to = c->x[0], back = c->x[30]; orig_gname(c); if (back != G + 0xb1198c || !gr_on) return; char n[10] = "Challenge"; if (gr_tables) { int p = gr_p; n[0] = 'S'; n[1] = 'a'; n[2] = 'L'; n[3] = 'B'; n[4] = (char)('0' + p / 100); n[5] = (char)('0' + p / 10 % 10); n[6] = (char)('0' + p % 10); n[7] = 0; }
    static int m, l; if (W.frame > l + 1 || W.frame < l) { if (m++ < 20) api->log("star: %d the picture's colours change: %s (before: %.40s)\n", frames_, grade_name, (const char *)to); } l = W.frame; for (int i = 0; i < (int)sizeof n; i++) AT(to, i, u8) = (u8)n[i]; }
static void grade_(Ctx *c, void *u) {
    (void)u; u64 g = c->x[0]; if (gr_tables) gr_k = 0, gr_p = table_now(&gr_k), gr_on = gr_p >= 0; else gr_on = grade_now(gr_v); orig_grade(c); if (!gr_on) { if (gr_mine) { gr_mine = 0; api->log("star: %d the picture has its own colours again, kind %d\n", frames_, AT(g, 3920, int)); } return; } gr_mine = g; gr_on = 0; if (gr_tables && AT(g, 3920, int) == 6) { AT(g, 3924, f32) = 1e7f * gr_k; AT(g, 3928, f32) = -1e7f * (1 - gr_k); } }
static void gpass_(Ctx *c, void *u) {
    (void)u; u64 p = c->x[0]; if (!gr_mine || gr_tables || p != gr_mine + 240) { orig_gpass(c); return; } u32 was[3] = {AT(p, 3680, u32), AT(p, 3684, u32), AT(p, 3688, u32)}; gr_pass = p; orig_gpass(c); gr_pass = 0; for (int i = 0; i < 3; i++) AT(p, 3680 + 4 * i, u32) = was[i]; }
static void gfirst_(Ctx *c, void *u) {
    (void)u; u64 back = c->x[30]; orig_gfirst(c); if (!gr_pass || back != G + 0x8fcb4c) return; u64 p = gr_pass; static int n6, l6; if (frames_ != l6 && frames_ % 10 == 0 && n6++ < 120) { l6 = frames_; api->log("star: %d colours: %d %d %d %d %d\n", frames_, gr_v[0], gr_v[1], gr_v[2], gr_v[3], gr_v[4]); }
    AT(p, 3680, u32) = 0x80000000u | (gr_v[4] & 0xffff); AT(p, 3684, u32) = (u32)(gr_v[2] & 0xffff) | (u32)(gr_v[3] & 0xffff) << 16; AT(p, 3688, u32) = 0x7fc00000u; AT(p, 3692, u32) = (u32)(gr_v[0] & 0xffff) | (u32)(gr_v[1] & 0xffff) << 16; }
static void grades_hook(void) { if (!api->hook(G + 0xb1193c, grade_, 0, &orig_grade) || !api->hook(G + 0xb4c228, gname_, 0, &orig_gname) || !api->hook(G + 0x8fcb0c, gpass_, 0, &orig_gpass) || !api->hook(G + 0x505e14, gfirst_, 0, &orig_gfirst)) api->log("star: the colours of the picture were not found\n"); }
#else
#define grades_reset()
#define grades_hook()
#endif
