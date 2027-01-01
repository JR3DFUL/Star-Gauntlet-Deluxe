/* shade.c : the shadow under a character, Star Allies' Scn.Step.CharaUtil.InstancingShadow (natives sa ed500..ed6b8, made in 1a94ec, stepped in 1a9644, client 2546a0). It is the character's own outline, drawn from the
   side of the light into a small picture and laid on the ground below it. Deluxe has the very same part (program DecalShadow, manager at component + 336, client b04780): under.c hands our models to it, here is what the
   scripts say about each one and where its ground is. The values that nobody sets are the ones the constructors write: half width 5, half height 5, patch 2.5, shown.
   The radius (setRadius, setRadiusBaseScale, SettingData.setShadowRadius) and the node's height and direction switches are kept, but nothing reads them for the picture: 1a9878 works the size out (1b0dd8) and drops it. */
#define SHN(x) "Scn.Step.CharaUtil.InstancingShadow." x
NAT(SHN("setIsVisible(bool)")) { O(0)->sh.hide = !(a[1].i & 1); }
NAT(SHN("isVisible()const")) RI(!O(1)->sh.hide)
NONE(SHN("setViewOffset(const ref Hel.Vector3)"))      /* overwritten by the next step with the model's own offset */
NAT(SHN("setConstraintNode(const ref G3D.NodeRef)")) { Node n = *(Node *)a[1].p; O(0)->sh.no = n.o; O(0)->sh.ni = n.i; O(0)->sh.nw = n.w; }
NAT(SHN("setRadius(float)")) { O(0)->sh.r = a[1].f; }
NAT(SHN("radius()const")) RF(O(1)->sh.r != 0 ? O(1)->sh.r : .9f)
NONE(SHN("setRadiusBaseScale(const ref Hel.Vector3)")) NONE(SHN("setIsUseConstraintNodeHeight(bool)")) NONE(SHN("setIsUseConstraintNodeDir(bool)")) NONE(SHN("setForbidInterpPosYOnce()"))
NAT(SHN("setModelRadiusXZ(float)")) { O(0)->sh.mr = a[1].f; }
NAT(SHN("setModelHeight(float)")) { O(0)->sh.mh = a[1].f; }
NAT(SHN("setShadowVolumeRadiusXZ(float)")) { O(0)->sh.vr = a[1].f; }
NAT(SHN("setIsBigTextureSize(bool)")) { O(0)->sh.big = a[1].i & 1; }
NAT(SHN("canDrawAll()const")) RI(O(1)->sh.all)
NAT(SHN("setCanDrawAll(bool)")) { O(0)->sh.all = a[1].i & 1; }
NAT(SHN("setIsLongHeight(bool)")) { O(0)->sh.tall = a[1].i & 1; }
NAT(SHN("setIsLightDirForceUnitY(bool)")) { O(0)->sh.up = a[1].i & 1; }
NAT(SHN("setFixGroundHeight(float)")) { O(0)->sh.fix = 1; O(0)->sh.fixy = a[1].f; }
NAT(SHN("unsetFixGroundHeight()")) { O(0)->sh.fix = 0; }
NAT("Scn.Step.CharaUtil.GroundChecker.setUniquePos(const ref Hel.Vector2)") { O(0)->sh.upos_on = 1; O(0)->sh.upos = *(V2 *)a[1].p; }      /* 1a5144: the ray down starts there instead */
NAT("Scn.Step.CharaUtil.GroundChecker.setIsValid(bool)") { O(0)->sh.no_check = !(a[1].i & 1); }
/* the players' and friends' own part (Scn.Step.Hero.Shadow, sa 2290a0..2292d0) is the same thing with a node to follow: node 1 of the body as Hero.SettingInitializer says, their place itself while the scripts ask for that */
#define HSH(x) "Scn.Step.Hero.Shadow." x
static void sh_node(Obj *o, int n) { o->sh.no = o; o->sh.ni = n; o->sh.nw = 0; }
NAT(HSH("setIsVisible(bool)")) { O(0)->sh.hide = !(a[1].i & 1); }
NAT(HSH("setDefaultConstraintNode(int)")) { O(0)->sh.dn = a[1].i; sh_node(O(0), a[1].i); }
NAT(HSH("resetConstraintNode()")) { sh_node(O(0), O(0)->sh.dn); }
NAT(HSH("setConstraintNode(int)")) { sh_node(O(0), a[1].i); }
NAT(HSH("setConstraintLocationBase()")) { O(0)->sh.no = 0; }
NAT(HSH("setRadius(float)")) { O(0)->sh.r = a[1].f; }
NAT(HSH("radius()const")) RF(O(1)->sh.r != 0 ? O(1)->sh.r : .9f)
NONE(HSH("setRadiusBaseScale(const ref Hel.Vector3)")) NONE(HSH("setForbidInterpPosYOnce()"))
NAT(HSH("setShadowVolumeRadiusXZ(float)")) { O(0)->sh.vr = a[1].f; }
NAT(HSH("shadowVolumeRadiusXZ()const")) RF(O(1)->sh.vr != 0 ? O(1)->sh.vr : 2.5f)
NAT(HSH("setFixGroundHeight(float)")) { O(0)->sh.fix = 1; O(0)->sh.fixy = a[1].f; }
NAT(HSH("unsetFixGroundHeight()")) { O(0)->sh.fix = 0; }
NAT(HSH("setAdditionalOffset(const ref Hel.Vector3)")) { O(0)->sh.off = *V(1); }
NAT(HSH("unsetAdditionalOffset()")) { O(0)->sh.off = (V3){0, 0, 0}; }
/* the ground below: a ray from 0.1 over its place, 10 long (1a4fe0; 11 in rooms with the mark 5624, which nothing in the boss rooms' own files names; the picture is only .6 high, so it needs a floor to lie on anyway) */
static int shade_floor(Obj *o, V3 *g) {
    V3 p = o->pos; if (o->sh.no_check) return 0; if (o->sh.upos_on) p.x = o->sh.upos.x, p.y = o->sh.upos.y; else p.y += .1f;
    f32 f = land_floor(p); if (f > p.y || p.y - f > 10) return 0; *g = (V3){p.x, f, o->pos.z}; return 1;
}
/* 1 when it has a shadow now; at: the thing, gr: the middle of the patch */
static int shade_of(Obj *o, V3 *at, V3 *gr) {
    if (!o->live || o->gim || o->sh.hide || o->shadow == 2) return 0; *at = o->pos; V3 g;
    if (o->sh.fix) g = (V3){o->pos.x, o->sh.fixy, o->pos.z}; else if (!shade_floor(o, &g)) return 0;
    if (o->sh.no) { V3 q; Node n = {o->sh.no, o->sh.ni, o->sh.nw}; if (node_at(n, &q)) g.x = q.x, g.z = q.z; }
    g.x += o->sh.off.x + o->view_off.x + o->shk.x; g.z += o->sh.off.z + o->view_off.z + o->shk.z;      /* every step hands it the model's offset and shaking (197834, 1ab0e8), whatever a script said before */
    if (!o->sh.fix && g.y > o->pos.y) g.y = o->pos.y;      /* 1a9800: never above the thing itself */
    *gr = g; return 1;
}
