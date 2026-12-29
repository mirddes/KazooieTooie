// What Kazooie's cutscenes (../decomp/cutscenes) need from the rest of its engine:
// the places marked in a layout, the camera and its shaking, and the text that a
// path sets off. Written for this port, apart from the functions marked as copied
// from the Banjo-Kazooie decompilation (CC0,
// https://github.com/n64decomp/banjo-kazooie).
#include "shim.h"

#include <string.h>

// --- the places of a layout -----------------------------------------------------

// As they are in the file, but with the words the right way round for this
// machine: the paths' bit fields are read from them.
typedef struct {
    u32 words[5];
} Node;
#define KZ_NODES 4096 // their numbers have 12 bits
static Node *s_nodes;
static s32 s_node_count;
static s32 s_nodes_read;

#define NODE_X(node) ((s16)((node)->words[0] >> 16))
#define NODE_Y(node) ((s16)((node)->words[0] & 0xFFFF))
#define NODE_Z(node) ((s16)((node)->words[1] >> 16))
#define NODE_RADIUS(node) ((node)->words[1] >> 7 & 0x1FF)
#define NODE_CATEGORY(node) ((node)->words[1] >> 1 & 0x3F)
#define NODE_IS_KEY(node) ((node)->words[1] & 1)
#define NODE_ACTOR(node) ((node)->words[2] >> 16)
#define NODE_NUMBER(node) ((node)->words[4] >> 20)
#define NODE_NEXT(node) ((node)->words[4] >> 8 & 0xFFF)

void kz_forget_nodes(void) {
    kz_sand_steam_forget();
    kz_race_forget();
    s_node_count = 0;
}

void kz_node(const uint32_t words[5]) {
    kz_sand_steam_place(words);
    kz_race_place(words);
    if (s_nodes == NULL) s_nodes = kt_low_memory(KZ_NODES * sizeof(Node));
    if (s_nodes == NULL || s_node_count == KZ_NODES) return;
    memcpy(s_nodes[s_node_count++].words, words, sizeof(Node));
}

extern s16 *D_803858A0; // the sounds and tunes that paths have started
void kz_nodes_done(void) {
    // The game has stopped the last map's sounds, and may have given their places
    // to others.
    if (D_803858A0 != NULL) memset(D_803858A0, 0, 128 * sizeof(s16));
    func_80341BA0();
}

static Node *node_of(u32 number) {
    s32 i;
    for (i = 0; i < s_node_count; i++) {
        if (NODE_NUMBER(&s_nodes[i]) == number) return &s_nodes[i];
    }
    return NULL;
}

u32 func_80307E1C(void) { // the highest number
    u32 highest = 0;
    s32 i;
    for (i = 0; i < s_node_count; i++) highest = MAX(highest, NODE_NUMBER(&s_nodes[i]));
    return highest;
}

// Goes through all that have a number. arg0 is 0 to start again.
u32 func_80307EA8(s32 arg0, s32 at[3], s32 *next, s32 *is_key) {
    Node *node;

    if (arg0 == 0) {
        s_nodes_read = 0;
        return 0;
    }
    while (s_nodes_read < s_node_count) {
        node = &s_nodes[s_nodes_read++];
        if (NODE_NUMBER(node) == 0) continue;
        *next = NODE_NEXT(node);
        *is_key = NODE_IS_KEY(node);
        at[0] = NODE_X(node);
        at[1] = NODE_Y(node);
        at[2] = NODE_Z(node);
        return NODE_NUMBER(node);
    }
    return (u32)-1;
}

NodeProp *func_803080C8(s32 number) { return (NodeProp *)node_of(number); }

void func_8032DC70(s32 number) { // a key that is on no path
    Node *node = node_of(number);
    if (node != NULL) *node = s_nodes[--s_node_count];
}

bool nodeprop_findPositionFromActorId(enum actor_e id, s32 at[3]) {
    s32 i;
    for (i = 0; i < s_node_count; i++) {
        if (!NODE_IS_KEY(&s_nodes[i]) && NODE_CATEGORY(&s_nodes[i]) == 6 &&
            NODE_ACTOR(&s_nodes[i]) == id) {
            at[0] = NODE_X(&s_nodes[i]);
            at[1] = NODE_Y(&s_nodes[i]);
            at[2] = NODE_Z(&s_nodes[i]);
            return TRUE;
        }
    }
    return FALSE;
}

