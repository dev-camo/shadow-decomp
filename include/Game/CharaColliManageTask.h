#ifndef GAME_CHARACOLLIMANAGETASK_H
#define GAME_CHARACOLLIMANAGETASK_H

#include "Game/Task.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliManageTask (class name from RTTI): the task that updates the collision world each
 * frame (fn_800C6C80). Its constructor fills the world's group table (fn_801DDDD4). */
class CharaColliManageTask : public Task {
  public:
    CharaColliManageTask(Task *parent);
    virtual ~CharaColliManageTask();
    virtual void Update(float dt);

    static const char *s_name;
};

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
