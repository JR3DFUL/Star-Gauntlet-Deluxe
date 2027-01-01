/* env.c : the pictures of the surroundings (what is mirrored in everything, and the soft light from all sides). Star Allies takes them, like the lights, from the scenery that is on: "FinalInside" for the room of the cores,
   "FinalOutside" while the battle is in space. Deluxe's light of the room (dx b5c334, twice in the light manager: +16 and +59248) holds its two at 88 and 272; the room's own file has those of the room, tools/env_light.py makes the other.
   Included by space.c */
static void broken(const char *); static void pass_on(Ctx *, void *);
#define ENV_FILE "Step/Decoration/FinalOutside/FinalOutsideLight/Light01"
static ImportFn o_pic; static u64 env_pic[2][2], env_of; static int env_was = -1;      /* [0 the room, 1 space][soft, sharp] */
static void env_reset(void) { env_of = 0; env_was = -1; m_set(env_pic, 0, sizeof env_pic); }
static u64 env_find(Ctx *c, u64 dict, const char *name) { u64 keep[31]; for (int i = 0; i < 31; i++) keep[i] = c->x[i]; c->x[0] = dict; c->x[1] = P(name); o_pic(c); u64 t = c->x[0]; for (int i = 0; i < 31; i++) c->x[i] = keep[i]; return t ? AT(t, 144, u64) : 0; }
static void env_ahead(Ctx *c) {
    static char nn[2][16] = {"Diffuse", "Specular"}; env_reset(); if (!sa_file(ENV_FILE) || !o_pic) return; u64 m = light_manager(), f = sa_open(c, ENV_FILE); if (!m || !f || !AT(f, 320, u64)) { broken(ENV_FILE); return; }
    for (int i = 0; i < 2; i++) { env_pic[0][i] = AT(m, 16 + 88 + 184 * i, u64); env_pic[1][i] = env_find(c, AT(f, 320, u64), nn[i]); }
    if (!env_pic[1][0] || !env_pic[1][1] || !env_pic[0][0] || !env_pic[0][1]) { broken(ENV_FILE); return; } env_of = m; api->log("env: the surroundings of both sceneries are ready, the second light has the same ones: %d %d\n", AT(m, 59248 + 88, u64) == env_pic[0][0], AT(m, 59248 + 272, u64) == env_pic[0][1]); }
static void env_step(void) { u64 m = light_manager(); int k = space_now == 2; if (!env_of || m != env_of || !space_now) return; for (int i = 0; i < 2; i++) AT(m, 16 + 88 + 184 * i, u64) = AT(m, 59248 + 88 + 184 * i, u64) = env_pic[k][i]; if (k != env_was) { env_was = k; api->log("env: %d the surroundings are those of %s\n", frames_, k ? "space" : "the room"); } }
static void env_hooks(void) { api->log("env: hook %d\n", api->hook(G + 0x882a60, pass_on, &o_pic, &o_pic)); }
