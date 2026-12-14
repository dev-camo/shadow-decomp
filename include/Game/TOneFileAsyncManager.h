#ifndef GAME_TONEFILEASYNCMANAGER_H
#define GAME_TONEFILEASYNCMANAGER_H

#include "layout_check.h"
#include <vector>

class TOneFileAsync;

/* Tracks active TOneFileAsync tasks in a vector and registers/unregisters with
 * UnkManager_80014B90 ("TOneFileAsyncManager") when the list becomes non-empty or empty
 * (class name from the string passed to fn_8025D1C4; member names inferred). */
class TOneFileAsyncManager {
  public:
    /* 0x0 */ std::vector<void *> m_list;
};
CHECK_SIZEOF(TOneFileAsyncManager, 0xC);

extern "C" {
/* Removes item from manager's list; unregisters with UnkManager_80014B90 if the list becomes
 * empty. Returns true if item was found and removed (behaviour inferred from its body). */
bool fn_8004D3FC(TOneFileAsyncManager *manager, TOneFileAsync *item);
/* Adds item to manager's list if not already present; registers with UnkManager_80014B90 if the
 * list was empty. Returns true if item was added (behaviour inferred from its body). */
bool fn_8004D52C(TOneFileAsyncManager *manager, TOneFileAsync *item);
}

#endif
