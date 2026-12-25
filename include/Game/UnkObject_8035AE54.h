#ifndef GAME_UNKOBJECT_8035AE54_H
#define GAME_UNKOBJECT_8035AE54_H

#include "Game/UnkObject_802E472C.h"
#include "layout_check.h"
#include <dolphin/types.h>

/* The load that SaveCycle::Load::Phase runs (placeholder name after its constructor, USA (GUPE8P)
 * 0x8035AE54). It runs a nested save cycle in mode 8 (SaveCycle::CheckModule::Phase), shows
 * messages through fn_802E58B4 and fn_802E585C and starts the memory-card task's read, delete and
 * format requests (TMemoryCardCtrl::Req_Read, Req_Delete and Req_Format). Member and method names
 * are inferred. */
class UnkObject_8035AE54 {
  public:
    UnkObject_8035AE54();
    /* Destroys the nested cycle. Declared in the class: the original keeps
     * checked_delete<UnkObject_8035AE54> out of line (USA 0x8035A520) and expands this body
     * there. */
    ~UnkObject_8035AE54() {
        if (m_cycle != 0) {
            delete m_cycle;
            m_cycle = 0;
        }
    }

    /* Enters a state and clears field_0x14 (name inferred). The calls of it keep fn_8035AD44 out of
     * line in Update; the PS2 release (SLUS-21261) expands fn_8035AD44 there and calls its copy of
     * this member, 0x607550, which only stores the state. It does not clear field_0x14 behind those
     * calls either (0x6071CC, 0x6071DC), and here a member that only stores the state, with
     * field_0x14 cleared behind each call, gives the same code. The copy stores one byte, so the
     * states are an enumeration, whose values have no names yet. */
    void SetState(int state) {
        m_state = state;
        field_0x14 = 0.0f;
    }

    /* Steps the load and returns false when it has finished (name inferred). Without a
     * memory-card task it returns false at once. State 18 sets g_gameState.optionFlags.canSave and
     * the save cycle's byte (fn_802E478C(true)), and state 19 clears the latter; both end the
     * load. */
    bool Update();
    /* Copies words of the loaded save data's first half (UnkObject_800BB74C) to g_gameState and
     * the options it holds to their setters, passes the name of the BGM that is playing back to the
     * audio manager, then copies the first half to the second. Does not read this. */
    void fn_8035A5CC();
    /* Steps the nested cycle; when it has ended, moves to field_0x4 if fn_802E4774 returned
     * field_0x10, otherwise to field_0x8. Called only in state 2, which nothing in this file
     * enters; the constructor does not set the three words it reads (portable builds clear them).
     * Requires m_cycle to be non-null. */
    void fn_8035AD44();
    /* Moves to state when message id is answered with 2. */
    void fn_8035ACEC(int id, int state);
    /* Moves to state1, state2 or state3 when message id is answered with 1, 2 or 3. */
    void fn_8035ADB8(int id, int state1, int state2, int state3);
    /* The object's part of SaveCycle::Load::Phase::fn_802E4794 (name inferred from that caller).
     * Matching workaround: the empty inline member is inferred, as for
     * UnkObject_8035A408::fn_802E4794: the phase calls its scoped_ptr's 8-byte accessor out of
     * line (USA 0x8035A41C calls 0x8035A440) and discards the result. Revisit if the member's
     * original body or name is found. */
    void fn_802E4794() {}

    /* 0x00 */ int m_state; /* 0 to 19; the constructor starts at 0 */
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ UnkObject_802E472C *m_cycle; /* the nested cycle (mode 8), or null */
    /* 0x10 */ u32 field_0x10;
    /* Cleared with every state change; not read in this file (meaning unknown). */
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(UnkObject_8035AE54, 0x18);

#endif
