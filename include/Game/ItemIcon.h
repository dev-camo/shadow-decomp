#ifndef GAME_ITEMICON_H
#define GAME_ITEMICON_H

#include <vector>
#include "Game/Singleton.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>

namespace ItemIcon {

class ManagerTask;
class ManagerUnit;

/* The item icons' singleton, returned by ManagerSingleton::Instance() (USA (GUPE8P) 0x8009B6A0;
 * defined in Game/ItemIcon.cpp). It holds a manager unit per player and the task that updates them.
 * GetItemCommand::fn_801D9CFC calls fn_80344E78 on it when field_0x1C is set, and TGameInfomation
 * creates the task with Initialize. The North American Xbox release names the class, Initialize and
 * CreateIcon in the messages of their checks (0x2896C0, 0x28A2B0). Method behaviour is described at
 * the definitions. */
class Manager {
  public:
    Manager();
    ~Manager();

    void fn_80344C8C(float dt);
    void fn_80344D4C();
    void CreateIcon(int player, int type);
    void fn_80344E78(int playerIdx, int item, int count);
    void fn_80344F24();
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
