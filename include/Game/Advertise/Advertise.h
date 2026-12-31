#ifndef GAME_ADVERTISE_ADVERTISE_H
#define GAME_ADVERTISE_ADVERTISE_H

#include "Game/Common/GameSystem.h"
#include <dolphin/types.h>
#include "layout_check.h"

class Task;

/* Class name and GameSystem base from RTTI; member names are inferred. Note that the constructor
 * leaves m_task and m_finished uninitialized; Initialize clears m_finished and assigns m_task only
 * when the ROM kind is ALPHA, BETA or FINAL. */
class Advertise : public GameSystem {
  public:
    Advertise();
    virtual ~Advertise();
    virtual bool Initialize();
    virtual int Update();
    virtual bool Finalize();
    virtual void RequestExit();

    /* 0x04 */ Task *m_task;
    /* 0x08 */ u8 m_finished;
};
CHECK_SIZEOF(Advertise, 0xC);

/* Ends the running Advertise; returns false when another game system runs (name inferred). */
bool FinishAdvertise();

#endif
