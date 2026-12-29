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
extern ActorInfo chBigbutt;
extern ActorInfo chSmallBull;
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
    {&chBigbutt, actor_new, "bigbutt",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_1 |
         ACTOR_FLAG_UNKNOWN_8 |
         ACTOR_FLAG_UNKNOWN_16 |
         ACTOR_FLAG_UNKNOWN_25},
    {&chSmallBull, actor_new, "bigbutt",
     ACTOR_FLAG_UNKNOWN_0 |
         ACTOR_FLAG_UNKNOWN_1 |
         ACTOR_FLAG_UNKNOWN_8},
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

// The actors of the cutscenes, from cutscenes/cutscenesspawnqueue.c and
// core2/spawnableactors.c. All follow the paths of their layout.
extern ActorInfo D_8038DC90;
extern ActorInfo D_8038DCFC;
extern ActorInfo D_8038DCD8;
extern ActorInfo D_8038DCB4;
extern ActorInfo D_8038DD20;
extern ActorInfo D_8038DD44;
extern ActorInfo D_8038DD68;
extern ActorInfo D_8038DD8C;
extern ActorInfo D_8038DDB0;
extern ActorInfo D_8038DDD4;
extern ActorInfo D_8038DDF8;
extern ActorInfo D_8038DE1C;
extern ActorInfo D_8038DE40;
extern ActorInfo D_8038DE64;
extern ActorInfo D_8038DE88;
extern ActorInfo D_8038DEAC;
extern ActorInfo D_8038DED0;
extern ActorInfo D_8038DEF4;
extern ActorInfo D_8038DF18;
extern ActorInfo D_8038DF3C;
extern ActorInfo D_8038DF60;
extern ActorInfo D_8038DF84;
extern ActorInfo D_8038DFA8;
extern ActorInfo D_8038DFCC;
extern ActorInfo D_8038DFF0;
extern ActorInfo D_8038E014;
extern ActorInfo D_8038E038;
extern ActorInfo D_8038E05C;
extern ActorInfo D_8038E080;
extern ActorInfo D_8038E0A4;
extern ActorInfo D_8038E0C8;
extern ActorInfo D_8038E0EC;
extern ActorInfo D_8038E110;
extern ActorInfo D_8038E134;
extern ActorInfo D_8038E158;
extern ActorInfo D_8038E17C;
extern ActorInfo D_8038E1A0;
extern ActorInfo D_8038E1C4;
extern ActorInfo D_8038E1E8;
extern ActorInfo D_8038E20C;
extern ActorInfo D_8038E230;
extern ActorInfo D_8038E254;
extern ActorInfo D_8038E278;
extern ActorInfo D_8038E29C;
extern ActorInfo D_8038E2C0;
extern ActorInfo D_8038E2E4;
extern ActorInfo D_8038E308;
extern ActorInfo D_8038E32C;
extern ActorInfo D_8038E350;
extern ActorInfo D_8038E374;
extern ActorInfo D_8038E398;
extern ActorInfo D_8038E3BC;
extern ActorInfo D_8038E3E0;
extern ActorInfo D_8038E404;
extern ActorInfo D_8038E428;
extern ActorInfo D_8038E44C;
extern ActorInfo D_8038E470;
extern ActorInfo D_8038E494;
extern ActorInfo D_8038E4B8;
extern ActorInfo D_8038E4DC;
extern ActorInfo D_8038E500;
extern ActorInfo D_8038E524;
extern ActorInfo D_8038E548;
extern ActorInfo D_8038E56C;
extern ActorInfo D_8038E590;
extern ActorInfo D_8038E5B4;
extern ActorInfo D_8038E5D8;
extern ActorInfo D_8038E5FC;
extern ActorInfo D_8038E620;
extern ActorInfo D_8038E644;
extern ActorInfo D_8038E668;
extern ActorInfo D_8038E68C;
extern ActorInfo D_8038E6B0;
extern ActorInfo D_8038E6D4;
extern ActorInfo D_80366CD0;
extern ActorInfo D_8038E718;
extern ActorInfo D_8038E7A0;
extern ActorInfo D_8038E8A8;
extern ActorInfo D_80367160;
extern ActorInfo D_80367184;
extern ActorInfo D_803732E0;
extern ActorInfo chFireSparkle;
extern ActorInfo chFishbowl;
extern ActorInfo chCuckooClock;
extern ActorInfo D_80368504;
extern ActorInfo D_80368528;
extern ActorInfo D_8036854C;
extern ActorInfo D_80368570;
extern ActorInfo chBanjoCurtains;
extern ActorInfo chBanjoHouseDoor;
extern ActorInfo kz_conductor;
static const KzRow s_cutscene_rows[] = {
    {&D_8038DC90, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6},
    {&D_8038DCFC, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_8},
    {&D_8038DCD8, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_13},
    {&D_8038DCB4, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_13},
    {&D_8038DD20, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_8},
    {&D_8038DD44, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3},
    {&D_8038DD68, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_6},
    {&D_8038DD8C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DDB0, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DDD4, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DDF8, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DE1C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DE40, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DE64, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DE88, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DEAC, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DED0, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038DEF4, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DF18, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DF3C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DF60, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_13},
    {&D_8038DF84, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DFA8, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_8},
    {&D_8038DFCC, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038DFF0, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_8 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E014, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_8},
    {&D_8038E038, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3},
    {&D_8038E05C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3},
    {&D_8038E080, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3},
    {&D_8038E0A4, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E0C8, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E0EC, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_8 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E110, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_12 | ACTOR_FLAG_UNKNOWN_13},
    {&D_8038E134, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_8},
    {&D_8038E158, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6},
    {&D_8038E17C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_12},
    {&D_8038E1A0, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_8},
    {&D_8038E1C4, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3},
    {&D_8038E1E8, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E20C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E230, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6},
    {&D_8038E254, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3},
    {&D_8038E278, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E29C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_8},
    {&D_8038E2C0, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E2E4, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E308, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E32C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E350, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E374, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_8},
    {&D_8038E398, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_12},
    {&D_8038E3BC, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_8},
    {&D_8038E3E0, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_8},
    {&D_8038E404, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6},
    {&D_8038E428, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_12},
    {&D_8038E44C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6},
    {&D_8038E470, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_12 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E494, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_8},
    {&D_8038E4B8, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6},
    {&D_8038E4DC, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_6},
    {&D_8038E500, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E524, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_8},
    {&D_8038E548, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_12 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E56C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E590, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_8 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E5B4, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E5D8, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E5FC, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E620, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E644, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E668, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E68C, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E6B0, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E6D4, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_80366CD0, actor_new, "cutscene_kinds",
     ACTOR_FLAG_NONE},
    {&D_8038E718, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_1},
    {&D_8038E7A0, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_9 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_15},
    {&D_8038E8A8, actor_new, "cutscene_kinds",
     ACTOR_FLAG_UNKNOWN_1},
    {&D_80367160, actor_new, "cutscene_camera",
     ACTOR_FLAG_NONE},
    {&D_80367184, actor_new, "cutscene_camera",
     ACTOR_FLAG_NONE},
    {&D_803732E0, actor_new, "effect_spot",
     ACTOR_FLAG_NONE},
    {&chFireSparkle, actor_new, "cutscene_actor",
     ACTOR_FLAG_UNKNOWN_17},
    {&chFishbowl, actor_new, "cutscene_actor",
     ACTOR_FLAG_UNKNOWN_7 | ACTOR_FLAG_UNKNOWN_8},
    {&chCuckooClock, actor_new, "cutscene_actor",
     ACTOR_FLAG_NONE},
    {&D_80368504, actor_new, "cutscene_actor",
     ACTOR_FLAG_NONE},
    {&D_80368528, actor_new, "cutscene_actor",
     ACTOR_FLAG_NONE},
    {&D_8036854C, actor_new, "cutscene_actor",
     ACTOR_FLAG_NONE},
    {&D_80368570, actor_new, "cutscene_actor",
     ACTOR_FLAG_NONE},
    {&chBanjoCurtains, actor_new, "cutscene_actor",
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_6 | ACTOR_FLAG_UNKNOWN_7},
    {&chBanjoHouseDoor, actor_new, "cutscene_actor",
     ACTOR_FLAG_NONE},
    {&kz_conductor, actor_new, "cutscene_conductor",
     ACTOR_FLAG_UNKNOWN_6},
};

