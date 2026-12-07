#ifndef GAME_MISSIONMANAGERTASK_H
#define GAME_MISSIONMANAGERTASK_H

#include "Game/Task.h"
#include "layout_check.h"

namespace Mission {

/* Mission::MissionManagerTask (class name from RTTI): per-frame task that drives the mission
 * manager's update (fn_8016D974) and resets the mission manager (fn_8016D89C) on destruction.
 * Allocated by UnkManager_8006D6A8::fn_8016E108 and linked into the task tree under its parent. */
class MissionManagerTask : public Task {
  public:
    MissionManagerTask(Task *parent) : Task(parent) {
        m_name = s_name;
    }
    virtual ~MissionManagerTask();
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(MissionManagerTask, 0x28);

} // namespace Mission

#endif
