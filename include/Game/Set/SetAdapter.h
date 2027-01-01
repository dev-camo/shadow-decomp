#ifndef GAME_SET_SETADAPTER_H
#define GAME_SET_SETADAPTER_H

#include "Game/Math/Geometry.h"
#include "rw/rwcore.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class CharInfo;
class SetAdapterState;
class Task;

struct SetAdapterRecord;

/* The object that connects a record of the set data with its gadget: the gadget registers with it
 * and keeps it as its owner. The North American Xbox release names the class in messages of the
 * functions at 0x2589E0 and 0x258D70, the counterparts of MarkError and SendCommand; MarkError is
 * the name that the first of these messages gives, all other function names are inferred.
 * SetDataControl's constructor (USA (GUPE8P) 0x800CB08C) allocates 0x800 of these 0x20-byte
 * adapters, constructed by 0x800CB1F0 and destroyed by 0x800CB03C, and gives each one of its
 * records. Every function that uses the record needs m_record to be set and does not test it. */
class SetAdapter {
  public:
    /* The bits of a record's flags (names inferred from the code that sets and tests them). */
    enum Flag {
        /* The set data creates the object once the camera is within its range. */
        FLAG_ACTIVE = 0x1,
        /* The object exists: its task is attached, and the set data creates no other one. */
        FLAG_HAS_TASK = 0x2,
        /* The object has to remove itself (MustFinish). A restart and a continue set it. */
        FLAG_FINISH = 0x4,
        /* The record gets FLAG_SAVED when the player saves (SetDataControl::Save). */
        FLAG_KEEP_STATE = 0x8,
        /* The next update gives the record its initial flags and makes it active. */
        FLAG_REACTIVATE = 0x40,
        /* The record has changed since the object read it (IsChanged). */
        FLAG_CHANGED = 0x100,
        /* A continue leaves the record and the adapter state as they are
         * (SetDataControl::Continue). */
        FLAG_SAVED = 0x200,
        /* A continue leaves the record inactive. */
        FLAG_INACTIVE_ON_CONTINUE = 0x400,
        /* The object is within range at any distance. */
        FLAG_ALWAYS_IN_RANGE = 0x800,
        /* The set file that the record comes from: the common one of the stage, the one of its
         * normal or hard mode, or stgXXXX_ds1.dat. SetManager::Load sets the last three; the
         * records of the common files have the first themselves (all 10,238 of the North American
         * Xbox release). A suspension finishes the objects that lack FLAG_DS1_SET. */
        FLAG_COMMON_SET = 0x1000,
        FLAG_NORMAL_SET = 0x2000,
        FLAG_HARD_SET = 0x4000,
        FLAG_DS1_SET = 0x8000,
        /* The record gets FLAG_REACTIVATE once the camera has left the object's range. */
        FLAG_REACTIVATE_OUT_OF_RANGE = 0x10000,
        /* The set data does not create the object until it is woken up (SetControl::Wakeup) or
         * generated. */
        FLAG_ASLEEP = 0x20000,
        /* A SetGenerator creates the object: it looks for the adapter with its com id and this
         * bit. */
        FLAG_GENERATOR_TARGET = 0x40000,
        /* The object is within range at any distance until it is created. No code sets it. */
        FLAG_IN_RANGE_ONCE = 0x80000,
        /* In initialFlags: the parameters belong to the record alone, so DetachTask frees them when
         * it gives them up, and SetDataControl::Unload frees them with the set data. No code
         * sets it. */
        FLAG_OWNS_PARAMETERS = 0x200000,
        /* A bit with a meaning of its own for each type: a set file asks a Coaster to fade in with
         * it, for example, and a SavePoint sets it when it has been used. */
        FLAG_TYPE_SPECIFIC = 0x400000,
        /* The next update gives the record its initial flags and makes it active, no longer
         * asleep. */
        FLAG_WAKE_UP = 0x800000,
        /* The score for healing the enemy has been given. */
        FLAG_RECOVERY_SCORED = 0x1000000,
        /* A continue gives the record its initial flags but leaves the adapter state. */
        FLAG_KEEP_STATE_ON_CONTINUE = 0x2000000,
        /* GetParams or SetParams was called with a wrong size, or MarkError was called. */
        FLAG_ERROR = 0x20000000,
        /* DetachTask deletes the adapter state and gives up the parameters. No code sets it. */
        FLAG_RELEASE_ON_DETACH = 0x40000000
    };

    /* Sets m_record, m_prev, m_next, m_task and m_adapterState to null and m_typeIndex to -1
     * (0x800CB1F0). */
    SetAdapter();
    ~SetAdapter();

    /* Copy the record's position and its angles, converted from degrees to radians. */
    void GetPosition(Vector3 *position);
    void GetRotation(Angle3 *rotation);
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

    /* Copies the record's parameters to params and clears FLAG_ERROR when their size equals size;
     * otherwise only sets FLAG_ERROR. */
    void GetParams(void *params, int size);
    /* The writing counterpart: copies params over the record's parameters when their size equals
     * size, with the same effect on FLAG_ERROR. */
    void SetParams(const void *params, int size);
    /* Returns the record's parameters themselves, or null when the object's type has no parameter
     * table or the record no parameters. Unchecked: m_typeIndex must index g_gadgetTypeInfos, and
     * the entry must not be null. */
    void *GetParamBlock();

