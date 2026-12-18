#ifndef GAME_STAGETRIGGEREVENTTASK_H
#define GAME_STAGETRIGGEREVENTTASK_H

#include "Game/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* StageTriggerEventTask (class name from RTTI, with Task as its only base): the 0x30-byte task that
 * fn_8025DBC0 creates under task layer 3 after it starts a stage event. Its Update waits for the
 * event to finish and then requests the next stage action (behaviour inferred from its body). */
class StageTriggerEventTask : public Task {
  public:
    StageTriggerEventTask(Task *parent, bool flag) : Task(parent) {
        field_0x28 = flag;
        field_0x29 = false;
        m_name = "StageTriggerEventTask";
    }
    virtual ~StageTriggerEventTask();
    virtual void Update(float dt);

    /* Set from the first byte of the object fn_8025DBC0 receives. When the event is over, Update
     * requests stage action 16 when it is set and action 3 otherwise (meaning unknown). */
    /* 0x28 */ bool field_0x28;
    /* Set once Update has started the fade while the event plays, so that it starts it only
     * once. */
    /* 0x29 */ bool field_0x29;

  private:
    /* Safeguards: the original copy behaviour is not established. */
    StageTriggerEventTask(const StageTriggerEventTask &);
    StageTriggerEventTask &operator=(const StageTriggerEventTask &);
};
CHECK_SIZEOF(StageTriggerEventTask, 0x30);

/* Returns whether UnkManager_801D3140 holds any entry, without removing it (behaviour inferred:
 * fn_8025D41C with filter 0 and no output entry). */
extern "C" bool fn_8025DD20(void);

#endif
