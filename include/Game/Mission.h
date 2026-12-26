#ifndef GAME_MISSION_H
#define GAME_MISSION_H

#include "Game/BasicMessage.h"
#include "Game/UnkMissionKind.h"
#include "Game/MissionType.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Mission {

/* Mission::Mission (class name from RTTI): the base of the mission classes, 0x40 bytes (the
 * mission factory at 0x8016B384 allocates 0x40 bytes for a plain Mission). Count and timer
 * missions derive from it virtually; as a virtual base it is followed by a 4-byte word at 0x40
 * that the derived constructors and destructors set and the this-adjusting thunks read. The
 * mission manager keeps each mission in a shared pointer to this class (fn_8016B844 converts a
 * TimerCountMission pointer to its Mission part for one), and gadgets look missions up through
 * fn_800740E4.
 *
 * Its virtual functions are named after their implementations here (vtable 0x8052B7C8, 16 slots);
 * their purpose is not established. The signatures are inferred from the implementations and
 * overrides noted. */
class Mission {
  public:
    /* Stores id in m_missionId and index as the mission's type and constructs the message manager
     * at 0x18 (fn_8016B328; the parameter names and types are inferred: the factory passes both
     * through, and the mission manager passes the index of the slot). */
    Mission(int id, int index);
    virtual ~Mission();
    /* Returns the mission's kind (an UnkMissionKind): MISSION_KIND_BASIC here, and each class that
     * MissionFactory creates returns its own. */
    virtual int fn_8016AF38();
    /* Returns 0 here and 1 for a TimerMission. This and fn_8016AA98 are defined in the class: the
     * linked copies (USA 0x8016AA90, 0x8016AA98) lie at the start of CountMission's code, where
     * that object emits its own copies of them for its vtable. */
    virtual int fn_8016AA90() {
        return 0;
    }
    /* Returns a float constant here and a TimerMission's float at 0x8. */
    virtual float fn_8016B228();
    /* Here, with which 0, whether the state at 0xC is 1, otherwise whether it is 2; a CountMission
     * returns its counter selected by which (0x18 for 0, otherwise 0x1C). */
    virtual int fn_8016B240(int which);
    /* Return 1 here; a CountMission returns its word at 0x8 and its m_FailureCount. */
    virtual int fn_8016B238();
    virtual int fn_8016B230();
    /* Empty here. A CountMission updates the counter that which selects, adding value (AddCount) or
     * storing it (SetCount):
     * - which 0: for a negative value the counter at 0x18 becomes 0 (storing) or the sum clamped to
     *   0 (adding), and nothing else happens; otherwise the counter is updated and passed to
     *   CountMessageManage::Update, and when it is at least its word at 0x8 fn_8016B2A4 is called
     *   on the Mission part;
     * - any other which: nothing happens while its m_FailureCount is 0; otherwise the counter at
     *   0x1C is updated, and when it is at least m_FailureCount fn_8016B270 is called on the
     *   Mission part. SetMaxCount sets the word at 0x8 or m_FailureCount. The North American Xbox
     *   release names the three functions of CountMission in messages (0x22D730, 0x22D7D0 and
     *   0x22D850). */
    virtual void AddCount(int value, int which);
    virtual void SetCount(int value, int which);
    virtual void SetMaxCount(int value, int which);
    /* Returns 0 here. */
    virtual int fn_8016B214();
    /* Empty here. */
    virtual void fn_8016B210();
    /* Empty here. A CountMission copies its counters to 0x20/0x24 (fn_8016AF40), copies them
     * back (fn_8016AF44) or sets both the counters and the copies from 0x10/0x14 (fn_8016AF48),
     * then makes the matching virtual call on its message manager, which is all a TimerMission
     * does. */
    virtual void fn_8016AF40();
    virtual void fn_8016AF44();
    virtual void fn_8016AF48();
    /* Empty here; a TimerMission passes g_gameState.clock.remainingTime to its message manager
     * (TimerMessageManage::Update) and may then call fn_8016B270. */
    virtual void fn_8016AA98() {}

