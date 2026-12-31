#ifndef GAME_MISSION_TIMERCOUNTMISSION_H
#define GAME_MISSION_TIMERCOUNTMISSION_H

#include "Game/Mission/CountMission.h"
#include "Game/Mission/TimerMission.h"
#include "layout_check.h"

namespace Mission {

/* Mission::TimerCountMission (class name from RTTI, with Mission::CountMission at 0x0,
 * Mission::TimerMission at 0x58 and their virtual base Mission::Mission at 0x94): the mission of
 * Kind::TimerCount, which counts like a CountMission and has a time limit like a TimerMission, 0xD8
 * bytes. Its overrides pass the call on to the base that implements it, and OnSave, OnContinue and
 * OnRestart to both, the CountMission part first. It cannot fail by counting. The signatures are
 * inferred. */
class TimerCountMission : public CountMission, public TimerMission {
  public:
    TimerCountMission(int id, Type::Id type, int maxCount, float timeLimit);
    virtual ~TimerCountMission();
    virtual int GetKind();
    virtual int GetCount(int counter);
    virtual int GetMaxCount();
    virtual int GetFailureCount();
    virtual void AddCount(int value, int counter);
    virtual void SetCount(int value, int counter);
    virtual void OnSave();
    virtual void OnContinue();
    virtual void OnRestart();
    virtual void OnUpdate(float dt);
};
CHECK_SIZEOF(TimerCountMission, 0xD8);

} // namespace Mission

#endif