// Bottles and the rest of Spiral Mountain, from the lists in core2/spawnqueue.c and SM/smspawnqueue.c.
extern ActorInfo gChMole;
extern ActorInfo chMolehill;
extern ActorInfo gChBottles;
extern ActorInfo gChAttackTutorial;
extern ActorInfo gChJumpTutorial;
extern ActorInfo lairBottlesDialog;
extern ActorInfo D_80373DC0; // the sign
extern ActorInfo gQuarrie;
extern ActorInfo gCodeBF0;
extern ActorInfo gRockTrappingGrunty;
static const KzRow s_teacher_rows[] = {
    {&gChMole, actor_new, "bottles", ACTOR_FLAG_UNKNOWN_7 | ACTOR_FLAG_UNKNOWN_8},
    {&chMolehill, actor_new, "bottles", ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_6},
    {&gChBottles, actor_new, "bottles", ACTOR_FLAG_UNKNOWN_8},
    {&gChAttackTutorial, actor_new, "bottles", ACTOR_FLAG_NONE},
    {&gChJumpTutorial, actor_new, "bottles", ACTOR_FLAG_NONE},
    {&lairBottlesDialog, actor_new, "bottles", ACTOR_FLAG_NONE},
    {&D_80373DC0, actor_new, "bottles", ACTOR_FLAG_UNKNOWN_19},
    {&gQuarrie, actor_new, "quarries",
     ACTOR_FLAG_UNKNOWN_7 | ACTOR_FLAG_UNKNOWN_8 | ACTOR_FLAG_UNKNOWN_25},
    {&gCodeBF0, actor_new, "quarries", ACTOR_FLAG_UNKNOWN_7},
    {&gRockTrappingGrunty, actor_new, "quarries", ACTOR_FLAG_UNKNOWN_10},
};

const KzTable kz_tables[] = {{s_rows, ARRLEN(s_rows)},
                             {s_cutscene_rows, ARRLEN(s_cutscene_rows)},
                             {s_teacher_rows, ARRLEN(s_teacher_rows)},
                             {kz_sawblade_rows, KZ_SAWBLADES},
                             {kz_eyrie_rows, KZ_EYRIES},
                             {kz_race_rows, KZ_RACE_KINDS},
                             {kz_vile_rows, KZ_VILE_ROWS},
                             {NULL, 0}};
