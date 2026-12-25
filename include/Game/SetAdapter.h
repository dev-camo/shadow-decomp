#ifndef GAME_SETADAPTER_H
#define GAME_SETADAPTER_H

#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class CharInfo;
class SetAdapterState;
class Task;

/* The adapter's record in the set data (class and member names inferred from the accessors).
 * SetDataControl's constructor (USA (GUPE8P) 0x800CB08C) allocates 0x800 of these 0x2C-byte records
 * and constructs them with 0x800CB1B0. */
struct SetAdapterRecord {
    /* Zeroes every member (0x800CB1B0). */
    SetAdapterRecord();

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
    /* 0x0C */ UnkRotation3 rotation; /* degrees; GetRotation converts them to radians */
    /* Bit 0x1: the set data creates the object; bit 0x2: the object exists; bit 0x4: it has to
     * remove itself; bit 0x20000000: the error mark, which GetParams and SetParams set when the
     * size of the parameters is wrong and clear otherwise. */
    /* 0x18 */ u32 flags;
    /* The flags at the start of the stage, as the set files give them: a restart and a continue
     * copy them to flags (0x800CA1E0, 0x800CA0CC). Bit 0x200000 says that DetachTask has to free
     * the parameters; it clears the bit then. */
    /* 0x1C */ u32 initialFlags;
    /* The number that setid.bin and the type table (GadgetTypeInfo::id) use for the object's
     * type. */
    /* 0x20 */ u16 kind;
    /* The number that switches and the objects they work on share. The game's own word for it is
     * ComId: SetGenerator and BAGunShip have a parameter of this name, and CandleStick has
     * SAME_COMID_SWITCH_NUM. */
    /* 0x22 */ u8 comId;
    /* Times 100.0f, the distance from the camera within which the set data creates the object
     * (0x800CA588). */
    /* 0x23 */ u8 range;
    /* 0x24 */ int parameterSize;
    /* 0x28 */ void *parameters;
};
CHECK_SIZEOF(SetAdapterRecord, 0x2C);

/* The object that connects a record of the set data with its gadget: the gadget registers with it
 * and keeps it as its owner. The North American Xbox release names the class in messages of the
 * functions at 0x2589E0 and 0x258D70, the counterparts of MarkError and SendCommand; MarkError is
 * the name that the first of these messages gives, all other function names are inferred.
 * SetDataControl's constructor (0x800CB08C) allocates 0x800 of these 0x20-byte adapters,
 * constructed by 0x800CB1F0 and destroyed by 0x800CB03C, and gives each one of its records. Every
 * function that uses the record needs m_record to be set and does not test it. */
class SetAdapter {
  public:
    /* Sets m_record, m_prev, m_next, m_task and m_adapterState to null and m_typeIndex to -1
     * (0x800CB1F0). */
    SetAdapter();
    ~SetAdapter();

    /* Copy the record's position and its angles, converted from degrees to radians. */
    void GetPosition(Vector3 *position);
    void GetRotation(UnkRotation3 *rotation);
    /* Copy the record's com id, as a byte or widened to a word. */
    void GetComId(u8 *value);
    void GetComId(s32 *value);
    /* Returns the record's kind. */
    u16 GetKind();
    /* Stores 100 times the record's range in *value. */
    void GetRange(float *value);
    /* Returns 100 times the record's range plus 100, the distance beyond which objects that move
     * away from their place remove themselves (Coaster, Monster, vehicles and bombs). */
    float GetRangeWithMargin();

    /* Copies the record's parameters to params when their size equals size; otherwise sets the
     * error mark (see SetAdapterRecord::flags). */
    void GetParams(void *params, int size);
    /* The writing counterpart: copies size bytes of params over the record's parameters when their
     * size equals size, and otherwise sets the error mark. */
    void SetParams(const void *params, int size);
    /* Returns the record's parameters themselves, or null when the object's type has no parameter
     * table or the record no parameters. Unchecked: m_typeIndex must index lbl_8052B080, and the
     * entry must not be null. */
    void *GetParamBlock();

    /* Copy the record's flags, set or clear the bits given in them, and test whether they have all
     * of the bits given. */
    void GetFlags(u32 *flags);
    void SetFlags(u32 bits);
    void ClearFlags(u32 bits);
    bool TestFlags(u32 bits);
    /* Copies the record's initialFlags. */
    void GetInitialFlags(u32 *flags);
    /* Sets the error mark, bit 0x20000000 of the record's flags. */
    void MarkError();

