#ifndef GAME_MISSION_TIMERMISSION_H
#define GAME_MISSION_TIMERMISSION_H

#include "Game/Mission/Mission.h"
#include "Game/Mission/TimerMessage.h"
#include "layout_check.h"

namespace Mission {

/* Mission::TimerMission (class name from RTTI, with Mission::Mission as its virtual base): a
 * mission that fails when the time is up, 0x80 bytes with its Mission part (0x3C before it). The
 * time runs in the stage's clock (g_gameState.clock), which MissionManager::Initialize sets to the
 * longest time limit of the stage's missions. The signatures are inferred from the
 * implementations. */
class TimerMission : public virtual Mission {
  public:
    /* timeLimit is in seconds. */
    TimerMission(int id, Type::Id type, float timeLimit);
    virtual ~TimerMission();
    virtual int GetKind();
    virtual bool HasTimeLimit() {
        return true;
    }
    virtual float GetTimeLimit() {
        return m_timeLimit;
    }
    /* Call the messages' function for the same. */
    virtual void OnSave();
    virtual void OnContinue();
    virtual void OnRestart();
    /* Passes the remaining time of the stage's clock to the messages (TimerMessageManage::Update)
     * and lets the mission fail when it is 0, as IsNearZero judges it. */
    virtual void OnUpdate(float dt);

    /* 0x08 */ float m_timeLimit;
    /* 0x0C */ TimerMessageManage m_timerMessages;
};
CHECK_SIZEOF(TimerMission, 0x80);

} // namespace Mission

#endif
