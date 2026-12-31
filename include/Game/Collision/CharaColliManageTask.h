#ifndef GAME_COLLISION_CHARACOLLIMANAGETASK_H
#define GAME_COLLISION_CHARACOLLIMANAGETASK_H

#include "Game/System/Task.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliManageTask (class name from RTTI, with Task as its only base): the task that updates
 * the CharaColliManager each frame (CharaColliManager::Update). stageInitialize creates it under
 * task level 9 when a stage starts, and its constructor fills the manager's group table
 * (SetupCullingGroups). */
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

/* stageInitialize allocates 40 bytes: the class adds no members to Task. */
CHECK_SIZEOF(SonicteamUSA::System::CharaColli::CharaColliManageTask, 0x28);

#endif
