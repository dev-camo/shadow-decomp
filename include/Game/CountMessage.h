#ifndef GAME_COUNTMESSAGE_H
#define GAME_COUNTMESSAGE_H

#include "Game/Message.h"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

namespace Mission {

/* The count that stands for none (name inferred): CountMessageManage::m_nextCount while m_messages
 * is empty. s32 (signed long under dolphin/types.h) inferred from codegen in
 * CountMessageManage::Update(int), whose int parameter type comes from the mangled symbol:
 * comparing s32 m_nextCount against s32 MESSAGE_COUNT_NONE and int count reloads m_nextCount at
 * the top of each pass, where int reuses the loop-test register. */
const s32 MESSAGE_COUNT_NONE = -1;

/* Mission::CountMessage (class name from RTTI): the message that CountMessageManage creates for
 * each KIND_COUNT record. */
class CountMessage : public Message {
  public:
    /* record->mode selects m_triggerCount: m_record->count for COUNT_FIXED,
     * ceil(count * m_record->value) for COUNT_RATIO, count - m_record->count for COUNT_FROM_END,
     * and 0 for any other value. The parameter and member names are inferred. m_record->count and
     * m_record->value are read through m_record (the member the base class stored), as the
     * original does; reading them through the parameter changes the code. */
    CountMessage(const MessageRecord *record, int count);
    virtual ~CountMessage();

    /* 0x08 */ int m_triggerCount;
};
CHECK_SIZEOF(CountMessage, 0xC);

/* Mission::CountMessageManage (class name from RTTI): the message manager that a
 * Mission::CountMission holds at 0x28. It keeps the messages it has created in m_messages, sorted
 * by m_triggerCount in descending order, and a snapshot of that list in m_savedMessages. The
 * snapshot is empty after construction and after Reset, which clear both lists and fill only
 * m_messages. Save copies m_messages into m_savedMessages and Restore copies m_savedMessages back.
 * Removals in Update leave the snapshot unchanged. Method and member names are inferred. */
class CountMessageManage : public MessageManage {
  public:
    /* Stores maxCount and MESSAGE_COUNT_NONE, reserves room in each list for as many messages as
     * the message list has records, then builds the messages (Reset, called through the vtable).
     * Parameter types of id and missionType and name of maxCount are inferred. */
    CountMessageManage(int id, int missionType, int maxCount);
    ~CountMessageManage();
    /* Saves the snapshot: replaces m_savedMessages with the current messages of m_messages. */
    virtual void Save();
    /* Restores the snapshot: replaces m_messages with the messages of m_savedMessages, then
     * updates m_nextCount (UpdateNextCount). */
    virtual void Restore();
    /* Empties both lists. When the message list is not null, adds a new message to m_messages for
     * each KIND_COUNT record, sorts m_messages and updates m_nextCount (UpdateNextCount). When a
     * message's own allocation fails, the shared pointer added holds null; a failure to allocate
     * the shared pointer's control block goes to the deleter and boost::throw_exception instead. */
    virtual void Reset();
    /* Repeats while m_nextCount is not MESSAGE_COUNT_NONE and returns when m_nextCount is greater
     * than count (an exact signed comparison: a message is due once count is at or above its
     * m_triggerCount). A last message whose m_triggerCount is -1 also ends the loop, since
     * m_nextCount then equals MESSAGE_COUNT_NONE. Each pass reads MissionManager::m_selected and
     * takes the last message of m_messages, then:
     * - when targetMissionType is -1 and m_missionType equals m_selected, calls
     *   Show(m_missionType);
     * - otherwise, when targetMissionType equals m_selected, calls Show(targetMissionType);
     * and then removes the message and calls UpdateNextCount. A message that fails both tests is
     * removed without calling Show. */
    void Update(int count);
    /* Sets m_nextCount to the m_triggerCount of the last message of m_messages, or to
     * MESSAGE_COUNT_NONE when that list is empty. */
    void UpdateNextCount();

    /* 0x10 */ int m_maxCount;
    /* s32 inferred from Update reload codegen (see MESSAGE_COUNT_NONE). */
    /* 0x14 */ s32 m_nextCount;
    /* 0x18 */ std::vector<boost::shared_ptr<CountMessage> > m_messages;
    /* 0x24 */ std::vector<boost::shared_ptr<CountMessage> > m_savedMessages;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered. Both lists own their storage, so a memberwise copy would have both
     * destructors free it; std::__vector_obj_imp restricts its own copy operations for the same
     * reason. */
    CountMessageManage(const CountMessageManage &);
    CountMessageManage &operator=(const CountMessageManage &);
};
CHECK_SIZEOF(CountMessageManage, 0x30);

} // namespace Mission

#endif
