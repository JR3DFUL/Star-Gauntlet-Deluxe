/* eaten.c : what a player has in his mouth when he gets on the ship, hangs on a vine or is thrown out of the ship. Star Allies' own script (Hero.GimmickUtil.CommonInit) asks for the weight (Vacuum.Attacker.eatWeight), makes
   the star he spits (Hero.WeaponUtil.CreateStarShot: one, two, three and more) and empties his mouth. The star is the original's own thing with its own script (Chara.AbilityNormal.StarShot, StarShotStrong, StarShotStrongBig);
   here is what those scripts ask for and nothing else of a fight does */
static u64 attacker_(Obj *o, int *who) { int i = o >= ghosts && o < ghosts + 4 ? (int)(o - ghosts) : o >= heroes && o < heroes + 4 ? (int)(o - heroes) : -1; *who = i; u64 h = i >= 0 && !own_(i) ? player_(i) : 0; return h ? peek(h + 528) : 0; }
/* Deluxe counts at +40 and adds the weights up at +4696. Whoever swallows or spits sets the count back, but not the weight: that goes only when he begins to suck again (e61854). So it says something only while the count is above 0 */
NAT("Scn.Step.Vacuum.Attacker.eatWeight()const") { int i; u64 m = attacker_(O(1), &i); int n = m ? (int)peek(m + 40) : 0, w = n > 0 ? (int)peek(m + 4696) : 0;
    if (i >= 0) { static int t; if (t++ < 20) vm_logf("player %d: ability %d, in the mouth %d, weight %d", i + 1, kind_of(&hxg[i]), n, w); } a[0].u = 0; a[0].i = w; }
/* 1240a8. What Deluxe itself does before its scenes: VacuumAttacker.resetVacuumCount (764d34), written here, since the script asks for the weight again at once; and resetVacuumHold (764d5c), in mouth_out, where the game may be called */
static int emptied[4];
NAT("Scn.Step.Vacuum.Attacker.reset()") { int i; u64 m = attacker_(O(0), &i); if (!m) return; static const int at[] = {40, 4176, 4260, 4304, 4388, 4696}; for (int k = 0; k < 6; k++) AT(m, at[k], u32) = 0; AT(m, 4688, u16) = 0; emptied[i] = 1; }
static void mouth_out(Ctx *c) { u64 h = hero_(), m = h ? peek(h + 528) : 0; if (!emptied[who]) return; emptied[who] = 0; if (!m || own_(who)) return; call(c, F_UNHOLD, 1, (u64[]){m}); call(c, F_FALL, 1, (u64[]){h}); /* out of the state with full cheeks */ api->log("star: %d player %d has spat out what he had in his mouth\n", frames_, who + 1); }
/* 127bfc: number, kind 3 (Create is 1, Karioto 2). Played like the others when it has a number (26a7e4) */
NAT("Snd.SeReqArg.PreProduct(uint)") { u32 *q = a[0].p; for (int i = 0; i < 6; i++) q[i] = 0; q[0] = a[1].w; q[4] = 3; }
/* 107578: the element of his ability. Only players of Deluxe get here with something in the mouth, and with that they have no ability */
ZERO("Scn.Step.Hero.ElementCtrl.element()const")
NAT("Scn.Step.CharaUtil.ModelScaleCtrl.setScale(const ref Hel.Vector3)") { V3 k = *V(1); if (k.x == k.y && k.x == k.z) O(0)->scale = k.x; else { static int t; if (!t++) vm_logf("a size that is not the same all round is not carried over: %s", O(0)->type); } }      /* ef4a8; the stars grow the same way all round */
NAT("Scn.Step.Camera.QuakeCtrl.request(int,const ref Hel.Vector3)") { quake_up = *V(2); quake_ask(a[1].i); quake_up = (V3){0, 1, 0}; }      /* de5a8: a strong star that flies through something shakes the way it flies */
NONE("Scn.Step.Chara.SettingData.setIsDeadInWater(bool)") NONE("Scn.Step.Chara.SettingData.setMoveRateInWater(float)") NONE("OColl.AttackData.setBlockBreakLv(int)")      /* no water and no blocks where they fly */
