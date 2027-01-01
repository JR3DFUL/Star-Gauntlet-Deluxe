/* A stomach ache. Some things cost health when they are swallowed (Vacuum.Receiver.setDamageSource): Whispy's cherries (not his apples) and King Dedede's food 2, Void's spell 7. Of several in the mouth the dearest counts (sa 2564cc).
   The original looks at it when Hero.Common.StateDrink ends, and only if the mouthful gave no ability, which comes first (procAnim): then Hero.Common.StateStomachache runs, for 30 steps. Spat out, they cost nothing.
   Deluxe has nothing like it, so the original's state runs in the player's ghost (star_whispy.c: mouth) */
static f32 ache_in[4], ache_cost[4]; static int ache_drinks[4];
static void ache_taken(u64 m, f32 v) { for (int i = 0; i < 4; i++) { u64 h = m && v > 0 ? player_(i) : 0; if (h && peek(h + 528) == m && v > ache_in[i]) ache_in[i] = v; } }
static Fn *ache_due(u64 h, u64 an) {      /* once in every step of his: has he just swallowed it? */
    u64 m = peek(h + 528); if (ache_in[who] <= 0 || !m) { ache_drinks[who] = 0; return 0; }
    int kind = an ? (int)(peek(an + 4880) & 0xffffffff) : 0;
    if (kind == 55) { if (!ache_drinks[who]) ache_drinks[who] = 1 + ((int)peek(m + 4388) > 0); return 0; }      /* Deluxe's AnimScript.Drink; 2 = there is an ability in it */
    if ((int)peek(m + 40) > 0) { ache_drinks[who] = 0; return 0; }      /* still in his mouth */
    f32 v = ache_in[who]; int d = ache_drinks[who]; ache_in[who] = 0; ache_drinks[who] = 0; if (d != 1) return 0;
    ache_cost[who] = v; return vm_fn("Scn.Step.Hero.Common.StateStomachache", "ChangeState(Scn.Step.Hero.Obj,Util.Decimal,int)"); }
