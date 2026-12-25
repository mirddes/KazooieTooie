// The functions of Kazooie's cutscenes (../decomp/cutscenes), with the types they
// have in the decompilation (CC0), and what cutscene_shim.c adds to them.
#ifndef KAZOOIE_ENEMIES_CUTSCENES_H
#define KAZOOIE_ENEMIES_CUTSCENES_H
#include "structs.h"
#include "functions.h"
// anseq.c
void __anSeq_func_802888C0(s32 arg0, s32 arg1);
void __anSeq_func_80288914(s32 arg0, s32 arg1, s32 arg2);
void __anSeq_func_8028894C(s32 arg0, s32 arg1, s32 arg2);
void __anSeq_func_8028984(s32 arg0, s32 arg1);
void __anSeq_func_80289C8(s32 arg0, s32 arg1);
void __anSeq_func_80289F4(s32 arg0);
void __anSeq_func_8028AE0(s32 arg0);
void __anSeq_func_8028B14(enum sfx_e arg0);
void __anSeq_func_80288B34(s32 arg0, s32 arg1);
void __anSeq_func_80288B60(s32 arg0, s32 arg1, s32 arg2);
void __anSeq_updateStep(vector(AnSeqElement) **ppAnSeq, AnSeqElement *pStep);
void anSeq_clear(vector(AnSeqElement) **ppAnSeq);
AnSeqElement * __anSeq_pushStep( vector(AnSeqElement) **ppAnSeq, f32 duration, s32 arg_cnt, void *funcPtr, s32 arg0, s32 arg1, s32 arg2);
void anSeq_PushStep_0Arg(vector(AnSeqElement) **ppAnSeq, f32 duration, void *func_ptr);
void anSeq_PushStep_1Arg(vector(AnSeqElement) **ppAnSeq, f32 duration, void *func_ptr, s32 arg0);
void anSeq_PushStep_2Arg(vector(AnSeqElement) **ppAnSeq, f32 duration, void *func_ptr, s32 arg0, s32 arg4);
void anSeq_PushStep_3Arg(vector(AnSeqElement) **ppAnSeq, f32 duration, void *func_ptr, s32 arg0, s32 arg4, s32 arg5);
void anSeq_PushStep_ManyArg(vector(AnSeqElement) **ppAnSeq, f32 duration, void *func_ptr, void* arg_ptr, s32 arg_size);
void anSeq_func_80288E68(vector(AnSeqElement) **ppAnSeq, f32 duration, s32 arg2, f32 arg3, f32 arg4);
void anSeq_func_80288EB0(vector(AnSeqElement) **ppAnSeq, f32 duration, s32 arg2, f32 arg3, f32 arg4);
void anSeq_func_80288EF8(vector(AnSeqElement) **ppAnSeq, f32 duration, s32 arg2, f32 arg3);
void anSeq_func_80288F38(vector(AnSeqElement) **ppAnSeq, f32 duration, s32 arg2, f32 arg3);
void anSeq_func_80288F78(vector(AnSeqElement) **ppAnSeq, f32 duration, s32 arg2);
void anSeq_func_80288FA8(vector(AnSeqElement) **ppAnSeq, f32 duration, enum sfx_e sfx_id);
void anSeq_func_80288FD8(vector(AnSeqElement) **ppAnSeq, f32 duration, s32 arg2);
void anSeq_func_80289008(vector(AnSeqElement) **ppAnSeq, f32 duration, s32 arg2, s32 arg3);
void anSeq_func_80289048(vector(AnSeqElement) **ppAnSeq, f32 duration, s32 arg2, s32 arg3, s32 arg4);
void anSeq_func_80289090(vector(AnSeqElement) **ppAnSeq, f32 duration, s32 arg2, f32 arg3);
void anSeq_free(vector(AnSeqElement)** ppAnSeq);
vector(AnSeqElement) **anSeq_new(void);
void anSeq_setActivationFrameDelay(vector(AnSeqElement) **ppAnSeq, s32 arg1);
void anSeq_update(vector(AnSeqElement) **ppAnSeq, AnimCtrl *pAnCtl);
// blink.c
void func_802C7080(Actor *actor, s32 arg1, f32 arg2, f32 arg3);
void func_802C71F0(Actor *actor);
void func_802C7318(Actor *actor);
void func_802C7478(Actor *actor);
void func_802C74F4(Actor *actor, s32 arg1, f32 arg2);
void func_802C7568(enum actor_e actor_id, s32 arg1, f32 arg2);
void func_802C75A0(Actor *actor, s32 arg1);
void func_802C75C8(enum actor_e actor_id, s32 arg1);
void func_802C75F8(Actor *actor, s32 arg1);
void func_802C7600(enum actor_e actor_id, s32 arg1);
void func_802C7630(enum actor_e actor_id);
void func_802C7650(enum actor_e actor_id);
void func_802C7670(enum actor_e actor_id);
void func_802C7690(enum actor_e actor_id);
void func_802C76D4(enum actor_e actor_id);
void func_802C7718(enum actor_e actor_id);
void func_802C775C(enum actor_e actor_id);
void func_802C777C(enum actor_e actor_id);
int func_802C779C(s32 arg0);
void func_802C79C4(void);
// cutscene_actor.c
void func_802E0710(Actor *this);
Actor *func_802E0738(ActorMarker *marker, Gfx **gfx, Mtx **mtx, Vtx **vtx);
void func_802E07C0(Actor *this);
void func_802E07E0(Actor *this);
void chFireSparkle_update(Actor *this);
// cutscene_camera.c
void func_802CD870(Actor *this);
void func_802CD898(Actor *this);
void func_802CD8C0(Actor *this);
void func_802CDAC4(Actor *this);
void func_802CDB18(Actor *this);
// glspline.c
f32 func_80340700(f32 value, f32 min, f32 max);
bool func_80340748(s32 arg0, s32 arg1, s32 arg2, f32 arg3[3], s32 arg4, s32 arg5, s32 arg6);
s32 func_80340760(s32 arg0, s32 *arg1, f32 *arg2, f32 *arg3, s32 arg4, f32 *arg5, f32 *arg6);
f32 glspline_catmull_rom_interpolate(f32 x, s32 knotCount, f32 *knotList);
void func_80340BE4(f32 x, s32 length, s32 stride, s32 width, f32 *arg4, f32 dst[3]);
void func_80341180(f32 arg0, s32 arg1, s32 arg2, f32 arg3[3], f32 arg4[3]);
void func_803411B0(void);
void func_80341A54(void);
void func_80341BA0(void);
s32 func_80341C78(s32 arg0[3]);
s32 func_80341D5C(s32 arg0[3], s32 arg1[3]);
s32 func_80341EC4(f32 arg0[3]);
struct56s *func_80341EF0(f32 arg0[3]);
s32 func_80341F2C(s32 arg0);
struct56s *func_80341F64(s32 arg0);
f32 func_80341FB0(s32 arg0, f32 arg1, f32 *arg2, f32 arg3);
struct56s *func_80342038(s32 indx);
int func_80342064(s32 arg0);
s32 func_80342070(s32 arg0);
s32 func_803420BC(s32 arg0, s32 arg1, s32 arg2);
s32 func_803421A4(s32 arg0, f32 arg1);
s32 func_80342244(s32 arg0);
f32 func_80342260(s32 arg0, f32 arg1, s32 arg2);
void func_803422AC(ActorMarker *caller, enum asset_e text_id, s32 arg2);
void func_803430B4(Actor *arg0);
void func_803431D0(Actor *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_80343654(Actor *this);
s32 func_80343694(Actor *actor, s32 indx, s32 begin, s32 end, s32 count, s32 stride);
s32 func_803438E0(Actor *actor, s32 arg1, s32 arg2, s32 arg3);
int func_80343D50(Actor *this, s32 arg1, s32 arg2, s32 arg3);
void func_80343DEC(Actor *this);
void func_80343E20(s32 arg0, s32 arg1, f32 arg2, s32 arg3);
struct56s *func_80343F00(s32 indx, f32 arg1[3]);
void glspline_defrag(void);
bool func_80344040(Actor *this);
// green_glow.c
void func_8038CDE0(ParticleEmitter *pCtrl);
void func_8038CE98(ParticleEmitter *pCtrl);
// house_sequences.c
void SM_func_803863F0(vector(AnSeqElement) **this, ActorMarker *arg1);
void SM_func_80386420(vector(AnSeqElement) **arg0, ActorMarker *arg1);
// lookup.c
enum comusic_e lookup_getCoMusicId(s32 idx);
enum sfx_e lookup_getSfxId(s32 idx);
enum asset_e lookup_getAnimAssetId(s32 idx);
// loop_sounds.c
void func_802F9AA0(struct4Es *this, s32 arg1);
s32 func_802F9AA8(enum sfx_e arg0);
int func_802F9C0C(s32 arg0);
void func_802F9C48(void);
void func_802F9CD8(void);
void func_802F9D38(s32 arg0);
s32 func_802F9D8C(s32 arg0);
void func_802F9DB8(s32 arg0, f32 arg1, f32 arg2, f32 arg3);
void func_802F9E44(s32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4);
void func_802F9EC4(s32 arg0, f32 arg1[3], s32 arg2, s32 arg3);
void func_802F9F48(s32 arg0, s32 arg1);
void func_802F9F80(s32 arg0, f32 arg1, f32 arg2, f32 arg3);
void func_802F9FD0(s32 arg0, f32 arg1, f32 arg2, f32 arg3);
void func_802FA028(s32 arg0, s32 arg1);
void func_802FA060(s32 arg0, s32 arg1, s32 arg2, f32 arg3);
void func_802FA0B0(s32 arg0, s32 arg1);
void func_802FA0F8(void);
void func_802FA4E0(void);
void func_802FA508(void);
// sequence_table.c
void func_80361A30(f32 arg0[3], s32 arg1);
void func_80361AB0(s32 marker, s32 arg1);
void func_80361AE0(s32 arg0, s32 arg1, s32 arg2);
void func_80361B68(s32 arg0, s32 arg1);
void func_80361B98(s32 arg0, s32 arg1, s32 arg2);
void func_80361BD0(s32 arg0, s32 arg1, s32 arg2);
void func_80361C24(vector(AnSeqElement) **arg0, f32 arg1, ActorMarker * arg2, s32 arg3);
void func_80361C64(vector(AnSeqElement) **arg0, f32 arg1, ActorMarker * arg2, s32 arg3, s32 arg4);
void func_80361CAC(vector(AnSeqElement) **arg0, f32 arg1, ActorMarker *arg2, f32 arg3);
void func_80361CF4(vector(AnSeqElement) **arg0, f32 arg1, ActorMarker *arg2, f32 arg3);
void func_80361D3C(vector(AnSeqElement) **arg0, f32 arg1, s32 arg2, s32 arg3);
void func_80361DC4(Actor *this);
void func_80361E10(Actor *this);
void func_80361E9C(Actor *this);
void func_80361EE0(Actor *this);
// shown_parts.c
void func_803246F0(u8* self, s32 indx);
void func_80324700(u8* self);
void func_80324770(u8* self, s32 indx, s32 value);
void func_8032477C(u8 *self);
u8 *func_8032479C(void);
// smoke_trail.c
void func_8038D080(ParticleEmitter *pCtrl);
Actor* func_8038D13C(ActorMarker *marker, Gfx **gfx, Mtx **mtx, Vtx **vtx);
void func_8038D218(Actor *this);
// spline_math.c
void func_80323240(struct56s *arg0, f32 arg1, f32 arg2[3]);
f32 func_803232AC(f32 *arg0, f32 arg1, f32 arg2, s32 arg3, f32 arg4);
f32 func_803233F8(struct56s *arg0);
f32 func_803234FC(struct56s *arg0, f32 arg1, f32 arg2);
f32 func_80323540(struct56s *arg0, f32 arg1, f32 arg2, f32 arg3);
f32 func_8032358C(struct56s *arg0, f32 arg1[3]);
f32 func_803237E8(struct56s *arg0);
f32 func_80323A48(f32 arg0[3], s32 arg1, f32 arg2, f32 arg3, f32 arg4);
f32 func_80323F74(struct56s * arg0, f32 arg1, f32 arg2);
f32 func_80323FDC(struct56s *arg0, f32 arg1, f32 arg2, s32 *arg3);
f32 func_80324078(struct56s *arg0, f32 arg1, f32 arg2);
f32 func_803240E0(struct56s *arg0, f32 arg1, f32 arg2, bool *arg3);
void func_8032417C(struct56s *arg0, f32 arg1, f32 arg2[3], f32 arg3[3]);
f32 func_8032429C(struct56s *this, f32 arg1[3], f32 min, f32 max, f32 step);
f32 func_803243D0(struct56s *arg0, f32 arg1[3]);
// star_trail.c
void cutscenes_func_8038CB20(ParticleEmitter *pCtrl);
Actor* func_8038CBCC(ActorMarker *marker, Gfx **gfx, Mtx **mtx, Vtx **vtx);
void func_8038CCA8(Actor *this);
// cutscene_shim.c
void actor_postdrawMethod(ActorMarker *marker);
void camera_setType(s32 type);
s32 codeA5BC0_getPositionAndSelectorOrRadius(NodeProp *node, s32 at[3]);
void func_8025A2D8(void);
int func_8025AEEC(void);
void func_8025A2FC(s32 volume, s32 step);
bool func_8028FBD4(f32 at[3]);
void func_802BB3C4(s32 arg0);
void func_802BC434(f32 arg0[3], f32 arg1[3], f32 arg2[3]);
bool func_802E4A08(void);
void func_802EFC28(ParticleEmitter *this,
                   ParticleSettingsScaleAndLifetimeDrawModeEmitCount *settings);
u32 func_80307E1C(void);
u32 func_80307EA8(s32 arg0, s32 arg1[3], s32 *arg2, s32 *arg3);
NodeProp *func_803080C8(s32 id);
bool func_8030ED70(enum sfx_e id);
int func_803110F8(s32 text, s32 arg1, s32 arg2, s32 arg3,
                  void (*after)(ActorMarker *, enum asset_e, s32));
s32 gameSelect_getGameNumber(void);
s32 jiggyscore_total(void);
void ncDynamicCamera_setState(s32 state);
bool nodeprop_findPositionFromActorId(enum actor_e id, s32 at[3]);
void particleEmitter_manualFree(ParticleEmitter *this);
s32 player_getExitId(void);
void func_80361D7C(vector(AnSeqElement) **arg0, f32 arg1, ActorMarker *arg2, s32 arg3, u32 arg4);
void func_802BB360(s32 arg0, f32 arg1);
void func_802BB378(s32 arg0, f32 arg1, f32 arg2);
void func_802BB3AC(s32 arg0, f32 arg1);
void func_80326244(Actor *this);
f32 mlNormalizeAngle(f32 angle);
f32 ml_max_f(f32 arg0, f32 arg1);
bool ml_isZero_vec3f(f32 vec[3]);
void ml_vec3f_to_vec3w(s32 dst[3], f32 src[3]);
#endif
