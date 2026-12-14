#ifndef GAME_TONEFILEASYNCMANAGER_H
#define GAME_TONEFILEASYNCMANAGER_H

#include "Game/Singleton.h"
#include "layout_check.h"
#include <vector>

class Task;
class UnkFile_8004CFB0;

/* Tracks active TOneFileAsync<T> tasks (all six RTTI-evidenced instantiations derive solely from
 * Task) in a vector and registers/unregisters with UnkManager_80014B90 ("TOneFileAsyncManager")
 * when the list becomes non-empty or empty (class name from the string passed to fn_8025D1C4;
 * member names inferred). */
class TOneFileAsyncManager {
  public:
    /* Reserves 0x80 slots in m_list and clears it. */
    TOneFileAsyncManager();

    /* 0x0 */ std::vector<void *> m_list;
};
CHECK_SIZEOF(TOneFileAsyncManager, 0xC);

typedef Sonicteam::System::Singleton<TOneFileAsyncManager,
                                     Sonicteam::System::CreateStatic<TOneFileAsyncManager> >
    TOneFileAsyncManagerSingleton;

/* A copy of the unclamped frame time, stored by GameSystem's fn_801E1EB8; lives in
 * TOneFileAsyncManager's .sbss (USA (GUPE8P) 0x805EE1A8; placeholder name). */
extern float lbl_805EE1A8;

extern "C" {
/* Removes item from manager's list; unregisters with UnkManager_80014B90 (created on demand) if
 * the list becomes empty. Returns true if item was found and removed (behaviour inferred from its
 * body). manager must be non-null; item is only compared, never dereferenced. */
bool fn_8004D3FC(TOneFileAsyncManager *manager, Task *item);
/* Adds item to manager's list if not already present; registers with UnkManager_80014B90 (created
 * on demand) if the list was empty. Returns true if item was added (behaviour inferred from its
 * body). manager must be non-null; item is only compared and stored, never dereferenced. archive
 * and index (types and names inferred from the six TOneFileAsync<T> call sites, which pass the
 * same words they pass to fn_8004CA28) are unused in the body in all three regions. */
bool fn_8004D52C(TOneFileAsyncManager *manager, Task *item, UnkFile_8004CFB0 *archive, int index);
}

#endif
