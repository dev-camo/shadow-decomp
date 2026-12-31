#ifndef GAME_STAGE_STAGETRIGGEREVENTTASK_H
#define GAME_STAGE_STAGETRIGGEREVENTTASK_H

#include "Game/System/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* StageTriggerEventTask (class name from RTTI, with Task as its only base): the 0x30-byte task that
 * StageTriggerEvent::StartEvent creates under the Scene root after it starts a stage event. Its
 * Update waits for the event to finish and then requests the next stage action (behaviour inferred
 * from its body). */
class StageTriggerEventTask : public Task {
  public:
    StageTriggerEventTask(Task *parent, bool isEventOnly) : Task(parent) {
        m_isEventOnly = isEventOnly;
        m_fadeStarted = false;
        m_name = "StageTriggerEventTask";
    }
    virtual ~StageTriggerEventTask();
    virtual void Update(float dt);

    /* The stage is only the scene of the event (StageTriggerEvent::m_isEventOnly; name inferred):
     * when the event is over, Update requests StageAction::End then, and StageAction::Play
     * otherwise. */
    /* 0x28 */ bool m_isEventOnly;
    /* Set once Update has started the fade while the event plays, so that it starts it only once
     * (name inferred). */
    /* 0x29 */ bool m_fadeStarted;

  private:
    /* Safeguards: the original copy behaviour is not established. */
    StageTriggerEventTask(const StageTriggerEventTask &);
    StageTriggerEventTask &operator=(const StageTriggerEventTask &);
};
CHECK_SIZEOF(StageTriggerEventTask, 0x30);

#endif
