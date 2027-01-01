/* made.c : what we have the game make for our pictures: a model, its place, its animation and the recipe it was made by. The game's scripts make them one by one and have to delete them one by one
   (Gobj.Model, Gobj.Locator, Gobj.Anim, Gobj.ModelRecipe); nobody else does, and what is left stays in the heap of the rooms until the game is closed: 7 MB and more after every fight, of about 45 that are free there. So
   call() writes down each of them, and they go where the game deletes those of its own boss: while his room is taken down (boss_end). First the animations, which write into their models, then the models, the recipes, the places. */
enum { NMADE = 4096 }; static struct { u64 p; int k; } made_[NMADE]; static int nmade, made_lost;
static void made(int k, u64 p) { if (!p || (k != F_LOC && k != F_RECIPE && k != F_MODEL && k != F_ANIM)) return; if (nmade < NMADE) made_[nmade].p = p, made_[nmade++].k = k; else if (!made_lost++) api->log("star: more than %d models and parts in one fight, the rest will not be deleted\n", NMADE); }
static void dof_free(Ctx *c), fx_gone(Ctx *c);
static void made_end(Ctx *c) {
    fx_gone(c); dof_free(c);
    static const int kind[4][2] = {{F_ANIM, F_ANIM_END}, {F_MODEL, F_MODEL_END}, {F_RECIPE, F_RECIPE_END}, {F_LOC, F_LOC_END}}; int n[4] = {0}; if (!nmade) return;
    for (int j = 0; j < 4; j++) for (int i = nmade - 1; i >= 0; i--) if (made_[i].k == kind[j][0]) { call(c, kind[j][1], 1, (u64[]){made_[i].p}); n[j]++; }
    api->log("star: %d animations, %d models, %d recipes and %d places deleted%s\n", n[0], n[1], n[2], n[3], made_lost ? ", more could not be written down" : ""); nmade = made_lost = 0; }
/* a fight begins: normally nothing is left. In a room that is still the same one the things of the fight before are in the way; of a room that has gone without boss_end nothing may be touched any more */
static void under_free(Ctx *c);
static void made_begin(Ctx *c) { if (!nmade) return; if (room_over) { api->log("star: %d things of the last room were not deleted\n", nmade); nmade = made_lost = 0; } else { under_free(c); made_end(c); } }
