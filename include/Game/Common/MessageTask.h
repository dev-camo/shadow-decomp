#ifndef GAME_COMMON_MESSAGETASK_H
#define GAME_COMMON_MESSAGETASK_H

#include "Game/System/Task.h"
#include "layout_check.h"

struct MessageEntry;

/* MessageTask (class name from RTTI, base Task): the task that MessageManager::Open creates. Each
 * update takes the first message of the queue, decides whether it replaces the one that is shown,
 * shows the current one and ends it after its time. */
class MessageTask : public Task {
  public:
    MessageTask(Task *parent);
    virtual ~MessageTask();
    virtual void Update(float dt);

    /* Names inferred from Update. */
    /* 0x28 */ float m_elapsed;
    /* 0x2C */ bool m_idChanged;
    /* Update compares the previous priority before drawing the next message. The display
     * must keep the table alive between calls while this entry is current. */
    /* 0x30 */ const MessageEntry *m_entry;
    /* 0x34 */ float m_x;
    /* 0x38 */ float m_y;
    /* 0x3C */ float m_fontHeight;
};
CHECK_SIZEOF(MessageTask, 0x40);

#endif
