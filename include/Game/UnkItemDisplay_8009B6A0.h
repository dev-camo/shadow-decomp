#ifndef GAME_UNKITEMDISPLAY_8009B6A0_H
#define GAME_UNKITEMDISPLAY_8009B6A0_H

#include <vector>
#include "Game/Singleton.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>

namespace ItemIcon {
class ManagerTask;
class ManagerUnit;
} // namespace ItemIcon

/* The item icons' singleton, returned by UnkItemDisplaySingleton_8009B6A0::Instance() (USA (GUPE8P)
 * 0x8009B6A0; placeholder name; defined in Game/ItemIcon.cpp). It holds a manager unit per player
 * and the task that updates them. GetItemCommand::fn_801D9CFC calls fn_80344E78 on it when
 * field_0x1C is set, and TGameInfomation creates the task with Initialize. The North American Xbox
 * release names Initialize and CreateIcon in the messages of their checks (0x2896C0, 0x28A2B0).
 * Method behaviour is described at the definitions. */
class UnkItemDisplay_8009B6A0 {
  public:
    UnkItemDisplay_8009B6A0();
    ~UnkItemDisplay_8009B6A0();

    void fn_80344C8C(float dt);
    void fn_80344D4C();
    void CreateIcon(int player, int type);
    void fn_80344E78(int playerIdx, int item, int count);
    void fn_80344F24();
    void Initialize();

    /* The update task, or null while there is none. */
    /* 0x00 */ ItemIcon::ManagerTask *m_task;
    /* One manager unit per player. */
    /* 0x04 */ std::vector<boost::shared_ptr<ItemIcon::ManagerUnit> > m_units;
};
CHECK_SIZEOF(UnkItemDisplay_8009B6A0, 0x10);

typedef Sonicteam::System::Singleton<UnkItemDisplay_8009B6A0,
                                     Sonicteam::System::CreateStatic<UnkItemDisplay_8009B6A0> >
    UnkItemDisplaySingleton_8009B6A0;

#endif
