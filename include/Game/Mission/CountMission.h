#ifndef GAME_MISSION_COUNTMISSION_H
#define GAME_MISSION_COUNTMISSION_H

#include "Game/Mission/Mission.h"
#include "Game/Mission/CountMessage.h"
#include "layout_check.h"

namespace Mission {

/* Mission::CountMission (class name from RTTI, with Mission::Mission as its virtual base): a
 * mission that a number of successes completes and a number of failures ends, 0x9C bytes with its
 * Mission part (0x58 before it). In missions of Kind::Count and Kind::TimerCount the gadgets of the
 * stage add to the count; the derived RingMission and EnemyMission set it on every update. The
 * signatures are inferred from the implementations. */
class CountMission : public virtual Mission {
  public:
    /* maxCount and failureCount are the numbers that complete the mission and let it fail,
     * startCount and startFailures those that the counters start with. */
    CountMission(int id, Type::Id type, int maxCount, int failureCount, int startCount,
                 int startFailures);
    virtual ~CountMission();
    virtual int GetKind();
    virtual int GetCount(int counter);
    virtual int GetMaxCount();
    virtual int GetFailureCount();
    /* For Counter::Success a negative value lowers the count, though not below 0, and does nothing
     * else. Any other value raises it, passes it to the messages (CountMessageManage::Update) and
     * completes the mission once the count has reached m_maxCount. For the failures nothing happens
     * while m_FailureCount is 0; otherwise value is added, and the mission fails once their number
     * has reached m_FailureCount. */
    virtual void AddCount(int value, int counter);
    /* Does the same with value as the new count; a negative value clears the count of successes. */
    virtual void SetCount(int value, int counter);
    /* Sets m_maxCount for Counter::Success and m_FailureCount otherwise. */
    virtual void SetMaxCount(int value, int counter);
    /* Save the counters, bring them back or set them to their start, and call the messages'
     * function for the same. */
    virtual void OnSave();
    virtual void OnContinue();
    virtual void OnRestart();

    /* 0x08 */ int m_maxCount;
    /* With 0 failures do not count. The North American Xbox release names the member:
     * "CountMission::AddCount() m_FailureCount is 0, so Failure is disable." (0x22D730). */
    /* 0x0C */ int m_FailureCount;
    /* 0x10 */ int m_startCount;
    /* 0x14 */ int m_startFailures;
    /* 0x18 */ int m_count;
    /* 0x1C */ int m_failures;
    /* 0x20 */ int m_savedCount;
    /* 0x24 */ int m_savedFailures;
    /* 0x28 */ CountMessageManage m_countMessages;
};
CHECK_SIZEOF(CountMission, 0x9C);

} // namespace Mission

#endif