s32 codeA5BC0_getPositionAndSelectorOrRadius(NodeProp *it, s32 at[3]) {
    Node *node = (Node *)it;
    at[0] = NODE_X(node);
    at[1] = NODE_Y(node);
    at[2] = NODE_Z(node);
    return NODE_RADIUS(node);
}

// Puts an object that the layout made on its path, if it begins on one. As
// func_80305510 and func_803055E0 of core2/gccube.c.
void kz_follow_path(Actor *actor, s32 at[3], u32 number) {
    Node *node = number == 0 ? NULL : node_of(number);
    bool first = TRUE;
    s32 next[3];
    f32 from[3];
    s32 i;

    while (node != NULL && (first || NODE_IS_KEY(node)) && NODE_NEXT(node) != 0) {
        node = node_of(NODE_NEXT(node));
        first = FALSE;
    }
    if (first || node == NULL || NODE_IS_KEY(node)) {
        actor->unk44_14 = func_80341C78(at);
    } else {
        next[0] = NODE_X(node);
        next[1] = NODE_Y(node);
        next[2] = NODE_Z(node);
        actor->unk44_14 = func_80341D5C(at, next);
    }
    if (actor->unk44_14 < 0) return;
    for (i = 0; i < 3; i++) from[i] = at[i];
    actor->unk48 = func_803243D0(func_80342038(actor->unk44_14), from);
    actor->marker->unk2C_2 = TRUE;
}

// A place by the number of its object. With an actor, the nearest within a cube's
// reach of it, as cubeList_findNodePropByActorIdAndPosition_s32 looks around it.
NodeProp *nodeprop_findByActorIdAndActorPosition(enum actor_e id, Actor *actor) {
    static NodeProp found;
    const Node *best = NULL;
    f32 nearest = 2000.0f * 2000.0f;
    f32 x, y, z, distance;
    s32 i;

    for (i = 0; i < s_node_count; i++) {
        const Node *const node = &s_nodes[i];
        if (NODE_IS_KEY(node) || NODE_ACTOR(node) != id) continue;
        if (actor == NULL) {
            best = node;
            break;
        }
        x = NODE_X(node) - actor->position[0];
        y = NODE_Y(node) - actor->position[1];
        z = NODE_Z(node) - actor->position[2];
        distance = x * x + y * y + z * z;
        if (distance < nearest) {
            nearest = distance;
            best = node;
        }
    }
    if (best == NULL) return NULL;
    memset(&found, 0, sizeof(found));
    found.position[0] = NODE_X(best);
    found.position[1] = NODE_Y(best);
    found.position[2] = NODE_Z(best);
    found.selector_or_radius = NODE_RADIUS(best);
    found.actorId = id;
    return &found;
}
s32 nodeprop_getRadius(NodeProp *node) { return node->selector_or_radius; }

// --- the camera -------------------------------------------------------------------

#define CAMERA_CUTSCENE 1
static s32 s_camera; // Kazooie's kind, 2 for the one behind the player
static f32 s_view_at[3];
static f32 s_view_angles[3];

// From core2/code_34310.c, without the controller's motor.
typedef struct {
    f32 unk0;
    f32 unk4;
    f32 unk8;
    f32 unkC;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    u8  unk1C;
} Shake;
static Shake D_8037D840[4];

void func_802BB360(s32 arg0, f32 arg1){
    D_8037D840[arg0].unk10 = arg1;
}

void func_802BB378(s32 arg0, f32 arg1, f32 arg2){
    D_8037D840[arg0].unkC = D_8037D840[arg0].unk10;
    D_8037D840[arg0].unk8 = D_8037D840[arg0].unk10 + arg1;
    D_8037D840[arg0].unk18 = arg2;
    D_8037D840[arg0].unk0 = arg2;
}

void func_802BB3AC(s32 arg0, f32 arg1){
    D_8037D840[arg0].unk4 = arg1;
}

void func_802BB3C4(s32 arg0){
    D_8037D840[arg0].unk1C = 2;
}

void func_802BB3DC(s32 arg0, f32 arg1, f32 arg2){
    func_802BB360(arg0, arg1);
    func_802BB3AC(arg0, arg2);
    func_802BB3C4(arg0);
}

