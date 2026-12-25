#ifndef GAME_UNKOBJECT_8035A408_H
#define GAME_UNKOBJECT_8035A408_H

#include "Game/UnkObject_802E472C.h"
#include "layout_check.h"
#include <dolphin/types.h>

/* The memory-card check that SaveCycle::Check::Phase runs (placeholder name after its constructor,
 * USA (GUPE8P) 0x8035A408). It shows messages through fn_802E58B4 and fn_802E585C, starts the
 * memory-card task's format, create, read and delete requests (TMemoryCardCtrl::Req_Format,
 * Req_Create, Req_Read and Req_Delete) and runs a nested save cycle in mode 8
 * (SaveCycle::CheckModule::Phase). Member and method names are inferred. */
class UnkObject_8035A408 {
  public:
    UnkObject_8035A408();
    /* Destroys the nested cycle. Declared in the class: the original keeps
     * checked_delete<UnkObject_8035A408> out of line (USA 0x80359B1C) and expands this body
     * there. */
    ~UnkObject_8035A408() {
        if (m_cycle != 0) {
            delete m_cycle;
            m_cycle = 0;
        }
    }

    /* Enters a state (name inferred). The calls of it keep fn_8035A320 out of line in Update; the
     * PS2 release (SLUS-21261) expands fn_8035A320 there and calls its copy of this member,
     * 0x6121F0. That copy stores one byte, so the states are an enumeration, whose values have no
     * names yet. */
    void SetState(int state) {
        m_state = state;
    }

    /* Steps the check and returns false when it has finished (name inferred). Without a
     * memory-card task it returns false at once. State 22 sets the save cycle's byte
     * (fn_802E478C(true)) and state 23 clears it; both end the check. USA (GUPE8P) and Japan
     * (GUPJ8P) wait in state 22 until message 0x28 is answered with 2; PAL (GUPP8P) waits for that
     * answer in state 0 instead, before the check starts. */
    bool Update();
    /* Copies words of the save data's first half (UnkObject_800BB74C) to lbl_8057D6A0 and the
     * options it holds to their setters, then copies the first half to the second. Does not read
     * this. */
    void fn_80359BC8();
    /* Moves to state when message id is answered with 2. */
    void fn_8035A2D0(int id, int state);
    /* Steps the nested cycle; when it has ended, moves to field_0x4 if fn_802E4774 returned
     * field_0x10, otherwise to field_0x8. Called only in state 3, which nothing in this file
     * enters; the constructor does not set the three words it reads (portable builds clear them).
     * Requires m_cycle to be non-null. */
    void fn_8035A320();
    /* The object's part of SaveCycle::Check::Phase::fn_802E4794 (name inferred from that caller).
     * Matching workaround: the empty inline member is inferred. The phase calls its scoped_ptr's
     * 8-byte accessor out of line (USA 0x80359A18 calls 0x80359A3C) and discards the result.
     * Measured: calling an empty inline member through operator-> gives that call; the statements
     * field_0x8.get(), field_0x8.operator->(), *field_0x8 and field_0x8.operator*() are removed.
     * Which of the identical accessors the original called is inferred (operator->). Load::Phase
     * and Save::Phase have the same call (USA 0x8035A41C, 0x8035AE64). Revisit if the member's
     * original body or name is found. */
    void fn_802E4794() {}
    /* Moves to state1, state2 or state3 when message id is answered with 1, 2 or 3. */
    void fn_8035A384(int id, int state1, int state2, int state3);

    /* 0x00 */ int m_state; /* 0 to 23; the constructor starts at 1 (PAL: 0) */
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ UnkObject_802E472C *m_cycle; /* the nested cycle (mode 8), or null */
    /* 0x10 */ u32 field_0x10;
};
CHECK_SIZEOF(UnkObject_8035A408, 0x14);

#endif
