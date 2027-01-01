/* fade.c : the plates of colour over the picture that scripts ask for (Scn.Step.Sfx.Manager: demoFade 253704, its kinds for a part of the scene, demoFadeOneShot 253734, abilityGetFade 2536ec, deadFade 2536f8). Star Allies has
   one plate for each, all in the group WorldFade (kinds: Chara, MapFar), under what lies over the picture (names, bars); Deluxe has one, that of the ability (its manager + 512), and is told here every step what to show.
   How strong a plate is goes towards 1 while it is on and towards 0 when it is off, by its share a step: demoFade at once (252548), ability .2 (251740), dead .25 (251a64), one shot .25 up and .075 down (252800).
   Included by sa_host2.c, before camera(); screen.c shows it (fade_show) */
typedef struct { f32 c[4], v; int on, len, at; } Fade; static Fade fade_[7]; enum { FD_DEMO, FD_CHARA, FD_FAR, FD_MIGHTY, FD_SHOT, FD_ABIL, FD_DEAD };
f32 fade_out[4]; int fade_kind = -1;      /* what is to be seen: its colour with the strength in it, and which plate it is; -1 none */
static void fade_reset(void) { for (int i = 0; i < 7; i++) { Fade *f = &fade_[i]; m_set(f, 0, sizeof *f); int b = i >= FD_ABIL; f->c[0] = f->c[1] = f->c[2] = b ? 0 : 1; f->c[3] = b ? .75f : 1; } fade_kind = -1; fade_out[3] = 0; }
static void fade_step(void) { fade_kind = -1; for (int i = 6; i >= 0; i--) { Fade *f = &fade_[i]; int on = i == FD_SHOT ? f->at < f->len : f->on; f32 k = i < FD_SHOT ? 1 : i == FD_ABIL ? f->at ? 1 : .2f : i == FD_DEAD ? .25f : on ? .25f : .075f; f->v += ((on ? 1 : 0) - f->v) * k; if (i == FD_SHOT && f->at < f->len) f->at++;
        if (f->v * f->c[3] >= 1e-4f && (fade_kind < 0 || f->v * f->c[3] >= fade_out[3])) { fade_kind = i; for (int q = 0; q < 3; q++) fade_out[q] = f->c[q]; fade_out[3] = f->v * f->c[3]; } } if (fade_kind < 0) fade_out[3] = 0; }
#define SFM(n, k) NAT("Scn.Step.Sfx.Manager." n) { a[0].p = &fade_[k]; }
#define FD(i) ((Fade *)a[i].p)
SFM("demoFade()", FD_DEMO) SFM("demoFadeChara()", FD_CHARA) SFM("demoFadeFar()", FD_FAR) SFM("demoFadeMighty()", FD_MIGHTY) SFM("demoFadeOneShot()", FD_SHOT) SFM("abilityGetFade()", FD_ABIL) SFM("deadFade()", FD_DEAD)
#define FDS(K) NAT("Scn.Step.Sfx." K ".setIsValid(bool)") { FD(0)->on = a[1].w & 1; } NAT("Scn.Step.Sfx." K ".isValid()const") RI(FD(1)->on)
#define FDC(K) NAT("Scn.Step.Sfx." K ".setColor(const ref Hel.Util.Color4)") { m_cpy(FD(0)->c, a[1].p, 16); }
FDS("DemoFade") FDC("DemoFade") FDS("AbilityGetFade") FDC("AbilityGetFade") FDS("DeadFade") FDC("DemoFadeOneShot") NAT("Scn.Step.Sfx.AbilityGetFade.setIsNoIntp(bool)") { FD(0)->at = a[1].w & 1; }
NAT("Scn.Step.Sfx.DemoFadeOneShot.start(int)") { FD(0)->len = a[1].i; FD(0)->at = 0; } NAT("Scn.Step.Sfx.DemoFadeOneShot.isValid()const") RI(FD(1)->at < FD(1)->len)
