#ifndef GAME_GAMEPERIPHERALTASK_H
#define GAME_GAMEPERIPHERALTASK_H

#include "Game/Task.h"
#include "layout_check.h"

/* The task that updates the pad input every frame (class name from RTTI). fn_801E2234 creates it
 * after UnkObject_80051734::Initialize has set up the peripheral managers. */
class GamePeripheralTask : public Task {
  public:
    GamePeripheralTask(Task *parent);
    virtual ~GamePeripheralTask();
    /* Reads the pads and updates the input states of fn_80051734's singleton. */
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(GamePeripheralTask, 0x28);

#endif