    /* Declared as members (inferred): CountMission's SetCount and AddCount (USA 0x8016AB90,
     * 0x8016AC28) pass them their virtual base Mission pointer without the null test that
     * converting the this pointer to Mission * adds, as a member call on the Mission part does.
     *
     * Stores 1 in the word at 0xC and calls fn_8016B058 (behaviour inferred from its body). */
    void fn_8016B2A4();
    /* Unless the word at 0xC is 1, stores 2 there and calls fn_8016AF4C (behaviour inferred from
     * its body). */
    void fn_8016B270();
    /* The mission has failed: the E3 2005 prototype (G9SJ8P) prints "Mission Failed...
     * MissionId:[%d]" here (0x801B54F4). Returns at once when the running stage action is
     * StageAction::Dead. Otherwise passes MissionManager and MISSION_NORMAL to fn_8016DE3C when the
     * mission is the selected one, clears the byte at 0x14 and passes 2 to the message manager's
     * OnEvent. When the manager's byte at 0x29 is clear it also formats
     * "CsdFiles/MissionFailed%s" with the suffix that g_languageSuffixes holds for
     * g_gameState.languageSettings.language, passes that name to CreateCsdOneShot with "mf" and
     * "Hero" for a hero mission or "mf" and "Dark" for a dark one, and plays sound 0x1028. Last it
     * passes the manager to fn_8016D9D8. */
    void fn_8016AF4C();
    /* The mission is complete: the E3 2005 prototype prints "Mission Complete!!! MissionId:[%d]"
     * here (0x801B5540). Unless the running stage action is StageAction::Dead, passes 1 to the
     * message manager's OnEvent, then StageAction::Goal and false to fn_80175EEC of
     * UnkManager_80074470. */
    void fn_8016B058();
    /* Clear the words at 0xC and 0x10 and the bytes at 0x14 and 0x15 and rebuild the messages
     * (fn_8016B0AC), copy 0x10 and 0x15 back to 0xC and 0x14 and restore the messages
     * (fn_8016B110), or copy 0xC and 0x14 to 0x10 and 0x15 and save the messages (fn_8016B170);
     * each then makes the virtual call fn_8016AF48, fn_8016AF44 or fn_8016AF40 in that order.
     * fn_8016DEF4, fn_8016DF7C and fn_8016DFF8 call them on each non-null mission at 0x8, 0x10 and
     * 0x18 of MissionManager. */
    void fn_8016B0AC();
    void fn_8016B110();
    void fn_8016B170();
    /* Makes the virtual call fn_8016AA98 unless the word at 0xC is 1 or 2. MissionManager's
     * fn_8016D974 passes the task update delta time in dt; the current body does not read dt. */
    void fn_8016B1D0(float dt);

    /* Matching workaround: calling these inline accessors through the smart pointer (Field0xCEquals
     * as an if condition, possibly negated) leaves the smart pointer's operator-> out of line, as
     * in the original; a plain field access expands it in place. The original accessors are
     * unknown. Revisit when they are identified.
     *
     * Whether the word at 0xC equals value (name inferred; the gadgets test it against 1 and 2). */
    bool Field0xCEquals(int value) {
        return field_0xC == value;
    }

    /* Stores value in the byte at 0x14 (name inferred; its meaning is unknown). */
    void SetField0x14(u8 value) {
        field_0x14 = value;
    }

    /* Matching workaround: folderTargetWindow's fn_800BC0C0 reads these two fields through inline
     * accessors called on the smart pointer (GetField0x14 as an if condition, GetMissionId as a
     * switch operand). The original calls the smart pointer's operator-> out of line before each
     * read (the bl instructions at 0x800BC148 and 0x800BC15C in the USA release, 0x800BC4F4 and
     * 0x800BC508 in the Japanese one and 0x800BC530 and 0x800BC544 in the PAL one, to the copy at
     * 0x80073EA0, 0x80073F8C and 0x80073FC8); a plain field access expands operator-> in place. The
     * original accessors are unknown. Revisit when they are identified.
     *
     * The byte at 0x14 (name inferred; its meaning is unknown). */
    u8 GetField0x14() {
        return field_0x14;
    }

    /* Name inferred from the member. */
    int GetMissionId() {
        return m_missionId;
    }

    /* The constructor's id. fn_8016B058 and fn_8016AF4C print it in the E3 2005 prototype. */
    /* 0x04 */ int m_missionId;
    /* 0x08 */ MissionType m_type; /* name inferred */
    /* 0x0C: 0 at construction and after fn_8016B0AC; fn_8016B2A4 sets 1, fn_8016B270 sets 2 when it
     * is not 1, and fn_8016B110 restores it from 0x10. */
    /* 0x0C */ int field_0xC;
    /* 0x10 */ int field_0x10;
    /* 0x14 */ u8 field_0x14; /* a gadget stores 1 here */
    /* 0x15 */ u8 field_0x15;
    /* 0x18 */ BasicMessageManage field_0x18;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered (the destructor destroys the message manager at 0x18). */
    Mission(const Mission &);
    Mission &operator=(const Mission &);
};
CHECK_SIZEOF(Mission, 0x40);

} // namespace Mission

#endif
