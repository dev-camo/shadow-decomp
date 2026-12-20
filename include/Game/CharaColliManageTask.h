#ifndef GAME_CHARACOLLIMANAGETASK_H
#define GAME_CHARACOLLIMANAGETASK_H

#include "Game/Task.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliManageTask (class name from RTTI, with Task as its only base): fn_80178020 creates it
 * under task level 9 when a stage starts. Only the constructor is declared; it calls fn_801DDDD4
 * after setting up the task. */
class CharaColliManageTask : public Task {
  public:
    CharaColliManageTask(Task *parent);
};

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
