#ifndef GAME_MISSION_BASICMESSAGE_H
#define GAME_MISSION_BASICMESSAGE_H

#include "Game/Mission/Message.h"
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
    /* What a mission tells its messages (names inferred). OnEvent takes an int: the PS2 release
     * (SLUS-21261) passes a word on (0x5FA790), where a small enumeration takes one byte. */
    enum Event { EVENT_COMPLETED = 1, EVENT_FAILED = 2 };

    /* Reserves room for four messages in each list, then builds the messages (Reset). */
    BasicMessageManage(int id, Type::Id missionType);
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
    /* Shows the messages for event and removes them (name and void return inferred). The mission's
     * type and event have different types: the object has two copies of
     * boost::_bi::list1<...>::operator[]<T>(const boost::_bi::value<T> &), one for each (USA
     * 0x802EC4BC and 0x802EC4C4). */
    void OnEvent(int event);

    /* 0x10 */ std::vector<boost::shared_ptr<BasicMessage> > m_messages;
    /* 0x1C */ std::vector<boost::shared_ptr<BasicMessage> > m_savedMessages;
};
CHECK_SIZEOF(BasicMessageManage, 0x28);

} // namespace Mission

#endif
