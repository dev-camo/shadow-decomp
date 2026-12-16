#ifndef GAME_ADVFOLDER_H
#define GAME_ADVFOLDER_H

#include "Game/Task.h"
#include "layout_check.h"

namespace AdvReal {

/* AdvReal::AdvFolder (class name from RTTI and m_name): the task that runs the advertise-mode
 * phases through UnkObject_802B7534. Advertise creates it. */
class AdvFolder : public Task {
  public:
    /* Prepares the shared advertise resources, requests the first phase for the current stage
     * sequence mode and starts a fade (fn_80173834(0.0f, 1)). */
    AdvFolder(Task *parent);
    virtual ~AdvFolder();
    /* Updates the current phase and runs its second slot; when the first slot returns false,
     * ends advertise mode through fn_801D2FD4. dt is unused. */
    virtual void Update(float dt);

  private:
    /* Releases the shared advertise resources (the CSD project cache, UnkObject_802BF214,
     * UnkHolder_802C8390 and the digit font). */
    void fn_802B61B8();
    /* Prepares the shared advertise resources, then requests the phase for the stage sequence
     * mode: 9 (MemoryCheck) for -1, 6 (SelectMode) for 0, 3 (StoryLibrary) for 1, 7
     * (BattleMode) for 3 and 4, 4 (StoryLibrary) for 7, otherwise 1 (Title). */
    void fn_802B62AC();
};
CHECK_SIZEOF(AdvFolder, 0x28);

} // namespace AdvReal

#endif
