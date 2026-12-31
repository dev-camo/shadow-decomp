/* Mission::Message and Mission::MessageManage (class names from RTTI): the bases of the mission
 * messages and their managers. File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Mission/Message.h"
#include "Game/Common/MessageManager.h"

namespace Mission {

Message::Message(const MessageRecord *record) : m_record(record) {}

Message::~Message() {}

void Message::Show(Type::Id missionType) {
    MessageManager::Instance()->EntryMessage(m_record->messageId, GetMessageBranch(missionType), 0,
                                             0);
}

MessageManage::MessageManage(int id, Type::Id missionType) : m_missionType(missionType) {
    m_records = GetMessageRecords(id);
    m_recordCount = GetMessageCount(id);
}

} // namespace Mission
