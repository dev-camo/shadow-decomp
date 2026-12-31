#ifndef GAME_STAGE_TFOGSET_H
#define GAME_STAGE_TFOGSET_H

#include "Game/System/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* TFogSet (class name from RTTI, with Task as its only base) moves the camera's clip planes and the
 * fog gradually towards those of the fog records (FogData) that apply. Method and member names,
 * except Update, are inferred. */
class TFogSet : public Task {
  public:
    /* Requests the stage's fog file, sets the camera's near and far planes to 1 and 30000 and turns
     * the fog off (LandManager::m_fogEnabled). Its only caller, stageInitialize, passes 0 as
     * blockManageIndex. */
    TFogSet(Task *parent, int blockManageIndex);
    /* Unloads the fog file and clears the fog (ClearFog). */
    virtual ~TFogSet();
    /* Does nothing until the fog file is loaded and while FogData::m_isSuspended is set. Otherwise
     * it averages the camera's near and far planes with those of the records that GetActiveRecords
     * marks, and moves the camera's planes 2% of the way to the averages; a near plane below 1
     * becomes 1. When some of these records have linear fog, it moves the camera's fog distance and
     * the fog colour in the same way towards their averages with fogPlane and the colours of those
     * records, turns linear fog on (LandManager::m_fogEnabled) and stores the colour in
     * g_gameState.backgroundColor. When none has, it turns the fog off. The planes stay as they are
     * when no record is marked. dt is not used. */
    virtual void Update(float dt);

    /* Sets active[i] to 1 for each fog record i whose blockMask has the bit of a block that
     * contains the position of the block manager in slot m_blockManageIndex
     * (TBlockManage::IsInside), and to 0 for the others. Only the first 128 blocks can mark a
     * record. With a null block manager the original leaves active unset (USA (GUPE8P) 0x8016A3D0).
     * Portable builds clear it. active must point to FogData::RECORD_MAX writable bytes. */
    void GetActiveRecords(u8 *active);
    /* Turns the fog off (LandManager::m_fogEnabled) and makes g_gameState.backgroundColor black. */
    void ClearFog();

    static const char *s_name;

    /* The slot of the block manager in TBlockManage::s_instances. */
    /* 0x28 */ int m_blockManageIndex;
    /* Set by the constructor. The first Update with a loaded fog file clears it and starts from the
     * near plane 1, the far plane 30000 and the fog distance 1 instead of the camera's values. */
    /* 0x2C */ bool m_isFirstUpdate;

  private:
    /* Reconstruction safeguard: Task's constructor makes a task without a parent its own m_prev
     * and appends any other task to its parent's children; a member-wise copy would keep the
     * original's links. */
    TFogSet(const TFogSet &);
    TFogSet &operator=(const TFogSet &);
};
CHECK_SIZEOF(TFogSet, 0x30);

#endif
