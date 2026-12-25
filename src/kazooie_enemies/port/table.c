// Every enemy, with the function and flags Kazooie makes it with. Written by
// tools/table.py from the decompilation's spawnableActorList_add calls (CC0).
#include "shim.h"
#include "actor.h"

extern ActorInfo gChBat;
extern ActorInfo chBeeSwarm;
extern ActorInfo gChLargeCrocodile;
extern ActorInfo chBoomBoxSlow;
extern ActorInfo chBoomBoxFast;
extern ActorInfo chChumpFish;
extern ActorInfo gChClam;
extern ActorInfo D_80372810;
extern ActorInfo chClucker;
extern ActorInfo D_80366340;
Actor *func_802C8A54(s32 position[3], s32 yaw, ActorInfo *info, u32 flags);
extern ActorInfo D_80366364;
Actor *func_802C8AA8(s32 position[3], s32 yaw, ActorInfo *info, u32 flags);
extern ActorInfo D_80366388;
Actor *func_802C8AF8(s32 position[3], s32 yaw, ActorInfo *info, u32 flags);
extern ActorInfo D_803663AC;
Actor *func_802C8B4C(s32 position[3], s32 yaw, ActorInfo *info, u32 flags);
extern ActorInfo D_803663D0;
Actor *func_802C8BA8(s32 position[3], s32 yaw, ActorInfo *info, u32 flags);
extern ActorInfo D_803663F4;
Actor *func_802C8C04(s32 position[3], s32 yaw, ActorInfo *info, u32 flags);
extern ActorInfo D_80367AD4;
Actor *func_802D75B4(s32 position[3], s32 yaw, ActorInfo *info, u32 flags);
extern ActorInfo chBuzzbomb;
extern ActorInfo chSnippet;
extern ActorInfo chBlackSnippet;
extern ActorInfo chMutieSnippet;
extern ActorInfo gChFlibbit;
extern ActorInfo chFlotsam;
extern ActorInfo chTeeHee;
extern ActorInfo chPurpleTeeHee;
extern ActorInfo chGrabba;
extern ActorInfo D_80372FC0;
extern ActorInfo D_80372FE4;
extern ActorInfo chGrilleChompa;
extern ActorInfo chGrimlet;
extern ActorInfo chgrublinInfo;
extern ActorInfo chGrublinHood;
extern ActorInfo chGruntlingRed;
extern ActorInfo chGruntlingBlue;
extern ActorInfo chGruntlingBlack;
extern ActorInfo D_80391318;
extern ActorInfo chIcecubeA;
extern ActorInfo chIcecubeB;
extern ActorInfo chLockupSlow;
extern ActorInfo chLockupMedium;
extern ActorInfo chLockupFast;
extern ActorInfo chMotzhand;
extern ActorInfo chMumMum;
extern ActorInfo chNapper;
extern ActorInfo chPortraitChompa;
extern ActorInfo chScarabBeetle;
extern ActorInfo chSeamanGrublin;
extern ActorInfo chShrapnelDescription;
extern ActorInfo chSkeleton;
extern ActorInfo chSlappa;
extern ActorInfo gChSnacker;
extern ActorInfo chSnarebear;
extern ActorInfo chSnowball;
extern ActorInfo chSnowman;
extern ActorInfo chSnowmanHat;
extern ActorInfo chTermite;
extern ActorInfo gChVegetablesTopperA;
extern ActorInfo gChVegetablesTopperB;
extern ActorInfo gChVegetablesBawlA;
extern ActorInfo gChVegetablesBawlB;
extern ActorInfo gChVegetablesCollywobbleA;
extern ActorInfo gChVegetablesCollywobbleB;
extern ActorInfo chWhipcrack;
extern ActorInfo gChYellowFlibbit;

