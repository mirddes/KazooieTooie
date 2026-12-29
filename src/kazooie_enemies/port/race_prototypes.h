#ifndef KAZOOIE_ENEMIES_RACE_PROTOTYPES_H
#define KAZOOIE_ENEMIES_RACE_PROTOTYPES_H
// What the code of Freezeezy Peak's race (../decomp/race) needs besides prototypes.h.
void maSlalom_init(void);
void maSlalom_update(void);
void maSlalom_start(void);
void maSlalom_placeFlag(bool right, s32 number, f32 at[3]);
void maSlalom_linkActiveFlag(ActorMarker *marker);
void maSlalom_linkDummyFlag(ActorMarker *marker);
void maSlalom_linkBoggy(ActorMarker *marker);
void maSlalom_unlinkBoggy(void);
void maSlalom_setPlayerGate(s32 gate_num);
void maSlalom_setBoggyGate(s32 gate_num);
f32 maSlalom_compareBoggyToPlayer(f32 boggy_position[3]);
bool maSlalom_isActive(void);
bool maSlolam_WithinRadiusOfBoggy(f32 position[3], s32 radius);
void func_8038A09C(f32 arg0[3]);
void func_8038A0E4(s32 arg0, ActorMarker *marker);
void func_8038A150(s32 arg0, ActorMarker *marker);
bool func_8038A1A0(ActorMarker *marker);

void func_8028FC8C(f32 at[3]);
bool func_8028F68C(s32 interrupt, ActorMarker *marker);
bool func_8028F66C(s32 interrupt);
void func_8028F8F8(s32 area, bool on);
void func_8025AEA0(enum comusic_e track, s32 microseconds_per_beat);
void code_7060_setVoidOutLocation(s32 map, s32 exit);
void player_setIdealRotation(f32 angles[3]);
Actor *func_80328230(enum actor_e id, f32 at[3], f32 rotation[3]);
NodeProp *cubeList_findNodePropByActorIdAndPosition_s32(enum actor_e id, s32 at[3]);
u32 nodeProp_getYaw(NodeProp *node);
s32 nodeprop_getScale(NodeProp *node);
void mlMtxIdent(void);
void mlMtxGet(MtxF *dst);
void mlMtxRotPitch(f32 angle);
void mlMtxRotYaw(f32 angle);
void mlMtx_apply_vec3f(f32 dst[3], f32 src[3]);
void func_8030DB04(u8 source, s32 rate, f32 at[3], f32 near, f32 far);
void func_8030E0FC(u8 source, f32 lowest, f32 highest, f32 step);
#endif