// How far each shake is out now: across, up, along, and up in the world.
static void update_shakes(f32 out[4]) {
    f32 temp_f0;
    f32 dt = time_getDelta();
    s32 phi_s1;

    for (phi_s1 = 0; phi_s1 < 4; phi_s1++) {
        Shake *it = &D_8037D840[phi_s1];
        out[phi_s1] = 0.0f;
        switch (it->unk1C) {
            case 2:
                it->unk14 = it->unk10 >= 0.0f ? 1.0f : -1.0f;
                out[phi_s1] = it->unk10;
                it->unk1C = 3;
                break;
            case 3:
                if (it->unk18 != 0.0f) {
                    temp_f0 = ml_max_f(0.0f, it->unk18 - dt);
                    it->unk18 = temp_f0;
                    it->unk10 = ml_map_f(temp_f0, it->unk0, 0.0f, it->unkC, it->unk8);
                } else {
                    it->unk10 *= it->unk4;
                }
                out[phi_s1] = it->unk14 * it->unk10;
                it->unk14 = -it->unk14;
                if (it->unk4 != 1.0f && mlAbsF(it->unk10) < 0.001f) it->unk1C = 1;
                break;
        }
    }
}

// The camera's own directions in the world, from its pitch and yaw.
static void view_axes(f32 right[3], f32 up[3], f32 back[3]) {
    f32 pitch = s_view_angles[0] * (f32)M_PI / 180.0f;
    f32 yaw = s_view_angles[1] * (f32)M_PI / 180.0f;
    f32 sp = sinf(pitch), cp = cosf(pitch), sy = sinf(yaw), cy = cosf(yaw);

    right[0] = cy;
    right[1] = 0.0f;
    right[2] = -sy;
    up[0] = sy * sp;
    up[1] = cp;
    up[2] = cy * sp;
    back[0] = sy * cp;
    back[1] = -sp;
    back[2] = cy * cp;
}

static f32 s_shaken[4];

int kz_camera(float at[3], float angles[3]) {
    f32 right[3], up[3], back[3];
    s32 i;

    if (s_camera != CAMERA_CUTSCENE) return 0;
    view_axes(right, up, back);
    for (i = 0; i < 3; i++) {
        // unk0 to unk2 of the shakes are up, across and along: func_802BB434.
        at[i] = s_view_at[i] + up[i] * s_shaken[0] + right[i] * s_shaken[1] +
                back[i] * s_shaken[2];
        angles[i] = s_view_angles[i];
    }
    at[1] += s_shaken[3];
    return 1;
}


void camera_setType(s32 type) { s_camera = type; }
void ncDynamicCamera_setState(s32 state) {} // Tooie's own camera takes over
void viewport_setPosition_vec3f(f32 at[3]) { ml_vec3f_copy(s_view_at, at); }
void viewport_setRotation_vec3f(f32 angles[3]) { ml_vec3f_copy(s_view_angles, angles); }
void viewport_getRotation_vec3f(f32 angles[3]) {
    if (s_camera == CAMERA_CUTSCENE) {
        ml_vec3f_copy(angles, s_view_angles);
    } else {
        kt_camera_angles(angles);
    }
}
bool kz_view_position(f32 at[3]) {
    if (s_camera != CAMERA_CUTSCENE) return FALSE;
    ml_vec3f_copy(at, s_view_at);
    return TRUE;
}

// Whether something is on the screen, with so much to spare. The four sides are
// those that viewport_update of core1/viewport.c makes.
bool viewport_func_8024DB50(f32 at[3], f32 distance) {
    f32 camera[3], away[3], right[3], up[3], back[3], kept[3];
    f32 x, y, z;
    f32 wide, tall;
    s32 i;

    viewport_getPosition_vec3f(camera);
    ml_vec3f_copy(kept, s_view_angles);
    viewport_getRotation_vec3f(s_view_angles);
    view_axes(right, up, back);
    ml_vec3f_copy(s_view_angles, kept);
    for (i = 0; i < 3; i++) away[i] = at[i] - camera[i];
    x = ml_vec3f_dot_product(away, right);
    y = ml_vec3f_dot_product(away, up);
    z = ml_vec3f_dot_product(away, back);
    wide = (x < 0 ? -x : x) * 0.8922f + z * 0.4517f;
    tall = (y < 0 ? -y : y) * 0.9397f + z * 0.3420f;
    return wide < distance && tall < distance;
}
bool viewport_isPointOutsideFrustum_vec3f(f32 at[3]) { // TRUE if it is inside
    return viewport_func_8024DB50(at, 0.0f);
}

