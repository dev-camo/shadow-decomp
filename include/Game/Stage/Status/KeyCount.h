#ifndef GAME_STAGE_STATUS_KEYCOUNT_H
#define GAME_STAGE_STATUS_KEYCOUNT_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The keys of the stage that have been found (names inferred, see StageStatus.h). The list of them
 * is in SecretKey.cpp. */
class KeyCount {
  public:
    /* The value of g_gameState.clock.stageFrameCount when a key was last added. */
    u32 GetChangeFrame() const;
    /* The number of keys (SecretKey::GetKeyCount), but 0 in a stage with a boss. */
    u32 Get() const;
    void MarkChanged();
    /* Marks a change, and in a stage with a boss also goes back to the saved keys
     * (SecretKey::LoadKeys). */
    void Reset();

    /* 0x0 */ u32 m_changeFrame;
};
CHECK_SIZEOF(KeyCount, 0x4);

#endif
