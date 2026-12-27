#ifndef GAME_STAGETRIGGEREVENTTASK_H
#define GAME_STAGETRIGGEREVENTTASK_H

#include "Game/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* StageTriggerEventTask (class name from RTTI, with Task as its only base): the 0x30-byte task that
 * UnkManager_80178678::StartEvent creates under the Scene root after it starts a stage event. Its
 * Update waits for the event to finish and then requests the next stage action (behaviour inferred
 * from its body). */
class StageTriggerEventTask : public Task {
  public:
    StageTriggerEventTask(Task *parent, bool flag) : Task(parent) {
        field_0x28 = flag;
        m_fadeStarted = false;
        m_name = "StageTriggerEventTask";
    }
    virtual ~StageTriggerEventTask();
    virtual void Update(float dt);

    /* Set from UnkManager_80178678::field_0x0 when StartEvent creates this task. When the event is
     * over, Update requests StageAction::End when it is set and StageAction::Play otherwise
     * (meaning unknown). */
    /* 0x28 */ bool field_0x28;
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
