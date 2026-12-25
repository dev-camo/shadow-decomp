#ifndef GAME_SETDATACONTROL_H
#define GAME_SETDATACONTROL_H

#include "Game/UnkBitFlags_80014E04.h"
#include "Game/SetAdapter.h"
#include "Game/WakeupByRangeEventArgs.h"
#include "Game/fn_800CB304.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct GadgetTypeInfo;

/* The data of a stage's set objects, which UnkOwnerManager_800C9B84 allocates: the records of the
 * loaded set files, one gadget owner per record, the per-id owner lists and the entries of
 * setid.bin. The class and Load, LoadBitTable and SetUpSetAdapter have their names from messages of
 * the North American Xbox release (0x472658-0x4726CF, for example "SetDataControl::Load : load %s",
 * passed on in 0x259D30), where the class's functions take the object in ecx and remove their own
 * arguments. The other functions are named after their addresses; what they do is taken from their
 * bodies. Member names are inferred from the functions that use them. Unchecked: every owner must
 * have its record (the constructor links them). */
class SetDataControl {
  public:
    enum { OWNER_COUNT = 0x800, LIST_COUNT = 0x100, PARAMETER_BUFFER_SIZE = 0x10000 };

    SetDataControl();
    ~SetDataControl();

    /* Calls callback with each owner whose record is active in its initial flags, and when
     * args->field_0x0 is not negative only those whose record's comId is its low byte; stops
     * when callback returns null. */
    void fn_800C9F68(UnkSetAdapterCallback_800CB47C callback, SetAdapterEventArgs *args);
    /* Clear and set bit 0 of m_flags. */
    void fn_800CA048();
    void fn_800CA070();
    /* Sets FLAG_SAVED of every record that has FLAG_KEEP_STATE (the SAVEPOINT gadget calls it
     * through fn_800CB508 when it saves). */
    void fn_800CA098();
    /* For each record where neither initialFlags nor flags has FLAG_SAVED: copies initialFlags to
     * flags, then clears FLAG_ACTIVE when initialFlags has FLAG_INACTIVE_ON_CONTINUE, or else keeps
     * FLAG_KEEP_STATE_ON_CONTINUE when flags had it, or else deletes the owner's adapter state
     * (SetAdapter::DeleteState). Then rebuilds the lists. */
    void fn_800CA0CC();
    /* Set FLAG_FINISH of every record and finish the gadget, vehicle and enemy tasks (fn_801EB2C4).
     * The two functions have the same body. */
    void fn_800CA194();
    void fn_800CA258();
    /* Copies initialFlags to flags in every record, deletes every owner's adapter state and
     * rebuilds the lists. */
    void fn_800CA1E0();
    /* Returns the first owner of id's list, or null when id is outside [0, LIST_COUNT). */
    SetAdapter *fn_800CA2A4(int id);
    /* Stores in each owner with a record the index in m_types of the type whose id is the record's
     * kind, or -1. Unchecked: m_types must be set (the North American Xbox release has a check
     * here). */
    void SetUpSetAdapter();
    /* For each type up to the null entry that has bit 0 of field_0x1B set, call its finalize
     * (fn_800CA338) or initialize (fn_800CA398) when set; fn_800CA398 also stores the number of
     * types in m_typeCount. */
    void fn_800CA338(GadgetTypeInfo **types);
    void fn_800CA398(GadgetTypeInfo **types);
    /* Returns false when setid.bin is not loaded. Otherwise clears bit 0 of field_0x1B of every
     * type, sets it in the types that setid.bin lists for stage, and returns true. Unchecked: stage
     * must be in [0, 64) (two mask words). */
    bool fn_800CA408(GadgetTypeInfo **types, int stage);
    /* Creates the owner's gadget with its type's create function when its record has neither
     * FLAG_HAS_TASK nor FLAG_ASLEEP and fn_800CA588 accepts position; clears FLAG_REACTIVATE and
     * FLAG_IN_RANGE_ONCE then. Returns whether it created it. owner->m_typeIndex must index
     * m_types. */
    bool fn_800CA4F0(SetAdapter *owner, const Vector3 *position);
    /* Returns true when the record has FLAG_ALWAYS_IN_RANGE or FLAG_IN_RANGE_ONCE, or when position
     * is within 100 times the range of the record's position (squared lengths compared). */
    bool fn_800CA588(SetAdapter *owner, const Vector3 *position);
    /* The per-frame update for one or two players' positions: creates the gadgets of the active
     * records that are in range and have none yet (fn_800CA4F0), and makes inactive records active
     * again according to their flags (see the bodies). Does nothing while m_types is null. */
    void fn_800CA644(const Vector3 *position0, const Vector3 *position1);
    void fn_800CA820(const Vector3 *position);
    /* Unlinks owner from id's list; does nothing when owner is null or in no list. Unchecked: id
     * must be the list the owner is in, in [0, LIST_COUNT). */
    void fn_800CA9C8(int id, SetAdapter *owner);
    /* Rebuilds id's list from the owners whose record is active and has id as its comId
     * (SetAdapter::m_prev describes the links); fn_800CAAC4 rebuilds every list. */
    void fn_800CAA3C(int id);
    void fn_800CAAC4();
    /* Frees the entries of setid.bin. */
    void fn_800CAB08();
    /* Frees the parameters of the records whose initialFlags have FLAG_OWNS_PARAMETERS, clears the
     * records and resets every owner, then empties the object (m_recordCount and m_parameterSize to
     * 0) and links the owners to the records again. */
    void fn_800CAB50();
    /* Loads setid.bin from path into m_setIds and returns true. Unchecked: the load must succeed
     * (the North American Xbox release has a check here with the text "not found file"). */
    bool LoadBitTable(const char *path);
    /* Loads the set file at path (Load) and, when it loads, sets setBits and clears clearBits in
     * flags and initialFlags of each new record. Returns whether it loaded. */
    bool fn_800CAD04(const char *path, u32 setBits, u32 clearBits);
    /* Loads the set file at path: appends its records (initialFlags copied to flags) and its
     * parameter words, points each new record at its parameters, rebuilds the lists and returns
     * true. Returns false when the file does not load or does not start with "sky2". Unchecked: the
     * records and parameters must fit (OWNER_COUNT records, PARAMETER_BUFFER_SIZE bytes) and each
     * record's parameterSize must be a multiple of 4. */
    bool Load(const char *path);

