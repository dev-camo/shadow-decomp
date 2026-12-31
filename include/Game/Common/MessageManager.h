#ifndef GAME_COMMON_MESSAGEMANAGER_H
#define GAME_COMMON_MESSAGEMANAGER_H

#include "Game/Mission/MissionType.h"
#include "Game/System/Singleton.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

class MessageTask;
class TMessageDisp;

/* An entry that waits in MessageManager's queue: its key for TMessageDisp::FindEntry (struct name
 * inferred). */
struct MessageRequest {
    /* 0x0 */ s32 id;
    /* 0x4 */ s32 branch;
    /* 0x8 */ s32 index;
};
CHECK_SIZEOF(MessageRequest, 0xC);

/* Queues messages, for example those of missions, hints, characters and bosses; the MessageTask
 * that Open creates shows them one after another. A message has an id and one or more branches, for
 * example one for each type of mission, and a branch consists of entries. The class has no RTTI and
 * its name is inferred. */
class MessageManager : public Sonicteam::System::Singleton<MessageManager> {
  public:
    /* The largest number of entries in a branch (name inferred). */
    enum { MAX_ENTRIES = 36 };

    MessageManager();

    /* Whether a message is neither shown nor waiting any more; number is what EntryMessage returned
     * for it. For a negative number it tells whether any entry is waiting (name inferred; a member
     * in the North American Xbox release too, 0x58860). */
    bool IsFinished(int number);
    /* Switch the messages off and on again: while Disable has been called more often than Enable,
     * EntryMessageRandom and EntryMessage queue nothing. Bosses and events that are to speak all
     * the same call Enable, EntryMessage and Disable in this order. The North American Xbox release
     * prints "message Disable ... %d -> %d" and "message Enable ... %d -> %d", in Japanese, with
     * the count (0x58790 and 0x587C0), and in Enable "the numbers do not fit" when the count is not
     * above 0 (names inferred from these texts). */
    void Enable();
    void Disable();
    /* Empties the queue, stops the voice and ends the message that is shown (name inferred). */
    void Clear();
    /* Queues one entry of branch 0, drawn at random, and returns 1000 times id. Returns -1 and
     * queues nothing while the messages are disabled, when there is no display, when the branch has
     * no entry or MAX_ENTRIES of them, and when its entry 0 has a lower priority than the message
     * that is shown. The only caller passes 1 for unused and ignores the result (the return type is
     * inferred). The North American Xbox release prints "EntryMessageRandom Kick: Id %d" when the
     * messages are disabled (0x59140). */
    int EntryMessageRandom(int id, int unused);
    /* Calls Clear and queues the entries of a branch, from index to MAX_ENTRIES - 1; MessageTask
     * drops those that do not exist. Returns 1000 times id plus 100 times branch, the number for
     * IsFinished. Returns -1 and changes nothing while the messages are disabled, and, when there
     * is a display, if entry 0 of the branch does not exist or has a lower priority than the
     * message that is shown. The North American Xbox release prints "EntryMessage Kick: Id %d ,
     * brunch %d" when the messages are disabled (0x59010). */
    int EntryMessage(int id, int branch, int unused, int index);
    /* Finishes the MessageTask, if there is one, and lets go of the display (name inferred; a
     * member in the North American Xbox release too, 0x58840). */
    void Close();
    /* Calls Close, keeps messageDisp as the display and creates a MessageTask in
     * RenderLevel_SpriteFront. No message is shown then, and the messages are enabled (name
     * inferred; the parameter type follows the weak_ptr copy assignment it calls, and that it is
     * passed by value is from the North American Xbox release, 0x596D0). */
    void Open(boost::weak_ptr<TMessageDisp> messageDisp);

    /* Matching workaround: IsEnabled, SetDrawEnabled and SetUseCutsceneLayout are inferred inline
     * members (names inferred). The PS2 release (SLUS-21261) calls Instance() where they are used
     * (see Singleton.h), for example in EggLastMech::ShowMessage (0x602310) and in the constructors
     * of MessageTask (0x4B7274) and StageMovie (0x5B9F60). Revisit when a release with a copy turns
     * up. */
    bool IsEnabled() const {
        return m_disableCount == 0;
    }
    void SetDrawEnabled(bool enabled) {
        m_drawEnabled = enabled;
    }
    void SetUseCutsceneLayout(bool use) {
        m_useCutsceneLayout = use;
    }

    /* 0x00 */ std::vector<MessageRequest> m_queue;
    /* The display, which has the table of the messages and draws them. */
    /* 0x0C */ boost::weak_ptr<TMessageDisp> m_messageDisp;
    /* The entry that is shown; m_currentId is -1 when there is none. */
    /* 0x14 */ s32 m_currentId;
    /* 0x18 */ s32 m_currentBranch;
    /* 0x1C */ s32 m_currentIndex;
    /* The voice that was started last, for AudioManager::StopSerif; -1 after Open. */
    /* 0x20 */ s32 m_currentVoiceId;
    /* How often Disable has been called without an Enable. */
    /* 0x24 */ s32 m_disableCount;
    /* The priority of the entry that is shown, -1 when there is none. */
    /* 0x28 */ s32 m_currentPriority;
    /* While clear, MessageTask plays the voices but draws no text. StageAction::EventAction,
     * StageAction::FlashbackAction and each new MessageTask set it, and StageAction::GoalAction
     * clears it. */
    /* 0x2C */ bool m_drawEnabled;
    /* While set, MessageTask places the text for events (s_cutsceneLayout). StageMovie,
     * StageAction::EventAction and StageAction::FlashbackAction set it, and their destructors and
     * Open clear it. */
    /* 0x2D */ bool m_useCutsceneLayout;
    /* The task that shows the messages, from Open to Close. */
    /* 0x30 */ MessageTask *m_task;

  private:
    /* Copying has not been recovered. */
    MessageManager(const MessageManager &);
    MessageManager &operator=(const MessageManager &);
};
CHECK_SIZEOF(MessageManager, 0x34);
CHECK_OFFSETOF(MessageManager, m_currentId, 0x14);
CHECK_OFFSETOF(MessageManager, m_currentBranch, 0x18);
CHECK_OFFSETOF(MessageManager, m_disableCount, 0x24);
CHECK_OFFSETOF(MessageManager, m_currentPriority, 0x28);
CHECK_OFFSETOF(MessageManager, m_drawEnabled, 0x2C);
CHECK_OFFSETOF(MessageManager, m_useCutsceneLayout, 0x2D);
CHECK_OFFSETOF(MessageManager, m_task, 0x30);

/* The branch that a message has for the missions of a type: the number of the type itself, and so
 * -1 for Mission::Type::None (name inferred). */
int GetMessageBranch(Mission::Type::Id missionType);

#endif
