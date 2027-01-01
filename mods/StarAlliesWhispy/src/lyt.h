/* lyt.h : the layouts of the fight, as lyt.c (the scripts' side) keeps them and lytpic.c shows them */
#ifndef LYT_H
#define LYT_H
typedef struct { char name[24], anim[32]; f32 frame, rate, len; int loop, end, looped, n; } LGroup;
typedef struct { char name[32]; V3 trans, rot; int moved, turned, hidden, n; u16 text[64]; int said; } LPane;
typedef struct LLay LLay; struct LLay { int live, gen, step, layer; char arc[64], name[48], part[32]; LLay *up, *hang; char hang_on[32]; LGroup g[8]; LPane p[8]; int ng, np; };
const char *lyt_text(const char *layout, int k, char *pane); extern LLay llays[48], *lpanel; extern V3 lbar_at;
#endif
