#ifndef GAME_ADVFOLDER_H
#define GAME_ADVFOLDER_H

#include "Game/Task.h"
#include "layout_check.h"

namespace AdvReal {

/* AdvReal::AdvFolder (class name from RTTI and m_name): the task that runs the advertise-mode
 * phases through UnkObject_802B7534. Advertise creates it. */
class AdvFolder : public Task {
  public:
    /* Prepares the shared advertise resources, requests the first advertise mode for the current
     * stage sequence mode and starts a fade (fn_80173834(0.0f, 1)). */
    AdvFolder(Task *parent);
    virtual ~AdvFolder();
    /* Updates the current phase and runs its second slot; when the first slot returns false,
     * ends advertise mode through fn_801D2FD4. dt is unused. */
    virtual void Update(float dt);

  private:
    /* Releases the shared advertise resources (the CSD project cache, UnkObject_802BF214,
     * UnkHolder_802C8390 and the digit font; name inferred). */
    void Finalize();
    /* Prepares the shared advertise resources, then requests the advertise mode that follows the
     * stage sequence mode (name inferred). */
    void Initialize();
};
CHECK_SIZEOF(AdvFolder, 0x28);

} // namespace AdvReal

#endif
