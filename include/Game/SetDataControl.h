#ifndef GAME_SETDATACONTROL_H
#define GAME_SETDATACONTROL_H

#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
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

    /* Calls callback with each owner whose record has bit 0 of field_0x1C set, and when
     * args->field_0x0 is not negative only those whose record's field_0x22 is its low byte; stops
     * when callback returns null. */
    void fn_800C9F68(UnkSetAdapterCallback_800CB47C callback, SetAdapterEventArgs *args);
    /* Clear and set bit 0 of m_flags. */
    void fn_800CA048();
    void fn_800CA070();
    /* Sets flag 0x200 of every record whose flag 0x8 is set (the SAVEPOINT gadget calls it through
     * fn_800CB508 when it saves). */
    void fn_800CA098();
    /* For each record where neither field_0x1C nor flags has bit 0x200: copies field_0x1C to flags,
     * then clears bit 0x1 when field_0x1C has bit 0x400, or else keeps bit 0x2000000 when flags had
     * it, or else detaches the owner (fn_800C9894). Then rebuilds the lists. */
    void fn_800CA0CC();
    /* Set flag 0x4 of every record and finish the gadget, vehicle and enemy tasks (fn_801EB2C4).
     * The two functions have the same body. */
    void fn_800CA194();
    void fn_800CA258();
    /* Copies field_0x1C to flags in every record, detaches every owner and rebuilds the lists. */
    void fn_800CA1E0();
    /* Returns the first owner of id's list, or null when id is outside [0, LIST_COUNT). */
    UnkGadgetOwner_800C9CD0 *fn_800CA2A4(int id);
    /* Stores in each owner with a record the index in m_types of the type whose id is the record's
     * kind, or -1. Unchecked: m_types must be set (the North American Xbox release has a check
     * here). */
    void SetUpSetAdapter();
    /* For each type up to the null entry that has bit 0 of field_0x1B set, call its hookB
     * (fn_800CA338) or hookA (fn_800CA398) when set; fn_800CA398 also stores the number of types in
     * m_typeCount. */
    void fn_800CA338(GadgetTypeInfo **types);
    void fn_800CA398(GadgetTypeInfo **types);
    /* Returns false when setid.bin is not loaded. Otherwise clears bit 0 of field_0x1B of every
     * type, sets it in the types that setid.bin lists for stage, and returns true. Unchecked: stage
     * must be in [0, 64) (two mask words). */
    bool fn_800CA408(GadgetTypeInfo **types, int stage);
    /* Creates the owner's gadget with its type's create function when its record has neither flag
     * 0x2 nor 0x20000 and fn_800CA588 accepts position; clears flags 0x40 and 0x80000 then. Returns
     * whether it created it. owner->field_0x10 must index m_types. */
    bool fn_800CA4F0(UnkGadgetOwner_800C9CD0 *owner, const Vector3 *position);
    /* Returns true when the record has flag 0x800 or 0x80000, or when position is within
     * 100 * field_0x23 of the record's position (squared lengths compared). */
    bool fn_800CA588(UnkGadgetOwner_800C9CD0 *owner, const Vector3 *position);
    /* The per-frame update for one or two players' positions: creates the gadgets of the active
     * records (flag 0x1) that are in range and have none yet (fn_800CA4F0), and makes inactive
     * records active again according to their flags (see the bodies). Does nothing while m_types is
     * null. */
    void fn_800CA644(const Vector3 *position0, const Vector3 *position1);
    void fn_800CA820(const Vector3 *position);
    /* Unlinks owner from id's list; does nothing when owner is null or in no list. Unchecked: id
     * must be the list the owner is in, in [0, LIST_COUNT). */
    void fn_800CA9C8(int id, UnkGadgetOwner_800C9CD0 *owner);
    /* Rebuilds id's list from the owners whose record has flag 0x1 and field_0x22 equal to id
     * (UnkGadgetOwner_800C9CD0::m_prev describes the links); fn_800CAAC4 rebuilds every list. */
    void fn_800CAA3C(int id);
    void fn_800CAAC4();
    /* Frees the entries of setid.bin. */
    void fn_800CAB08();
    /* Frees the parameters of the records with bit 0x200000 of field_0x1C, clears the records and
     * detaches every owner, then empties the object (m_recordCount and m_parameterSize to 0) and
     * links the owners to the records again. */
    void fn_800CAB50();
    /* Loads setid.bin from path into m_setIds and returns true. Unchecked: the load must succeed
     * (the North American Xbox release has a check here with the text "not found file"). */
    bool LoadBitTable(const char *path);
    /* Loads the set file at path (Load) and, when it loads, sets setBits and clears clearBits in
     * flags and field_0x1C of each new record. Returns whether it loaded. */
    bool fn_800CAD04(const char *path, u32 setBits, u32 clearBits);
    /* Loads the set file at path: appends its records (field_0x1C copied to flags) and its
     * parameter words, points each new record at its parameters, rebuilds the lists and returns
     * true. Returns false when the file does not load or does not start with "sky2". Unchecked: the
     * records and parameters must fit (OWNER_COUNT records, PARAMETER_BUFFER_SIZE bytes) and each
     * record's parameterSize must be a multiple of 4. */
    bool Load(const char *path);

    /* The number of records loaded from the set files. */
    /* 0x000 */ s32 m_recordCount;
    /* The number of gadget types in the table fn_800CA398 was given. */
    /* 0x004 */ s32 m_typeCount;
    /* The number of owners whose record has flag 0x2, counted by fn_800CA644 and fn_800CA820
     * without the owners that bit 0 of m_flags makes them skip. */
    /* 0x008 */ s32 m_skippedCount;
    /* 0x00C */ s32 m_setIdCount;
    /* The entries of setid.bin, allocated by LoadBitTable. */
    /* 0x010 */ UnkSetIdEntry_800CB304 *m_setIds;
    /* The gadget type table (lbl_8052B080), null until the first stage is loaded; unloading a
     * stage does not clear it. */
    /* 0x014 */ GadgetTypeInfo **m_types;
    /* OWNER_COUNT owners; owner i uses record i. */
    /* 0x018 */ UnkGadgetOwner_800C9CD0 *m_owners;
    /* The first owner of each id's list (see UnkGadgetOwner_800C9CD0::m_prev). */
    /* 0x01C */ UnkGadgetOwner_800C9CD0 *m_lists[LIST_COUNT];
    /* OWNER_COUNT records. */
    /* 0x41C */ UnkOwnerRecord_800C9D24 *m_records;
    /* PARAMETER_BUFFER_SIZE bytes for the records' parameter words. */
    /* 0x420 */ u32 *m_parameters;
    /* The bytes of m_parameters in use. */
    /* 0x424 */ s32 m_parameterSize;
    /* Bit 0: fn_800CA644 and fn_800CA820 skip the owners whose record lacks flag 0x8000. */
    /* 0x428 */ UnkBitFlagWord<unsigned long> m_flags;

  private:
    /* Detaches every owner and links owner i to record i, then clears the records (name inferred).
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
