/* TOneFileAsyncManager (USA 0x8004D3FC..0x8004DEDC). The archive loader instantiates the
 * vector destructor and its helpers immediately before this file when it creates the manager. */
#include "Game/TOneFileAsyncManager.h"
#include "Game/Task.h"
#include "Game/UnkManager_80014B90.h"
#ifndef VERSION_GUPE8P
#include "Game/fn_80050BA0.h"
#endif

/* All three releases set and clear this flag around list operations. None reads it.
 * The name is inferred. */
static bool s_busy;

TOneFileAsyncManager::TOneFileAsyncManager() {
    m_list.reserve(0x80);
    m_list.clear();
}

bool TOneFileAsyncManager::Add(Task *item, UnkFile_8004CFB0 *, int) {
#ifdef VERSION_GUPE8P
    s_busy = true;
#endif
    if (IsEmpty()) {
        fn_8025D1C4(UnkManagerSingleton_80014B90::Instance(), this, 1, "TOneFileAsyncManager");
    }
#ifndef VERSION_GUPE8P
    fn_80050C40();
    s_busy = true;
#endif

    for (std::vector<UnkListEntry_8004D3FC>::iterator it = m_list.begin(); it != m_list.end();
         ++it) {
        if (it->m_task == item) {
            s_busy = false;
#ifndef VERSION_GUPE8P
            fn_80050BF8();
#endif
            return false;
        }
    }

    m_list.push_back(item);
    s_busy = false;
#ifndef VERSION_GUPE8P
    fn_80050BF8();
#endif
    return true;
}

bool TOneFileAsyncManager::Remove(Task *item) {
#ifndef VERSION_GUPE8P
    fn_80050C40();
#endif
    s_busy = true;

    for (std::vector<UnkListEntry_8004D3FC>::iterator it = m_list.begin(); it != m_list.end();
         ++it) {
        if (it->m_task == item) {
            m_list.erase(it);
#ifndef VERSION_GUPE8P
            s_busy = false;
            fn_80050BF8();
#endif
            if (IsEmpty()) {
                fn_8025D144(UnkManagerSingleton_80014B90::Instance(), this);
            }
#ifdef VERSION_GUPE8P
            s_busy = false;
#endif
            return true;
        }
    }

    s_busy = false;
#ifndef VERSION_GUPE8P
    fn_80050BF8();
#endif
    return false;
}
