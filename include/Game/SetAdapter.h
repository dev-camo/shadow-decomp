#ifndef GAME_SETADAPTER_H
#define GAME_SETADAPTER_H

#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class SetAdapterState;
class Task;

/* The adapter's record in the set data (placeholder name); member names inferred from the
 * accessors. SetDataControl's constructor (USA (GUPE8P) 0x800CB08C) allocates 0x800 of these
 * 0x2C-byte records and constructs them with 0x800CB1B0. */
struct UnkOwnerRecord_800C9D24 {
    /* Zeroes every member (0x800CB1B0). */
    UnkOwnerRecord_800C9D24();

    /* Whether the record is active: fn_800CAA3C lists only the owners of active records.
     *
     * Matching workaround: the function and its name are inferred, because no release has a copy.
     * In USA (GUPE8P) fn_800CAA3C stays a call in fn_800CA644, fn_800CA820 and fn_800CAAC4
     * (0x800CA73C, 0x800CA914 and 0x800CAAE4, for example), so it contains a call that could be
     * expanded as well. An ordinary function is ruled out: the PS2 release (SLUS-21261) keeps the
     * calls of those and has none there (0x2D9E40). Revisit when a release with a copy turns up. */
    bool IsActive() const {
        return flags & 1;
    }

    /* 0x00 */ Vector3 position;
    /* 0x0C */ UnkRotation3 rotation; /* degrees; fn_800C9ED4 converts them to radians */
    /* Bit 0x20000000 is the error mark: fn_800C9690 sets it (the function at 0x2589E0 in the North
     * American Xbox release calls itself MarkError), and fn_800C9DBC and fn_800C9D68 set it when
     * the size of the parameters is wrong and clear it otherwise. */
    /* 0x18 */ u32 flags;
    /* When bit 0x40000000 of flags is set and the record has parameters, fn_800C9BE8 passes
     * parameters to fn_80049B34 and clears this word's bit 0x200000 only while that bit is set. */
    /* 0x1C */ u32 field_0x1C;
    /* 0x20 */ u16 kind;
    /* 0x22 */ u8 field_0x22;
    /* fn_800C9938, fn_800C996C and fn_800C9E18 multiply it by 100.0f. */
    /* 0x23 */ u8 field_0x23;
    /* 0x24 */ int parameterSize;
    /* 0x28 */ void *parameters;
};
CHECK_SIZEOF(UnkOwnerRecord_800C9D24, 0x2C);

/* The object that connects a record of the set data with its gadget: the gadget registers with it
 * and keeps it as its owner. The North American Xbox release names the class in messages of the
 * functions at 0x2589E0 and 0x258D70, the counterparts of fn_800C9690 and fn_800C973C.
 * SetDataControl's constructor (0x800CB08C) allocates 0x800 of these 0x20-byte adapters,
 * constructed by 0x800CB1F0 and destroyed by 0x800CB03C, and gives each one of its records. */
class SetAdapter {
  public:
    /* Sets m_record, m_prev, m_next, m_task and m_adapterState to null and field_0x10 to -1
     * (0x800CB1F0). */
    SetAdapter();
    ~SetAdapter();

    /* 0x00 */ UnkOwnerRecord_800C9D24 *m_record;
    /* Links in the per-id lists (SetDataControl::m_lists), indexed by the record's field_0x22:
     * fn_800CAA3C builds an id's list from the adapters whose record has bit 0x1 of its flags set,
     * and fn_800CA9C8 unlinks an adapter. The first adapter's m_prev holds the last one, and m_prev
     * is null while the adapter is in no list (names inferred). */
    /* 0x04 */ SetAdapter *m_prev;
    /* 0x08 */ SetAdapter *m_next;
    /* The task registered with fn_800C9CD0 (name inferred). */
    /* 0x0C */ Task *m_task;
    /* fn_800C9D30 reads the type descriptor at this index of lbl_8052B080; fn_800C99EC sets it to
     * -1. */
    /* 0x10 */ int field_0x10;
    /* The object that fn_800C9930 stores here, a SetAdapterState or a class derived from it (the
     * Chao gadget reads it back with dynamic_cast, CityGadget without a check; name inferred). */
    /* 0x14 */ SetAdapterState *m_adapterState;
    /* fn_800C973C sends commands to it (name inferred). */
    /* 0x18 */ boost::weak_ptr<CharInfo> m_charInfo;

  private:
    /* Safeguards: fn_800C9894, fn_800C99EC and fn_800C9BE8 delete m_adapterState, and m_prev and
     * m_next link the adapter into SetDataControl::m_lists, so a memberwise copy would share the
     * adapter state and the list position. */
    SetAdapter(const SetAdapter &);
    SetAdapter &operator=(const SetAdapter &);
};
CHECK_OFFSETOF(SetAdapter, m_adapterState, 0x14);
CHECK_OFFSETOF(SetAdapter, m_next, 0x8);
CHECK_SIZEOF(SetAdapter, 0x20);

#endif
