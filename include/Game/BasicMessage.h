#ifndef GAME_BASICMESSAGE_H
#define GAME_BASICMESSAGE_H

#include "Game/Message.h"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

namespace Mission {

/* Mission::BasicMessage (class name from RTTI): the message that BasicMessageManage creates for
 * each KIND_BASIC record. It adds nothing to Message. */
class BasicMessage : public Message {
  public:
    BasicMessage(const MessageRecord *record) : Message(record) {}
    virtual ~BasicMessage();
};
CHECK_SIZEOF(BasicMessage, 0x8);

/* Mission::BasicMessageManage (class name from RTTI): the message manager that a Mission holds at
 * 0x18. It keeps the messages it has created in m_messages and a snapshot of that list in
 * m_savedMessages. The snapshot is empty after construction and after Reset, which clear both
 * lists and fill only m_messages. Save copies m_messages into m_savedMessages and Restore copies
 * m_savedMessages back. Removals in OnEvent leave the snapshot unchanged. Method and member names
 * are inferred. */
class BasicMessageManage : public MessageManage {
  public:
    /* Reserves room for four messages in each list, then builds the messages (Reset). */
    BasicMessageManage(int id, int missionType);
    ~BasicMessageManage();
    /* Saves the snapshot: replaces m_savedMessages with the current messages of m_messages. */
    virtual void Save();
    /* Restores the snapshot: replaces m_messages with the messages of m_savedMessages. */
    virtual void Restore();
    /* Empties both lists, then adds a new message to m_messages for each KIND_BASIC record of the
     * list (none when the list is null). When a message's own allocation fails, the shared pointer
     * added holds null; a failure to allocate the shared pointer's control block goes to the
     * deleter and boost::throw_exception instead. */
    virtual void Reset();
    /* Removes the current messages selected for event (1 = mission complete, 2 = mission failed;
     * name and void return inferred). The s32 parameter type is inferred: the game emits two
     * copies of boost::_bi::list1<...>::operator[]<T>(const boost::_bi::value<T> &) (USA
     * 0x802EC4BC for long and 0x802EC4C4 for int), one for event and one for m_missionType, so
     * the two have different types. */
    void OnEvent(s32 event);

    /* 0x10 */ std::vector<boost::shared_ptr<BasicMessage> > m_messages;
    /* 0x1C */ std::vector<boost::shared_ptr<BasicMessage> > m_savedMessages;
};
CHECK_SIZEOF(BasicMessageManage, 0x28);

} // namespace Mission

#endif