static const KzRow s_rows[] = {
    {&gChBat, actor_new, "bat",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_21 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chBeeSwarm, actor_new, "beeswarm",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_17},
    {&gChLargeCrocodile, actor_new, "bigalligator",
     ACTOR_FLAG_UNKNOWN_10 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_7},
    {&chBoomBoxSlow, actor_new, "boombox",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chBoomBoxFast, actor_new, "boombox",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chChumpFish, actor_new, "chumpfish",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_25},
    {&gChClam, actor_new, "clam",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_25},
    {&D_80372810, actor_new, "clankerwhipcrack",
     ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_23},
    {&chClucker, actor_new, "clucker",
     ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_23 |
         ACTOR_FLAG_UNKNOWN_25},
    {&D_80366340, func_802C8A54, "code_41460",
     ACTOR_FLAG_UNKNOWN_2},
    {&D_80366364, func_802C8AA8, "code_41460",
     ACTOR_FLAG_UNKNOWN_2},
    {&D_80366388, func_802C8AF8, "code_41460",
     ACTOR_FLAG_UNKNOWN_2},
    {&D_803663AC, func_802C8B4C, "code_41460",
     ACTOR_FLAG_UNKNOWN_2},
    {&D_803663D0, func_802C8BA8, "code_41460",
     ACTOR_FLAG_UNKNOWN_2},
    {&D_803663F4, func_802C8C04, "code_41460",
     ACTOR_FLAG_UNKNOWN_2},
    {&D_80367AD4, func_802D75B4, "code_50490",
     ACTOR_FLAG_UNKNOWN_2},
    {&chBuzzbomb, actor_new, "code_45310",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chSnippet, actor_new, "crab",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_24 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chBlackSnippet, actor_new, "crab",
     ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_24 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chMutieSnippet, actor_new, "crab",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_12 |
         ACTOR_FLAG_UNKNOWN_24 |
         ACTOR_FLAG_UNKNOWN_25},
    {&gChFlibbit, actor_new, "flibbit",
     ACTOR_FLAG_UNKNOWN_25 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_0},
    {&chFlotsam, actor_new, "flotsam",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chTeeHee, actor_new, "ghost",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_12 |
         ACTOR_FLAG_UNKNOWN_17},
    {&chPurpleTeeHee, actor_new, "ghost",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_12 |
         ACTOR_FLAG_UNKNOWN_17 |
         ACTOR_FLAG_UNKNOWN_19},
    {&chGrabba, actor_new, "grabba",
     ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_6},
    {&D_80372FC0, actor_new, "gravestone",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_25},
    {&D_80372FE4, actor_new, "gravestone",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_10 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chGrilleChompa, actor_new, "grillechompa",
     ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_23 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chGrimlet, actor_new, "grimlet",
     ACTOR_FLAG_UNKNOWN_1 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_11},
    {&chgrublinInfo, actor_new, "grublin",
     ACTOR_FLAG_UNKNOWN_25 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_0},
    {&chGrublinHood, actor_new, "grublinhood",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chGruntlingRed, actor_new, "gruntling",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chGruntlingBlue, actor_new, "gruntling",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chGruntlingBlack, actor_new, "gruntling",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_25},
    {&D_80391318, actor_new, "histup",
     ACTOR_FLAG_UNKNOWN_1 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_9 |
         ACTOR_FLAG_UNKNOWN_10},
    {&chIcecubeA, actor_new, "icecube",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_17 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chIcecubeB, actor_new, "icecube",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_17 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chLockupSlow, actor_new, "lockup",
     ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_8},
    {&chLockupMedium, actor_new, "lockup",
     ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_8},
    {&chLockupFast, actor_new, "lockup",
     ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_8},
    {&chMotzhand, actor_new, "motzhand",
     ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_17},
    {&chMumMum, actor_new, "mummum",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_24 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chNapper, actor_new, "napper",
     ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_12},
    {&chPortraitChompa, actor_new, "portraitchompa",
     ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_23 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chScarabBeetle, actor_new, "scarabbeetle",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chSeamanGrublin, actor_new, "seamangrublin",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chShrapnelDescription, actor_new, "shrapnel",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chSkeleton, actor_new, "skeleton",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_24 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chSlappa, actor_new, "slappa",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_16},
    {&gChSnacker, actor_new, "snacker",
     ACTOR_FLAG_UNKNOWN_2 |
         ACTOR_FLAG_UNKNOWN_16},
    {&chSnarebear, actor_new, "snarebear",
     ACTOR_FLAG_UNKNOWN_3},
    {&chSnowball, actor_new, "snowball",
     ACTOR_FLAG_UNKNOWN_2 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_20},
    {&chSnowman, actor_new, "snowman",
     ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_6 |
         ACTOR_FLAG_UNKNOWN_10 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chSnowmanHat, actor_new, "snowmanhat",
     ACTOR_FLAG_UNKNOWN_2},
    {&chTermite, actor_new, "termite",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_25},
    {&gChVegetablesTopperA, actor_new, "vegetables",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_25},
    {&gChVegetablesTopperB, actor_new, "vegetables",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_25},
    {&gChVegetablesBawlA, actor_new, "vegetables",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_25},
    {&gChVegetablesBawlB, actor_new, "vegetables",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_25},
    {&gChVegetablesCollywobbleA, actor_new, "vegetables",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_21 |
         ACTOR_FLAG_UNKNOWN_25},
    {&gChVegetablesCollywobbleB, actor_new, "vegetables",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_21 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chWhipcrack, actor_new, "whipcrack",
     ACTOR_FLAG_UNKNOWN_3 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_23 |
         ACTOR_FLAG_UNKNOWN_25},
    {&gChYellowFlibbit, actor_new, "yellowflibbit",
     ACTOR_FLAG_UNKNOWN_25 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_11 |
         ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_0},
};

const KzTable kz_tables[] = {{s_rows, ARRLEN(s_rows)}, {NULL, 0}};
