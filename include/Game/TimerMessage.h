#ifndef GAME_TIMERMESSAGE_H
#define GAME_TIMERMESSAGE_H

#include "Game/Message.h"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

namespace Mission {

/* The time that stands for none (name inferred): TimerMessage::m_triggerTime when record->mode is
 * not 0, 1 or 2, and TimerMessageManage::m_nextTime while m_messages is empty. */
const float MESSAGE_TIME_NONE = -1.0f;

/* Mission::TimerMessage (class name from RTTI): the message that TimerMessageManage creates for
 * each KIND_TIMER record. */
class TimerMessage : public Message {
  public:
    /* record->mode selects m_triggerTime: time - m_record->value for TIMER_ELAPSED,
     * time * m_record->value for TIMER_RATIO, m_record->value for TIMER_REMAINING, and
     * MESSAGE_TIME_NONE (-1) for any other value. Parameter and member names are inferred.
     * m_record->value is read through m_record (the member the base class stored), as the original
     * does; reading it through the parameter changes the code. */
    TimerMessage(const MessageRecord *record, float time) : Message(record) {
        switch (record->mode) {
        case MessageRecord::TIMER_ELAPSED:
            m_triggerTime = time - m_record->value;
            break;
        case MessageRecord::TIMER_RATIO:
            m_triggerTime = time * m_record->value;
            break;
        case MessageRecord::TIMER_REMAINING:
            m_triggerTime = m_record->value;
            break;
        default:
            m_triggerTime = MESSAGE_TIME_NONE;
            break;
        }
    }
    virtual ~TimerMessage();

    /* 0x08 */ float m_triggerTime;
};
CHECK_SIZEOF(TimerMessage, 0xC);

/* Mission::TimerMessageManage (class name from RTTI): the message manager that a
 * Mission::TimerMission holds at 0xC. It keeps the messages it has created in m_messages, sorted
 * by m_triggerTime in ascending order, and a snapshot of that list in m_savedMessages. The
 * snapshot is empty after construction and after Reset, which clear both lists and fill only
 * m_messages. Save copies m_messages into m_savedMessages and Restore copies m_savedMessages back.
 * Removals in Update leave the snapshot unchanged. Method and member names are inferred. */
class TimerMessageManage : public MessageManage {
  public:
    /* Stores duration and MESSAGE_TIME_NONE, reserves room in each list for as many messages as
     * the message list has records, then builds the messages (Reset, called through the vtable).
     * Parameter types of id and missionType are inferred, as for MessageManage. */
    TimerMessageManage(int id, int missionType, float duration);
    ~TimerMessageManage();
    /* Saves the snapshot: replaces m_savedMessages with the current messages of m_messages. */
    virtual void Save();
    /* Restores the snapshot: replaces m_messages with the messages of m_savedMessages, then
     * updates m_nextTime (UpdateNextTime). */
    virtual void Restore();
    /* Empties both lists. When the message list is not null, adds a new message to m_messages for
     * each KIND_TIMER record, sorts m_messages and updates m_nextTime (UpdateNextTime). When a
     * message's own allocation fails, the shared pointer added holds null; a failure to allocate
     * the shared pointer's control block goes to the deleter and boost::throw_exception instead. */
    virtual void Reset();
    /* Repeats while m_nextTime >= 0, or m_nextTime is 0 as fn_8000A950 judges it, and returns
     * unless time <= m_nextTime or time equals m_nextTime as fn_801C455C judges it. Each pass
     * reads MissionManager::m_selected and takes the last message of m_messages, then:
     * - when targetMissionType is -1 and m_missionType equals m_selected, calls
     *   Show(m_missionType);
     * - otherwise, when targetMissionType equals m_selected, calls Show(targetMissionType);
     * and then removes the message and calls UpdateNextTime. A message that fails both tests is
     * removed without calling Show. fn_801C455C tests |time - m_nextTime| < 0.0001 (behaviour
     * inferred), so a message is also due when time is above the message's time by less than
     * 0.0001. TimerMission passes g_gameState.clock.remainingTime (parameter name inferred). */
    void Update(float time);
    /* Sets m_nextTime to the m_triggerTime of the last message of m_messages, or to
     * MESSAGE_TIME_NONE when that list is empty. */
    void UpdateNextTime();

    /* 0x10 */ float m_duration;
    /* 0x14 */ float m_nextTime;
    /* 0x18 */ std::vector<boost::shared_ptr<TimerMessage> > m_messages;
    /* 0x24 */ std::vector<boost::shared_ptr<TimerMessage> > m_savedMessages;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered. Both lists own their storage, so a memberwise copy would have both
     * destructors free it; std::__vector_obj_imp restricts its own copy operations for the same
     * reason. */
    TimerMessageManage(const TimerMessageManage &);
    TimerMessageManage &operator=(const TimerMessageManage &);
};
CHECK_SIZEOF(TimerMessageManage, 0x30);

} // namespace Mission

#endif
