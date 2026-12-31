/* Mission::BasicMessageManage and Mission::BasicMessage (class names from RTTI): the message
 * manager of a plain mission and its messages. File name inferred from the classes. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Mission/BasicMessage.h"
#include "Game/Mission/MissionManager.h"
#include "boost/bind.hpp"
#include <algorithm>

namespace Mission {

typedef boost::shared_ptr<BasicMessage> BasicMessagePtr;

BasicMessage::BasicMessage(const MessageRecord *record) : Message(record) {}

BasicMessage::~BasicMessage() {}

/* Shows message if it belongs to event, and returns whether it does; OnEvent then removes it (name
 * inferred). A message about a failure (BASIC_FAILED) for another mission than the selected one is
 * removed without being shown, unless its targetMissionType is Type::None. */
static bool HandleAndMatchEvent(BasicMessagePtr message, Type::Id missionType, int event) {
    const MessageRecord *record = message->m_record;

    if (event == BasicMessageManage::EVENT_COMPLETED &&
        record->mode == MessageRecord::BASIC_COMPLETE) {
        message->Show(missionType);
        return true;
    }
    if (event == BasicMessageManage::EVENT_FAILED && record->mode == MessageRecord::BASIC_FAILED) {
        if (record->targetMissionType == Type::None) {
            message->Show(missionType);
            return true;
        }
        if (record->targetMissionType == MissionManager::Instance()->m_selected) {
            message->Show(missionType);
        }
        return true;
    }
    return false;
}

BasicMessageManage::BasicMessageManage(int id, Type::Id missionType)
    : MessageManage(id, missionType) {
    m_messages.reserve(4);
    m_savedMessages.reserve(4);
    Reset();
}

BasicMessageManage::~BasicMessageManage() {}

void BasicMessageManage::OnEvent(int event) {
    m_messages.erase(std::remove_if(m_messages.begin(), m_messages.end(),
                                    boost::bind(HandleAndMatchEvent, _1, m_missionType, event)),
                     m_messages.end());
}

/* This and Restore copy each element into a local shared_ptr before push_back: the original calls
 * the copy constructor into a stack temporary and destroys it after push_back. push_back(*it)
 * emits no copy and makes each function 24 bytes shorter. */
void BasicMessageManage::Save() {
    m_savedMessages.clear();
    for (std::vector<BasicMessagePtr>::iterator it = m_messages.begin(); it != m_messages.end();
         it++) {
        BasicMessagePtr message = *it;
        m_savedMessages.push_back(message);
    }
}

void BasicMessageManage::Restore() {
    m_messages.clear();
    for (std::vector<BasicMessagePtr>::iterator it = m_savedMessages.begin();
         it != m_savedMessages.end(); it++) {
        BasicMessagePtr message = *it;
        m_messages.push_back(message);
    }
}

void BasicMessageManage::Reset() {
    m_messages.clear();
    m_savedMessages.clear();
    if (m_records) {
        for (u32 i = 0; i < m_recordCount; i++) {
            const MessageRecord *record = &m_records[i];
            if (record->kind == MessageRecord::KIND_BASIC) {
                m_messages.push_back(BasicMessagePtr(new BasicMessage(record)));
            }
        }
    }
}

} // namespace Mission
