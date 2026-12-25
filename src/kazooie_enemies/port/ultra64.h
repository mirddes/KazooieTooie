#ifndef KAZOOIE_ENEMIES_ULTRA64_H
#define KAZOOIE_ENEMIES_ULTRA64_H
// The few types of the N64's own headers that Kazooie's code needs, for a PC.
// Written for this port: nothing here comes from the N64's SDK.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;
typedef int8_t s8;
typedef uint16_t u16;
typedef int16_t s16;
typedef uint32_t u32;
typedef int32_t s32;
typedef uint64_t u64;
typedef int64_t s64;
typedef float f32;
typedef double f64;

typedef struct { u32 w0, w1; } Gfx;
typedef struct { s32 m[4][4]; } Mtx;
typedef struct {
    struct {
        s16 ob[3];
        u16 flag;
        s16 tc[2];
        u8 cn[4];
    } v;
} Vtx;
typedef struct { s16 vscale[4]; s16 vtrans[4]; } Vp;
typedef struct { u8 pad[64]; } OSThread, OSMesgQueue, OSContPad, OSContStatus,
    OSPfs, OSTimer, OSIoMesg, OSTask, OSViMode, LookAt, Lights1, ALSeqPlayer, ALHeap,
    ALBank, ALSeqFile, ALCSPlayer, ALCSeq, ALSound, ALGlobals, ALSynConfig,
    N_ALCSPlayer, ALSeqpConfig, Acmd;
typedef void* OSMesg;
typedef u32 OSId;
typedef s32 OSPri;
typedef u64 OSTime;

#define _SHIFTL(v, s, w) ((u32)(((u32)(v) & ((0x01 << (w)) - 1)) << (s)))
#define _SHIFTR(v, s, w) ((u32)(((u32)(v) >> (s)) & ((0x01 << (w)) - 1)))
// Kazooie's code also uses NULL as a plain zero.
#undef NULL
#define NULL 0
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#define ARRLEN(x) ((s32)(sizeof(x) / sizeof(x[0])))
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#endif