    /* Register the object's task when it is constructed, and release it when it is destroyed. While
     * the record's flags have bit 0x2, which AttachTask sets and DetachTask clears, the set data
     * creates no other object. DetachTask also clears m_charInfo and, when the flags have bit
     * 0x40000000, deletes m_adapterState and gives up the parameters. */
    void AttachTask(Task *task);
    void DetachTask();

    /* Clears bit 0x1 of the record's flags, without which the set data creates no object, detaches
     * the task and takes the adapter out of the list of its com id. Gadgets call it when their
     * object is gone, before they finish. */
    void Deactivate();
    /* Deactivate, after KeepState. */
    void DeactivateAndKeepState();
    /* Deactivate, after setting bit 0x10000 of the record's flags: the set data activates the
     * adapter again once the camera has left its range (0x800CA820). */
    void DeactivateUntilOutOfRange();
    /* Sets bit 0x8 of the record's flags. When the player saves, the set data turns it into bit
     * 0x200 (0x800CA098), and a continue leaves the flags and the state of such an adapter as they
     * are (0x800CA0CC). */
    void KeepState();
    /* Returns whether the adapter is not active and does not wait for the camera to leave its
     * range: neither bit 0x1 nor bit 0x10000 of the record's flags. */
    bool IsDeactivated();

    /* Returns whether the object has to remove itself: bit 0x4 of the record's flags, which a
     * restart and a continue set, or a suspension (SuspendSetAdapters) when the record lacks bit
     * 0x8000. */
    bool MustFinish();
    /* Returns whether no camera is closer than 100 times the record's range plus 50 (fn_80169BE4,
     * which also tests the second camera while the screen is split); false when the record's flags
     * have bit 0x800. */
    bool IsOutOfRange();

    /* Always false in this build. Objects read their record again when it and IsChanged are true,
     * and a boss stands still while it is true, so it seems to ask for an editor at work. */
    bool IsEditing();
    /* Bit 0x100 of the record's flags: the record has changed since the object read it. The object
     * clears it with ClearChanged after reading the record. */
    bool IsChanged();
    void ClearChanged();

    /* Stores state in m_adapterState without deleting the one before. */
    void SetState(SetAdapterState *state);
    /* Deletes m_adapterState and clears it. */
    void DeleteState();
    /* Stores charInfo in m_charInfo, as a weak pointer. */
    void SetCharInfo(boost::shared_ptr<CharInfo> charInfo);
    /* Passes command to m_charInfo while that object lives, and deletes command otherwise; does
     * nothing when command is null. */
    void SendCommand(CharCommand *command);

    /* Gives m_record, m_prev, m_next, m_task and m_typeIndex the values that the constructor gives
     * them, clears m_charInfo, and deletes and clears m_adapterState. */
    void Reset();

    /* 0x00 */ SetAdapterRecord *m_record;
    /* Links in the per-id lists (SetDataControl::m_lists), indexed by the record's comId:
     * fn_800CAA3C builds an id's list from the adapters whose record has bit 0x1 of its flags set,
     * and fn_800CA9C8 unlinks an adapter. The first adapter's m_prev holds the last one, and m_prev
     * is null while the adapter is in no list (names inferred). */
    /* 0x04 */ SetAdapter *m_prev;
    /* 0x08 */ SetAdapter *m_next;
    /* The task registered with AttachTask. */
    /* 0x0C */ Task *m_task;
    /* The index of the object's type in lbl_8052B080, or -1 (0x800CA2CC stores it; name
     * inferred). */
    /* 0x10 */ int m_typeIndex;
    /* The object that SetState stores here, a SetAdapterState or a class derived from it (the
     * Chao gadget reads it back with dynamic_cast, CityGadget without a check; name inferred). */
    /* 0x14 */ SetAdapterState *m_adapterState;
    /* The object that SendCommand passes commands to. */
    /* 0x18 */ boost::weak_ptr<CharInfo> m_charInfo;

  private:
    /* Safeguards: DeleteState, Reset and DetachTask delete m_adapterState, and m_prev and
     * m_next link the adapter into SetDataControl::m_lists, so a memberwise copy would share the
     * adapter state and the list position. */
    SetAdapter(const SetAdapter &);
    SetAdapter &operator=(const SetAdapter &);
};
CHECK_OFFSETOF(SetAdapter, m_adapterState, 0x14);
CHECK_OFFSETOF(SetAdapter, m_next, 0x8);
CHECK_SIZEOF(SetAdapter, 0x20);

#endif
