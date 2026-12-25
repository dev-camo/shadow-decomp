#ifndef GAME_MESSAGE_H
#define GAME_MESSAGE_H

#include <dolphin/types.h>
#include "layout_check.h"

namespace Mission {

/* A 0x18-byte record of a mission's message list (struct and member names inferred; the lists are
 * the arrays that GetMessageRecords returns). Message::Show passes messageId to
 * UnkManager_80109D64::EntryMessage. BasicMessageManage allocates a message for each KIND_BASIC
 * record (HandleAndMatchEvent reads neither count nor value: BASIC_COMPLETE is shown when the
 * mission completes and BASIC_FAILED when it fails). CountMessageManage allocates a message for
 * each KIND_COUNT record and TimerMessageManage for each KIND_TIMER record; those two use mode to
 * compute their trigger threshold from count and value. */
struct MessageRecord {
    /* Values of kind (the member stays int: the PS2 release SLUS-21261 loads it as a word at
     * 0x5FA1F4). Names inferred. */
    enum Kind { KIND_BASIC = 0, KIND_COUNT = 1, KIND_TIMER = 2 };

    /* Values of mode, interpreted per kind (the member stays int: the PS2 release SLUS-21261
     * loads it as a word at 0x5FAAA8). Names inferred. */
    enum Mode {
        BASIC_COMPLETE = 0,
        BASIC_FAILED = 1,

        COUNT_FIXED = 0,
        COUNT_RATIO = 1,
        COUNT_FROM_END = 2,

        TIMER_ELAPSED = 0,
        TIMER_RATIO = 1,
        TIMER_REMAINING = 2
    };

    /* 0x00 */ int messageId;
    /* 0x04 */ int kind;
    /* 0x08 */ int mode;
    /* 0x0C */ int count;
    /* 0x10 */ float value;
    /* Mission type filter:
     * - CountMessageManage::Update and TimerMessageManage::Update compare m_missionType ==
     *   MissionManager::m_selected when this is -1, and targetMissionType == m_selected otherwise.
     * - BasicMessageManage::HandleAndMatchEvent does not read this member for event 1 (mission
     *   complete); for event 2 (mission failed), -1 shows the message without comparing and any
     *   other value requires targetMissionType == m_selected.
     * s32 (signed long under dolphin/types.h) inferred from codegen: passing it to
     * Message::Show(int) reloads 0x14(record) in CountMessageManage::Update and
     * TimerMessageManage::Update, where int reuses the compared register. */
    /* 0x14 */ s32 targetMissionType;
};
CHECK_SIZEOF(MessageRecord, 0x18);

/* Mission::MessageManage (class name from RTTI): the base of the message managers that a mission
 * and its count and timer parts hold, 0x10 bytes. Its three pure virtual functions (names
 * inferred) are called by Mission, CountMission and TimerMission when saving, restoring and
 * resetting mission state. */
class MessageManage {
  public:
    /* Stores missionType at 0xC and the message list of mission id (GetMessageRecords) and its
     * length (GetMessageCount) at 0x4 and 0x8. Mission passes its own id and mission type
     * (parameter types inferred). */
    MessageManage(int id, int missionType);
    /* Empty and not virtual (the vtable has no destructor slot). BasicMessageManage's destructor
     * stores this class's vtable after destroying its own members; with the implicitly declared
     * destructor that store is left out. */
    ~MessageManage() {}
    virtual void Save() = 0;
    virtual void Restore() = 0;
    virtual void Reset() = 0;

    /* 0x04 */ const MessageRecord *m_records;
    /* 0x08 */ u32 m_recordCount;
    /* 0x0C */ int m_missionType;
};
CHECK_SIZEOF(MessageManage, 0x10);

/* Mission::Message (class name from RTTI): the base of the messages that the managers create, one
 * per record, 0x8 bytes. */
class Message {
  public:
    Message(const MessageRecord *record);
    virtual ~Message();
    /* Passes m_record->messageId, fn_801FAAC4(missionType), 0 and 0 to
     * UnkManager_80109D64::EntryMessage (name and void return inferred). */
    virtual void Show(int missionType);

    /* 0x04 */ const MessageRecord *m_record;
};
CHECK_SIZEOF(Message, 0x8);

/* The mission message list lookups (Game/MissionMessageTable.cpp; names inferred). For an id from
 * 0 to 40 they return the list of that mission or its length from one of two tables of 41 entries,
 * the second for ROM_TGS and the first otherwise, and null or 0 for any other id. */
u32 GetMessageCount(int id);
const MessageRecord *GetMessageRecords(int id);

} // namespace Mission

#endif
