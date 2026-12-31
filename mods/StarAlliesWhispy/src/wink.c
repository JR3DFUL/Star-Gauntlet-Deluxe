/* blinking, engine 22f9c0 (WinkCtrl): an ended blink is cleared; while allowed, a counter runs down, then 20 to 239 frames are drawn anew and the blink starts on top of the other animations */
static struct { int kind, node, slot, on, left, playing, age, starts; } wink[4]; static int hx_no(HX *h) { return h >= hxs && h < hxs + 4 ? (int)(h - hxs) : 0; }
NAT("Scn.Step.Hero.WinkCtrl.setSlotKind(int)") { wink[hx_no(HO(0))].slot = a[1].i + 1; }
NAT("Scn.Step.Hero.WinkCtrl.setAnimKind(int)") { wink[hx_no(HO(0))].kind = a[1].i; }
NAT("Scn.Step.Hero.WinkCtrl.setNodeKind(int)") { wink[hx_no(HO(0))].node = a[1].i; }
NAT("Scn.Step.Hero.WinkCtrl.setIsValid(bool)") { wink[hx_no(HO(0))].on = a[1].w & 1; }
NAT("Scn.Step.Hero.WinkCtrl.setInvalidImmediate()") { int i = hx_no(HO(0)); wink[i].on = 0; wink[i].playing = 0; }
static void wink_step(HX *h) { int i = hx_no(h); if (!wink[i].slot || !h->me) return;
    if (wink[i].playing) { const char *n = entry_(h, wink[i].kind); int len = 0; for (int k = 0; k < nai; k++) if (s_eq(ai[k].name, n) && s_eq(ai[k].path, h->me->anim_path)) len = (int)ai[k].len; if (++wink[i].age >= len) wink[i].playing = 0; }
    if (!wink[i].on) return; if (wink[i].left > 0) wink[i].left--; if (wink[i].left > 0) return;
    wink[i].left = 20 + (int)(rnd() % 220); wink[i].playing = 1; wink[i].age = 0; wink[i].starts++; }