int kz_map_flag(int flag) { return mapSpecificFlags_get(flag); }

// --- the game ---------------------------------------------------------------------

bool func_802E4A08(void) { return FALSE; } // a recording is being played
s32 gameSelect_getGameNumber(void) { return 0; }
s32 jiggyscore_total(void) { return 0; } // the caller doesn't use it
s32 player_getExitId(void) { return kt_entrance(); }
bool func_8028FBD4(f32 at[3]) { return FALSE; } // the player listens

// The words that go with a path, with their own speed.
int func_803110F8(s32 text, s32 speed, s32 arg2, s32 arg3,
                  void (*after)(ActorMarker *, enum asset_e, s32)) {
    gcdialog_showDialog(text + ASSET_E57_DIALOG_UNKNOWN, 0x84, NULL, NULL, after, NULL);
    kt_text_speed(speed, arg2, arg3);
    return 1;
}

// --- sound ------------------------------------------------------------------------

bool func_8030ED70(enum sfx_e id) { return kt_sound_goes_on(id); }
bool musicSlot_func_802501A0(u8 slot, s32 marker, s32 *channel) {
    const bool passed = kt_music_marker(marker); // which forgets it
    return passed && !kz_beat_of_last_scene(marker);
}
void musicSlot_func_80250170(u8 slot, s32 marker, s32 arg2) {} // asking forgets it

// A cutscene's camera must not stand still for good because a beat was missed.
#define CAMERA_MARKER 0x12
static s32 s_camera_waited; // steps
void kz_waits_for_music(s32 kind, s32 marker) {
    if (kind == 0x66 || kind == 0x6C) s_camera_waited = 0;
    kt_log_wait(kind, marker, TRUE, 0.0f);
}
bool kz_waited_enough(s32 marker_kind, s32 kind, s32 marker) {
    const s32 most = (gsworld_getMap() == MAP_81_CS_INTRO_GL_DINGPOT_2 ? 8 : 40) * 30;
    if (marker_kind != CAMERA_MARKER || ++s_camera_waited < most) return FALSE;
    s_camera_waited = 0;
    kt_log_wait(kind, marker, FALSE, most / 30.0f);
    return TRUE;
}
void musicSlot_stepToChannelMask(s32 slot, u16 mask, f32 speed) {
    kt_music_channels(mask, speed);
}
int func_8025AEEC(void) { return kt_music_marker(0x6A); }
void func_8025A2D8(void) { kt_quiet_music(TRUE, 32000); }
void func_8025A2FC(s32 volume, s32 step) { kt_quiet_music(volume == 0, step); }

// --- particles ----------------------------------------------------------------------

void func_802EFC28(ParticleEmitter *this,
                   ParticleSettingsScaleAndLifetimeDrawModeEmitCount *settings) {
    particleEmitter_setScaleAndLifetimeRanges(this, &settings->scale_and_lifetime);
    particleEmitter_setDrawMode(this, (s32)settings->drawmode);
    particleEmitter_emitN(this, (s32)settings->count);
}
void particleEmitter_manualFree(ParticleEmitter *this) {
    kt_call(0x800B5534, 1, (u32[]){(u32)(uintptr_t)this});
}

// --- drawing --------------------------------------------------------------------------

// The colour of the whole room, for lightning.
static struct {
    f32 left, whole;
    f32 from[3], to[3], now[3];
} s_tint = {0, 0, {255, 255, 255}, {255, 255, 255}, {255, 255, 255}};

