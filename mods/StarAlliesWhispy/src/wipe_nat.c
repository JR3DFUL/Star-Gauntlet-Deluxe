/* wipe_nat.c : what scripts ask of Info.Wipe. Only the ship does so in a fight (TwinkleShip.StateDead); wipe.c draws it. Included by sa_host2.c */
static struct Wipe { int on; V3 at; } sa_wipe;      /* where it closes, in the room */
NAT("Scn.Step.Info.Wipe.startOutRot(const ref Hel.Vector3)") { sa_wipe.on = 1; sa_wipe.at = *V(1); vm_logf("the picture closes in a star round %d %d", (int)(sa_wipe.at.x * 1000), (int)(sa_wipe.at.y * 1000)); }
NAT("Scn.Step.Info.Wipe.startOutRot(const ref Hel.Vector3,bool)") { sa_wipe.on = 1; sa_wipe.at = *V(1); } NAT("Scn.Step.Info.Wipe.setTargetPos(const ref Hel.Vector3)") { sa_wipe.at = *V(1); } NAT("Scn.Step.Info.Wipe.hide()") { sa_wipe.on = 0; }
