#ifndef GAME_TONEFILEASYNCMANAGER_H
#define GAME_TONEFILEASYNCMANAGER_H

#include "Game/Singleton.h"
#include "layout_check.h"
#include <vector>

class Task;
class UnkFile_8004CFB0;

/* Each entry holds a single task pointer.
 * Matching workaround: the element type is inferred. With a class, insert (USA 0x8004D848)
 * calls both the backward copy and fill helpers. A vector of Task * or void * calls only the
 * backward copy helper and gives a shorter reserve (0x8004DDD0). Revisit if the type is found. */
struct UnkListEntry_8004D3FC {
    UnkListEntry_8004D3FC(Task *task) : m_task(task) {}

    /* 0x0 */ Task *m_task;
};
CHECK_SIZEOF(UnkListEntry_8004D3FC, 0x4);

/* Tracks active TOneFileAsync<T> tasks. The first task registers the manager with
 * UnkManager_80014B90 and the last removal unregisters it. The registration string gives
 * the class name. The method names are inferred. */
class TOneFileAsyncManager {
  public:
    TOneFileAsyncManager();

    /* Returns false for a duplicate. All six Step callers pass the archive and entry index,
     * though the release builds use only the task pointer. */
    bool Add(Task *item, UnkFile_8004CFB0 *archive, int index);
    /* Returns true if the task was present. */
    bool Remove(Task *item);

    int GetCount() const {
        return static_cast<int>(m_list.size());
    }

    bool IsEmpty() const {
        return m_list.empty();
    }

  private:
    /* 0x0 */ std::vector<UnkListEntry_8004D3FC> m_list;
};
CHECK_SIZEOF(TOneFileAsyncManager, 0xC);

typedef Sonicteam::System::Singleton<TOneFileAsyncManager,
                                     Sonicteam::System::CreateStatic<TOneFileAsyncManager> >
    TOneFileAsyncManagerSingleton;

#endif