    /* The number of records loaded from the set files. */
    /* 0x000 */ s32 m_recordCount;
    /* The number of gadget types in the table fn_800CA398 was given. */
    /* 0x004 */ s32 m_typeCount;
    /* The number of owners whose record has FLAG_HAS_TASK, counted by fn_800CA644 and fn_800CA820
     * without the owners that bit 0 of m_flags makes them skip. */
    /* 0x008 */ s32 m_skippedCount;
    /* 0x00C */ s32 m_setIdCount;
    /* The entries of setid.bin, allocated by LoadBitTable. */
    /* 0x010 */ UnkSetIdEntry_800CB304 *m_setIds;
    /* The gadget type table (lbl_8052B080), null until the first stage is loaded; unloading a
     * stage does not clear it. */
    /* 0x014 */ GadgetTypeInfo **m_types;
    /* OWNER_COUNT owners; owner i uses record i. */
    /* 0x018 */ SetAdapter *m_owners;
    /* The first owner of each id's list (see SetAdapter::m_prev). */
    /* 0x01C */ SetAdapter *m_lists[LIST_COUNT];
    /* OWNER_COUNT records. */
    /* 0x41C */ SetAdapterRecord *m_records;
    /* PARAMETER_BUFFER_SIZE bytes for the records' parameter words. */
    /* 0x420 */ u32 *m_parameters;
    /* The bytes of m_parameters in use. */
    /* 0x424 */ s32 m_parameterSize;
    /* Bit 0: fn_800CA644 and fn_800CA820 skip the owners whose record lacks FLAG_DS1_SET. */
    /* 0x428 */ UnkBitFlagWord<unsigned long> m_flags;

  private:
    /* Resets every owner and links owner i to record i, then clears the records (name inferred).
     * The constructor and fn_800CAB50 expand it. In the North American Xbox release it is a
     * function of its own (0x259120), and both call it. */
    void ResetOwners();

    /* Safeguards: the destructor frees the arrays and the buffers. */
    SetDataControl(const SetDataControl &);
    SetDataControl &operator=(const SetDataControl &);
};
CHECK_OFFSETOF(SetDataControl, m_records, 0x41C);
CHECK_SIZEOF(SetDataControl, 0x42C);

#endif
