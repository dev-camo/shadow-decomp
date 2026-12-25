#ifndef GAME_UNKMANAGER_80109D64_H
#define GAME_UNKMANAGER_80109D64_H

#include "Game/Singleton.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

class MessageTask;
class TMessageDisp;

/* A queued message (placeholder name). id and branch are EntryMessage's arguments, index runs from
 * its last argument up to 35 (name inferred); fn_801FAAC8 compares 1000 times id plus 100 times
 * branch with the id it is given. */
struct UnkMessageRequest_801FAF00 {
    /* 0x0 */ s32 id;
    /* 0x4 */ s32 branch;
    /* 0x8 */ s32 index;
};
CHECK_SIZEOF(UnkMessageRequest_801FAF00, 0xC);

/* The hint message manager (placeholder name after its accessor, USA (GUPE8P) 0x80109D64; the class
 * has no RTTI). Its constructor (0x801FB180) constructs the vector and the weak pointer, then calls
 * 0x801FBDA8 with 0x40, whose error message is "vector::reserve length error". Its destructor
 * (0x80109DD0) only destroys the weak pointer and the vector. The HINTRING gadget passes it to
 * EntryMessage and fn_801FAAC8. */
class UnkManager_80109D64 : public Sonicteam::System::Singleton<UnkManager_80109D64> {
  public:
    UnkManager_80109D64();

    /* For an id of 0 or more: false when id equals 1000 times the manager's word at 0x14 plus 100
     * times its word at 0x18, or the same sum of one of its queued records, and true otherwise. For
     * a negative id: true when fn_801FABD4 returns false (behaviour inferred from its body). */
    bool fn_801FAAC8(int id);
    /* Switch the messages off and on again: while Disable has been called more often than Enable,
     * EntryMessageRandom and EntryMessage queue nothing. Bosses and events that are to speak all
     * the same call Enable, EntryMessage and Disable in this order. The North American Xbox release
     * prints "message Disable ... %d -> %d" and "message Enable ... %d -> %d", in Japanese, with
     * the count (0x58790 and 0x587C0), and in Enable "the numbers do not fit" when the count is not
     * above 0 (names inferred from these texts). */
    void Enable();
    void Disable();
    /* Clears the queue, stops the current voice and resets the message ID (inferred). */
    void fn_801FABE4();
    /* Queues a message with an index drawn at random. The North American Xbox release prints the
     * function's name with the id (0x59140). Returns -1 at once while the messages are disabled.
     * Counts consecutive entries in branch zero from index zero. Returns -1 if no display
     * is available, the count is zero or 36, or entry zero has lower priority than the
     * current message. Otherwise it queues the index fn_8040EA90 chooses from that count
     * and returns 1000 times id. The only caller ignores the result and passes 1 for the
     * unused arg2. The return type is inferred. */
    int EntryMessageRandom(int id, int arg2);
    /* Queues a message. The North American Xbox release prints the function's name with the id and
     * the branch (0x59010, where the branch is spelt "brunch"). Returns -1 at once while the
     * messages are disabled. When a display is available it also returns -1 if entry
     * zero of that branch is missing or has lower priority than the current message.
     * An expired weak pointer skips this check. On success it clears the queue and adds
     * indices from index through 35. HINTRING passes the result, 1000 times id plus
     * 100 times branch, to fn_801FAAC8. The game ignores arg3. */
    int EntryMessage(int id, int branch, int arg3, int index);
    /* Marks the manager's MessageTask finished (flag 0x01) and forgets it when there is one, then
     * resets the manager's weak pointer (behaviour from its body). */
    void fn_801FAFFC();
    /* Calls fn_801FAFFC, stores data in the manager's weak pointer, creates a MessageTask in
     * RenderLevel_SpriteFront and resets the manager's state words (behaviour from its body; the
     * parameter type follows the weak_ptr copy assignment it calls). */
    void fn_801FB0BC(const boost::weak_ptr<TMessageDisp> &data);

    /* 0x00 */ std::vector<UnkMessageRequest_801FAF00> field_0x0;
    /* EntryMessage locks this pointer to check the priority with FindEntry (type inferred). */
    /* 0x0C */ boost::weak_ptr<TMessageDisp> field_0xC;
    /* The three words of the record MessageTask shows; -1 in field_0x14 when none is shown.
     * fn_801FAAC8 compares ids with 1000 times field_0x14 plus 100 times field_0x18. */
    /* 0x14 */ s32 field_0x14;
    /* 0x18 */ s32 field_0x18;
    /* 0x1C */ s32 field_0x1C;
    /* The id fn_801FABE4 and MessageTask pass to AudioManager::StopSerif, and MessageTask's last id
     * for AudioManager::PlaySerif (-1 after fn_801FB0BC). */
    /* 0x20 */ s32 field_0x20;
    /* How often Disable has been called without an Enable; EntryMessageRandom and EntryMessage
     * return -1 when it is not 0 (name inferred). */
    /* 0x24 */ s32 m_disableCount;
    /* Current priority. EntryMessage rejects an entry with a lower priority. */
    /* 0x28 */ s32 field_0x28;
    /* MessageTask and StageAction::FlashbackAction enable drawing here. When the flag
     * is clear MessageTask uses FindEntry and reads the voice ID directly. */
    /* 0x2C */ u8 field_0x2C;
    /* While it is set, MessageTask uses the third row of its placement table (meaning unknown).
     * StageAction::FlashbackAction::FlashbackAction sets it to 1, and its destructor and
     * fn_801FB0BC clear it. */
    /* 0x2D */ u8 field_0x2D;
    /* The task fn_801FB0BC creates; fn_801FAFFC marks it finished (flag 0x01) and clears this
     * pointer. */
    /* 0x30 */ MessageTask *field_0x30;
    /* The size is the extent of the static object in .bss (0x8057FA58-0x8057FA90 in the USA build);
     * whether its last bytes are padding is not established. */
    /* 0x34 */ u8 field_0x34[0x38 - 0x34];

  private:
    /* Copying has not been recovered. */
    UnkManager_80109D64(const UnkManager_80109D64 &);
    UnkManager_80109D64 &operator=(const UnkManager_80109D64 &);
};
CHECK_SIZEOF(UnkManager_80109D64, 0x38);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x14, 0x14);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x18, 0x18);
CHECK_OFFSETOF(UnkManager_80109D64, m_disableCount, 0x24);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x28, 0x28);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x2C, 0x2C);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x2D, 0x2D);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x30, 0x30);

#endif