void func_8031B908(s32 red, s32 green, s32 blue, f32 seconds) {
    f32 to[3] = {red, green, blue};
    s32 i;
    for (i = 0; i < 3; i++) {
        s_tint.from[i] = s_tint.now[i];
        s_tint.to[i] = to[i];
        if (seconds == 0.0f) s_tint.now[i] = to[i];
    }
    s_tint.left = s_tint.whole = seconds;
}
static void step_tint(void) {
    s32 i;
    if (s_tint.left <= 0.0f) return;
    s_tint.left = ml_max_f(0.0f, s_tint.left - time_getDelta());
    for (i = 0; i < 3; i++) {
        s_tint.now[i] =
            ml_map_f(s_tint.left, s_tint.whole, 0.0f, s_tint.from[i], s_tint.to[i]);
    }
}
void kz_tint(float colour[3]) {
    s32 i;
    for (i = 0; i < 3; i++) colour[i] = s_tint.now[i];
}

// --- each map and each frame ----------------------------------------------------------

extern VLA *D_803810A0; // sounds that go on, of loop_sounds.c
void kz_cutscene_new_map(void) {
    if (D_803810A0 != NULL) vector_free(D_803810A0);
    func_802F9CD8();
    s_camera = 0;
    kz_conductor_new_map();
    memset(D_8037D840, 0, sizeof(D_8037D840));
    memset(s_shaken, 0, sizeof(s_shaken));
    s_tint.left = 0.0f;
    s_tint.now[0] = s_tint.now[1] = s_tint.now[2] = 255.0f;
}

void kz_cutscene_step(void) {
    update_shakes(s_shaken);
    step_tint();
    func_802FA0F8(); // sounds that go on
    kz_conductor_step();
    kz_trace_scene();
    // Eyes that the map's flags open and close. It clears those flags, so it is
    // only for the cutscenes' maps, as in gsworld.c.
    if (level_get() == LEVEL_D_CUTSCENE) func_802C79C4();
}

// Objects without a model.
Actor *func_80325340(ActorMarker *marker, Gfx **gfx, Mtx **mtx, Vtx **vtx) { return NULL; }

// --- copied: core2/code_9E370.c, core2/code_34790.c and core1/ml.c -----------------------

void func_80326244(Actor *this){
    actor_collisionOff(this);
    this->marker->unk2C_1 = 1;
    func_80343DEC(this);
}

void func_802BC434(f32 arg0[3], f32 arg1[3], f32 arg2[3]) {
    ml_horizontal_and_vertical_angles(arg1[0], arg1[1], arg1[2], arg2[0], arg2[1], arg2[2], &arg0[0], &arg0[1]);
    arg0[0] = mlNormalizeAngle(-arg0[0]);
    arg0[2] = 0.0f;
}

f32 mlNormalizeAngle(f32 angle)
{
    if (angle < 0.0)
    {
        angle = mlNormalizeAngle(-angle);
        angle = 360.0 - angle;
    }

    if (angle >= 360.0)
        angle -= 360.0 * (s32)(angle / 360.0);

    return angle;
}

f32 ml_interpolate_f(f32 arg0, f32 arg1, f32 arg2)
{
    return arg0 * (arg2 - arg1) + arg1;
}

bool ml_isZero_vec3f(f32 vec[3])
{
    return !(vec[0] != 0 || vec[1] != 0 || vec[2] != 0);
}

f32 ml_max_f(f32 arg0, f32 arg1)
{
    return arg0 > arg1 ? arg0 : arg1;
}

void ml_vec3f_roll_rotate_copy(f32 dst[3], f32 src[3], f32 roll)
{
    f32 cos, sin;
    f32 val;

    roll *= M_PI / 180.0;

    cos = cosf(roll);
    sin = sinf(roll);

    val = (src[0] * cos) - (src[1] * sin);
    dst[1] = (src[0] * sin) + (src[1] * cos);
    dst[2] = src[2];
    dst[0] = val;
}

void ml_vec3f_to_vec3w(s32 dst[3], f32 src[3])
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

void func_80258CDC(f32 vec1[3], f32 vec2[3])
{
    vec1[0] = mlAbsF(vec1[0]) + mlAbsF(vec2[0]);
    vec1[1] = mlAbsF(vec1[1]) + mlAbsF(vec2[1]);
    vec1[2] = mlAbsF(vec1[2]) + mlAbsF(vec2[2]);
}

// The controller's motor.
void baMotor_80250D94(f32 arg0, f32 arg1, f32 arg2) {}
void baMotor_80250E6C(f32 arg0, f32 arg1) {}
