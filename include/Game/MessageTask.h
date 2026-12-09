#ifndef GAME_MESSAGETASK_H
#define GAME_MESSAGETASK_H

#include "Game/Task.h"
#include "layout_check.h"

struct UnkMessageEntry_80049BC0;

/* MessageTask (class name from RTTI, base Task): the task that fn_801FB0BC creates for
 * UnkManager_80109D64. Each update takes the first queued record of the manager, decides whether
 * it replaces the record being shown, shows the current record and ends it after its time. */
class MessageTask : public Task {
  public:
    MessageTask(Task *parent);
    virtual ~MessageTask();
    virtual void Update(float dt);

    /* The time since the shown record started; Update adds dt each frame. */
    /* 0x28 */ float field_0x28;
    /* Set when the shown record's first word differs from the previous one; passed to
     * fn_80049BC0 as its last argument, arg7, after both floats (meaning unknown). */
    /* 0x2C */ u8 field_0x2C;
    /* The entry of the shown record, null when the lookup found none. It points into the message
     * data's entry table, which Update holds through a shared pointer only for the current update;
     * a later update compares this entry's field_0x8 before it looks the record up again, so the
     * table storage must still be valid whenever the cached pointer is reused. */
    /* 0x30 */ UnkMessageEntry_80049BC0 *field_0x30;
    /* The two floats Update passes to fn_80049BC0 (meaning unknown). */
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* The value Update stores in UnkMessageData_80049E1C::field_0x64 (meaning unknown). */
    /* 0x3C */ float field_0x3C;
};
CHECK_SIZEOF(MessageTask, 0x40);

#endif
