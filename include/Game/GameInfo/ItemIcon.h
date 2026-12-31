#ifndef GAME_GAMEINFO_ITEMICON_H
#define GAME_GAMEINFO_ITEMICON_H

#include <vector>
#include "Game/Common/ItemKind.h"
#include "Game/System/Singleton.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>

namespace ItemIcon {

class ManagerTask;
class ManagerUnit;

/* The item icons' singleton, returned by ManagerSingleton::Instance() (USA (GUPE8P) 0x8009B6A0;
 * defined in ItemIcon.cpp). It holds a manager unit per player and the task that updates them.
 * GetItemCommand::Execute calls CreateIconForItem on it when m_showIcon is set, and TGameInfomation
 * creates the task with Initialize. The North American Xbox release names the class, Initialize and
 * CreateIcon in the messages of their checks (0x2896C0, 0x28A2B0); the other method names are
 * inferred from behaviour (described at the definitions). */
class Manager {
  public:
    Manager();
    ~Manager();

    void Update(float dt);
    void Clear();
    void CreateIcon(int player, int type);
    void CreateIconForItem(int playerIdx, ItemKind item, int count);
    void Finalize();
    void Initialize();

    /* The update task, or null while there is none. */
    /* 0x00 */ ManagerTask *m_task;
    /* One manager unit per player. */
    /* 0x04 */ std::vector<boost::shared_ptr<ManagerUnit> > m_units;
};
CHECK_SIZEOF(Manager, 0x10);

typedef Sonicteam::System::Singleton<Manager, Sonicteam::System::CreateStatic<Manager> >
    ManagerSingleton;

} // namespace ItemIcon

#endif
