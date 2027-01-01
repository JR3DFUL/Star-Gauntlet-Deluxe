/* recover.c : a friend's heart frees a turned player (Hero.KibidangoReact): Common.StateRecoverTemptationPre and StateRecoverTemptation of the original. Everything but he stands still, the picture behind him goes dark (its plate of the
   ability, black at .85), he is drawn in front of it and cheers, and nothing can hurt him for the 30 frames after it. The scripts do all of this themselves; what stops the rest is theirs as well: a requestor is the world and a handle
   (sa 24bec8 to 24bfe8, 15a1a0 to 15a1c4), one that is refused asks again in the next frame, and the handle goes from the first state to the second. Kind 9 stops all nine kinds of things (39f600: 511).
   Here our own fight stands by W.stop, and the game by its own requestStopNormal (dx 765c5c), all kinds but the boss (16), whose turn this program has; he himself goes on by his Hero.ObjStop.setSpecial (dx 76fc10: + 336, the byte at 40) */
typedef struct { void *world; long long handle; } StopReq; static int rec_who, rec_n, rec_want;      /* rec_who: whose scene it is, his number + 1; rec_want: whose states run just now */
#define REC_MOST 240      /* it ends by itself after about 60; this is only the longest it may be */
#define RECOVER 1000      /* beside the scripts 144 and 145 in tempt_state */
#define SR(n) NAT("Scn.Step.OStop.Requestor." n)
static void rec_end(const char *why) { if (!rec_who) return; vm_logf("the scene of player %d ends after %d frames%s", rec_who, rec_n, why); rec_who = 0; W.stop = 0; fade_[FD_ABIL].on = 0; }
static void rec_free(StopReq *r) { if (r->handle == 2) rec_end(""); r->handle = -1; }
SR("this(Scn.Step.Component)") { StopReq *r = a[0].p; r->world = a[1].p; r->handle = -1; } SR("this(Scn.Step.Component,const ref OStop.ReqHandle)") { StopReq *r = a[0].p; r->world = a[1].p; r->handle = *(long long *)a[2].p; }
SR("isActive()") RI(((StopReq *)a[1].p)->handle != -1) SR("release()") { rec_free(a[0].p); } SR("takeHandle()") { StopReq *r = a[1].p; *(long long *)a[0].p = r->handle; r->handle = -1; }
SR("request(int)") { StopReq *r = a[1].p; rec_free(r); if (!has(vm_from, "StateRecoverTemptation")) { r->handle = 1; a[0].u = 1; return; } if (rec_who) { a[0].u = 0; return; }
    r->handle = 2; rec_who = rec_want; rec_n = 0; W.stop = REC_MOST; a[0].u = 1; vm_logf("everything stands still for player %d, who is himself again", rec_who); }
/* lights in front of everything, which go on meanwhile (permEffect.nonStop) */
NAT("Scn.Step.Core.PermEffectDetail.requestForeP(int,const ref Hel.Vector3)") { fx_ask(1, 0, a[1].i, *V(2), 1); }
static void rec_state(Obj *o, int i) { Fn *f = vm_fn("Scn.Step.Hero.Common.StateRecoverTemptationPre", "ChangeState(Scn.Step.Hero.Obj)"); if (!f) { vm_logf("no state for a freed player"); return; } rec_want = i + 1; vm_logf("player %d is called back, state by state", rec_want); Reg r = {.p = o}; vm_call(f, 1, &r); }
/* in each frame that stands still (sa_frame): a player with a body of our own has his turn here, one of Deluxe's in mouth() */
static int rec_on(int i) { return rec_who == i + 1; }
static void rec_step(void) { if (!rec_who) return; if (++rec_n > REC_MOST) { rec_end(", too long"); return; } int i = rec_who - 1; if (hxs[i].on) hero_step(&heroes[i]); }
