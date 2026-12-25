#ifndef GAME_FRAMEEFFECTPOOL_H
#define GAME_FRAMEEFFECTPOOL_H

#include "rw/rpworld.h"
#include "layout_check.h"

/* Keeps effects on frames of a clump (see Game/FrameEffectPool.cpp). The original name is unknown
 * and the method names are inferred. Its Singleton accessor (USA (GUPE8P) 0x8016F990, in code that
 * is not recovered yet) constructs the only object, a function-local static in four bytes of .sbss,
 * and returns its address; its callers call the members below on that address. No member reads or
 * writes the object: the effects are in this file's array. Whether the class has data members is
 * unknown. */
class UnkFrameEffectPool_803284B4 {
  public:
    /* Clears the matrix pointer of every array entry. */
    UnkFrameEffectPool_803284B4();
    /* Both only call StopEffects; what distinguishes them is unknown. */
    void fn_80328494();
    void fn_80328474();
    /* For every array entry: when its effect still locks, sets the effect's stop-requested flag
     * (twice: see the definition), clears its matrix, translation and rotation sources and
     * clears its active flag; then resets the entry's effect and, when the entry has a matrix,
     * deletes it and sets the entry's matrix pointer to null. Only the matrix copies that the
     * array still records are deleted (see AttachEffects). */
    void StopEffects();
    /* For each child frame of the clump's frame whose id (RpHAnimFrameGetID) is one of the three
     * ids of the file's table: asks for that id's effect at a new copy of the frame's world matrix
     * and, when the array has an entry whose effect no longer locks, records the effect, the
     * frame's matrix and the copy in the first such entry. The entry's previous matrix pointer is
     * overwritten without being deleted. When all 0x80 entries are in use, nothing is recorded: the
     * result of the insertion (AddEffect, called at USA (GUPE8P) 0x8032824C) is not used, so
     * StopEffects can neither stop that effect nor delete the new copy. Returns the number of
     * effects it asked for, which is counted in both cases. */
    int AttachEffects(RpClump *clump);
    /* For every array entry whose effect still locks and that has both matrices: copies the
     * frame's current world matrix into the entry's own matrix. */
    void UpdateMatrices();
};
/* The size MWCC gives the members declared above (no data members). It is not the size of the
 * original class, which is unknown. */
CHECK_SIZEOF(UnkFrameEffectPool_803284B4, 0x1);

/* Stage-table callbacks (see UnkObject_800B74B4.h; names and return type inferred). The five
 * records are "PrisonIsland" (callbacks at 0x804C4D44 in USA (GUPE8P)), "Space" (0x804C5064),
 * "ARKPast2" (0x804C50B4), "DoomsBase1" (0x804C5154) and "EggmansBase" (0x804C51A4). Each record
 * holds four callbacks (m_initialize, m_resume, m_startOver and m_finish) from the highest address
 * to the lowest; each returns true. Nothing ties these functions to the class above except their
 * addresses; they may belong to separate stage files. */
/* PrisonIsland */
bool OnPrisonIslandStageFinish();
bool OnPrisonIslandStageStartOver();
bool OnPrisonIslandStageResume();
bool OnPrisonIslandStageInitialize();
/* ARKPast2 */
bool OnARKPast2StageFinish();
bool OnARKPast2StageStartOver();
bool OnARKPast2StageResume();
bool OnARKPast2StageInitialize();
/* Space */
bool OnSpaceStageFinish();
bool OnSpaceStageStartOver();
bool OnSpaceStageResume();
bool OnSpaceStageInitialize();
/* DoomsBase1 */
bool OnDoomsBase1StageFinish();
bool OnDoomsBase1StageStartOver();
bool OnDoomsBase1StageResume();
bool OnDoomsBase1StageInitialize();
/* EggmansBase */
bool OnEggmansBaseStageFinish();
bool OnEggmansBaseStageStartOver();
bool OnEggmansBaseStageResume();
bool OnEggmansBaseStageInitialize();

#endif
