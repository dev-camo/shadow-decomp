#ifndef GAME_UNKOBJECT_8035B9FC_H
#define GAME_UNKOBJECT_8035B9FC_H

#include "Game/UnkObject_802E472C.h"
#include "layout_check.h"
#include <dolphin/types.h>

/* The save that SaveCycle::Save::Phase runs (placeholder name after its constructor, USA (GUPE8P)
 * 0x8035B9FC). It first asks about settings that changed since the last save (fn_8035B014), then
 * runs a nested save cycle in mode 8 (SaveCycle::CheckModule::Phase), shows messages through
 * fn_802E58B4 and fn_802E585C and starts the memory-card task's format, create, delete and write
 * requests (TMemoryCardCtrl::Req_Format, Req_Create, Req_Delete and Req_Write). Member and method
 * names are inferred. */
class UnkObject_8035B9FC {
  public:
    UnkObject_8035B9FC();
    /* Destroys the nested cycle. Declared in the class: the original keeps
     * checked_delete<UnkObject_8035B9FC> out of line (USA 0x8035AF68) and expands this body
     * there. */
    ~UnkObject_8035B9FC() {
        if (m_cycle != 0) {
            delete m_cycle;
            m_cycle = 0;
        }
    }

    /* Enters a state (name inferred). The calls of it keep fn_8035B914 out of line in Update; the
     * PS2 release (SLUS-21261) expands fn_8035B914 there and calls its copy of this member,
     * 0x608570. That copy stores one byte, so the states are an enumeration, whose values have no
     * names yet. */
    void SetState(int state) {
        m_state = state;
    }

    /* Steps the save and returns false when it has finished (name inferred). Without a
     * memory-card task it returns false at once. State 23 sets g_gameState.optionFlags.canSave and
     * the save cycle's byte (fn_802E478C(true)), and state 24 clears both; both end the save. */
    bool Update();
    /* Steps the nested cycle; when it has ended, moves to field_0x4 if fn_802E4774 returned
     * field_0x10, otherwise to field_0x8. Called only in state 3, which nothing in this file
     * enters; the constructor does not set the three words it reads (portable builds clear them).
     * Requires m_cycle to be non-null. */
    void fn_8035B914();
    /* Moves to state1, state2 or state3 when message id is answered with 1, 2 or 3. */
    void fn_8035B978(int id, int state1, int state2, int state3);
    /* Compares settings of the save data's first half (UnkObject_800BB74C) with its second half
     * and, for the first that differs, shows its message; when it is answered with 2, marks the
     * setting in the second half. Returns true when a message was shown, false when nothing differs
     * (behaviour from its body; meaning of the settings unknown). Does not read this. */
    bool fn_8035B014();
    /* The object's part of SaveCycle::Save::Phase::fn_802E4794 (name inferred from that caller).
     * Matching workaround: the empty inline member is inferred, as for
     * UnkObject_8035A408::fn_802E4794: the phase calls its scoped_ptr's 8-byte accessor out of
     * line (USA 0x8035AE64 calls 0x8035AE88) and discards the result. Revisit if the member's
     * original body or name is found. */
    void fn_802E4794() {}

    /* 0x00 */ int m_state; /* 0 to 24; the constructor starts at 0 */
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ UnkObject_802E472C *m_cycle; /* the nested cycle (mode 8), or null */
    /* 0x10 */ u32 field_0x10;
};
CHECK_SIZEOF(UnkObject_8035B9FC, 0x14);

#endif
