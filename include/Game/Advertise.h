#ifndef GAME_ADVERTISE_H
#define GAME_ADVERTISE_H

#include "Game/GameSystem.h"
#include <dolphin/types.h>
#include "layout_check.h"

class Task;

/* Class name and GameSystem base from RTTI; member names are inferred. Note that the constructor
 * leaves m_task and m_finished uninitialized; UnkSlot1 clears m_finished and assigns m_task only
 * when lbl_8057D6A0.field_0x38.rom is in 6..8. */
class Advertise : public GameSystem {
  public:
    Advertise();
    virtual ~Advertise();
    virtual bool UnkSlot1();
    virtual int UnkSlot2();
    virtual bool UnkSlot3();
    virtual void UnkSlot4();

    /* 0x04 */ Task *m_task;
    /* 0x08 */ u8 m_finished;
};
CHECK_SIZEOF(Advertise, 0xC);

/* If the active GameSystem is an Advertise instance, invokes its slot 4 and returns true
 * (behaviour from its body; name unknown). */
extern "C" bool fn_801D2FD4(void);

#endif