    /* Copy the record's flags, set or clear the bits given in them, and test whether they have all
     * of the bits given (see Flag). */
    void GetFlags(u32 *flags);
    void SetFlags(u32 bits);
    void ClearFlags(u32 bits);
    bool TestFlags(u32 bits);
    /* Copies the record's initialFlags. */
    void GetInitialFlags(u32 *flags);
    /* Sets FLAG_ERROR. */
    void MarkError();

    /* Register the object's task when it is constructed, and release it when it is destroyed.
     * AttachTask sets FLAG_HAS_TASK, and both clear FLAG_FINISH. DetachTask also clears m_charInfo
     * and, when the record has FLAG_RELEASE_ON_DETACH, deletes m_adapterState and gives up the
     * parameters. */
    void AttachTask(Task *task);
    void DetachTask();

    /* Clears FLAG_ACTIVE, detaches the task and takes the adapter out of the list of its com id.
     * Gadgets call it when their object is gone, before they finish. */
    void Deactivate();
    /* Deactivate, after KeepState. */
    void DeactivateAndKeepState();
    /* Deactivate, after setting FLAG_REACTIVATE_OUT_OF_RANGE. */
    void DeactivateUntilOutOfRange();
    /* Sets FLAG_KEEP_STATE. */
    void KeepState();
    /* Returns whether the record has neither FLAG_ACTIVE nor FLAG_REACTIVATE_OUT_OF_RANGE. */
    bool IsDeactivated();

    /* Returns whether the object has to remove itself: when the record has FLAG_FINISH, or during a
     * suspension (SuspendSetAdapters) when it lacks FLAG_DS1_SET. */
    bool MustFinish();
    /* Returns whether no camera is closer than 100 times the record's range plus 50
     * (GadgetUtility::IsFarFromCameras, which also tests the second camera while the screen is
     * split); false when the record has FLAG_ALWAYS_IN_RANGE. */
    bool IsOutOfRange();

    /* Always false in this build. Objects read their record again when it and IsChanged are true,
     * and a boss stands still while it is true, so it seems to ask for an editor at work. */
    bool IsEditing();
    /* Returns whether the record has FLAG_CHANGED; the object clears it with ClearChanged after
     * reading the record. */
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
     * SetDataControl::BuildAdapterList builds an id's list from the adapters whose record is
     * active, and SetDataControl::RemoveAdapter unlinks an adapter. The first adapter's m_prev
     * holds the last one, and m_prev is null while the adapter is in no list (names inferred). */
    /* 0x04 */ SetAdapter *m_prev;
    /* 0x08 */ SetAdapter *m_next;
    /* The task registered with AttachTask. */
    /* 0x0C */ Task *m_task;
    /* The index of the object's type in g_gadgetTypeInfos, or -1 (SetDataControl::SetUpSetAdapter
     * stores it; name inferred). */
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

/* The suspension that SetAdapter::MustFinish tests, bit 0 of a flag word that all adapters share:
 * an event sets it when it starts and clears it when it ends. The last two clear the whole word
 * when a stage's set data is unloaded and before it is loaded (names inferred; Suspend, Resume,
 * Unload and Load of SetManager call them). */
void SuspendSetAdapters();
void ResumeSetAdapters();
void FinalizeSetAdapterFlags();
void InitializeSetAdapterFlags();

/* The adapter's record in the set data (class and member names inferred from the accessors).
 * SetDataControl's constructor (USA (GUPE8P) 0x800CB08C) allocates 0x800 of these 0x2C-byte records
 * and constructs them with 0x800CB1B0. */
struct SetAdapterRecord {
    /* Zeroes every member (0x800CB1B0). */
    SetAdapterRecord();

    /* Whether the record is active: SetDataControl::BuildAdapterList lists only the adapters of
     * active records.
     *
     * Matching workaround: the function and its name are inferred, because no release has a copy.
     * In USA (GUPE8P) BuildAdapterList stays a call in both forms of SetDataControl::Update and in
     * BuildAdapterLists (0x800CA73C, 0x800CA914 and 0x800CAAE4, for example), so it contains a call
     * that could be expanded as well. An ordinary function is ruled out: the PS2 release
     * (SLUS-21261) keeps the calls of those and has none there (0x2D9E40). Revisit when a release
     * with a copy turns up. */
    bool IsActive() const {
        return flags & SetAdapter::FLAG_ACTIVE;
    }

    /* The two vectors are not Vector3s: in the PS2 release, where a Vector3 takes 16 aligned bytes,
     * the members have the same offsets (0x2DA6C0). */
    /* 0x00 */ RwV3d position;
    /* In degrees; GetRotation converts them to radians. */
    /* 0x0C */ RwV3d rotation;
    /* Bits of SetAdapter::Flag. */
    /* 0x18 */ u32 flags;
    /* The flags at the start of the stage, as the set files give them: a restart and a continue
     * copy them to flags (SetDataControl::Restart and SetDataControl::Continue). */
    /* 0x1C */ u32 initialFlags;
    /* The number that setid.bin and the type table (GadgetTypeInfo::id) use for the object's
     * type. */
    /* 0x20 */ u16 kind;
    /* The number that switches and the objects they work on share. The game's own word for it is
     * ComId: SetGenerator and BAGunShip have a parameter of this name, and CandleStick has
     * SAME_COMID_SWITCH_NUM. */
    /* 0x22 */ u8 comId;
    /* Times 100.0f, the distance from the camera within which the set data creates the object
     * (SetDataControl::IsInRange). */
    /* 0x23 */ u8 range;
    /* 0x24 */ int parameterSize;
    /* 0x28 */ void *parameters;
};
CHECK_SIZEOF(SetAdapterRecord, 0x2C);

#endif
