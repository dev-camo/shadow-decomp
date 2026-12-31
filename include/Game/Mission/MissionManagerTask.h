#ifndef GAME_MISSION_MISSIONMANAGERTASK_H
#define GAME_MISSION_MISSIONMANAGERTASK_H

#include "Game/System/Task.h"
#include "layout_check.h"

namespace Mission {

/* Mission::MissionManagerTask (class name from RTTI): updates the mission manager once per frame
 * and finalises it on destruction. MissionManager::Initialize creates it. */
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
