#ifndef GAME_PERIPHERAL_GAMEPERIPHERALTASK_H
#define GAME_PERIPHERAL_GAMEPERIPHERALTASK_H

#include "Game/System/Task.h"
#include "layout_check.h"

/* The task that updates the pad input every frame (class name from RTTI). InitializeGame creates it
 * after GamePeripheral::Initialize has set up the peripheral managers. */
class GamePeripheralTask : public Task {
  public:
    GamePeripheralTask(Task *parent);
    virtual ~GamePeripheralTask();
    /* Reads the pads (PadManager::Update) and updates the game's states of them
     * (GamePeripheral::Update). */
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(GamePeripheralTask, 0x28);

#endif
