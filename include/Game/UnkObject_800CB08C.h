#ifndef GAME_UNKOBJECT_800CB08C_H
#define GAME_UNKOBJECT_800CB08C_H

#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/WakeupByRangeEventArgs.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct GadgetTypeInfo;

/* The header of a stage's set file (stg%04d/stg%04d_*.dat; placeholder name). recordCount
 * records (UnkOwnerRecord_800C9D24) follow it directly, then parameterSize bytes of parameter
 * words; fn_800CADBC copies both into the manager, which holds at most OWNER_COUNT records. The
 * file is big-endian: fn_800CB368 swaps the header with the format "ccccii". The records are read
 * in place, so their layout (including the 32-bit parameters pointer, which the loader replaces)
 * assumes the target's 32-bit pointers. */
struct UnkSetFileHeader_800CB368 {
    /* "sky2" */
    /* 0x0 */ char magic[4];
    /* 0x4 */ u32 recordCount;
    /* 0x8 */ u32 parameterSize;
};
CHECK_SIZEOF(UnkSetFileHeader_800CB368, 0xC);

/* One entry of setid.bin (placeholder name): a gadget kind and the stages that use it, one bit
 * per stage index (bit 31 of the first word is stage 0). fn_800CB304 swaps it. */
struct UnkSetIdEntry_800CB304 {
    /* Compared with GadgetTypeInfo::id. */
    /* 0x0 */ u32 kind;
    /* 0x4 */ u32 stageMask[2];
};
CHECK_SIZEOF(UnkSetIdEntry_800CB304, 0xC);

/* The header of setid.bin (placeholder name); count entries follow it. fn_800CB340 swaps count. */
struct UnkSetIdHeader_800CB340 {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ s32 count;
};
CHECK_SIZEOF(UnkSetIdHeader_800CB340, 0x8);

/* The set object manager's data (placeholder name after its constructor at 0x800CB08C in USA
 * (GUPE8P); the original class is unknown). UnkOwnerManager_800C9B84 allocates it. It holds the
 * records of the loaded set files, one gadget owner per record, the per-id owner lists and the
 * stage's entries of setid.bin. Member names are inferred from the functions that use them. */
class UnkObject_800CB08C {
  public:
    enum { OWNER_COUNT = 0x800, LIST_COUNT = 0x100, PARAMETER_BUFFER_SIZE = 0x10000 };

    UnkObject_800CB08C();
    ~UnkObject_800CB08C();

    /* Detaches every owner and links owner i to record i, then clears the records (the
     * constructor and fn_800CAB50 do this). */
    void ResetOwners();

    /* The number of records loaded from the set files. */
    /* 0x000 */ s32 m_recordCount;
    /* The number of gadget types in the table fn_800CA398 was given. */
    /* 0x004 */ s32 m_typeCount;
    /* The number of owners whose record has flag 0x2, counted by fn_800CA644 and fn_800CA820. */
    /* 0x008 */ s32 m_skippedCount;
    /* 0x00C */ s32 m_setIdCount;
    /* The entries of setid.bin, allocated by fn_800CAC5C. */
    /* 0x010 */ UnkSetIdEntry_800CB304 *m_setIds;
    /* The gadget type table (lbl_8052B080), null while no stage is loaded. */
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
    /* Safeguards: the destructor frees the arrays and the buffers. */
    UnkObject_800CB08C(const UnkObject_800CB08C &);
    UnkObject_800CB08C &operator=(const UnkObject_800CB08C &);
};
CHECK_OFFSETOF(UnkObject_800CB08C, m_records, 0x41C);
CHECK_SIZEOF(UnkObject_800CB08C, 0x42C);

extern "C" {
/* Calls callback with each owner whose record has bit 0 of field_0x1C set, and when args->field_0x0
 * is not negative only those whose record's field_0x22 is its low byte; stops when callback
 * returns null (behaviour from its body). */
void fn_800C9F68(UnkObject_800CB08C *object, UnkSetAdapterCallback_800CB47C callback,
                 SetAdapterEventArgs *args);
/* Behaviour of the functions below from their bodies; names are placeholders. Unchecked:
 * object must be live, and every owner must have its record (the constructor links them). */
/* Clear and set bit 0 of m_flags. */
void fn_800CA048(UnkObject_800CB08C *object);
void fn_800CA070(UnkObject_800CB08C *object);
/* Sets flag 0x200 of every record whose flag 0x8 is set (the SAVEPOINT gadget calls it through
 * fn_800CB508 when it saves). */
void fn_800CA098(UnkObject_800CB08C *object);
/* For each record where neither field_0x1C nor flags has bit 0x200: copies field_0x1C to flags,
 * then clears bit 0x1 when field_0x1C has bit 0x400, or else keeps bit 0x2000000 when flags had
 * it, or else detaches the owner (fn_800C9894). Then rebuilds the lists. */
void fn_800CA0CC(UnkObject_800CB08C *object);
/* Set flag 0x4 of every record and finish the gadget, vehicle and enemy tasks (fn_801EB2C4). The
 * two functions have the same body. */
void fn_800CA194(UnkObject_800CB08C *object);
void fn_800CA258(UnkObject_800CB08C *object);
/* Copies field_0x1C to flags in every record, detaches every owner and rebuilds the lists. */
void fn_800CA1E0(UnkObject_800CB08C *object);
/* Returns the first owner of id's list, or null when id is outside [0, LIST_COUNT). */
UnkGadgetOwner_800C9CD0 *fn_800CA2A4(UnkObject_800CB08C *object, int id);
/* Stores in each owner with a record the index in m_types of the type whose id is the record's
 * kind, or -1. m_types must be set. */
void fn_800CA2CC(UnkObject_800CB08C *object);
/* For each type up to the null entry that has bit 0 of field_0x1B set, call its hookB
 * (fn_800CA338) or hookA (fn_800CA398) when set; fn_800CA398 also stores the number of types in
 * m_typeCount. */
void fn_800CA338(UnkObject_800CB08C *object, GadgetTypeInfo **types);
void fn_800CA398(UnkObject_800CB08C *object, GadgetTypeInfo **types);
/* Returns false when setid.bin is not loaded. Otherwise clears bit 0 of field_0x1B of every
 * type, sets it in the types that setid.bin lists for stage, and returns true. Unchecked: stage
 * must be in [0, 64) (two mask words). */
bool fn_800CA408(UnkObject_800CB08C *object, GadgetTypeInfo **types, int stage);
/* Creates the owner's gadget with its type's create function when its record has neither flag
 * 0x2 nor 0x20000 and fn_800CA588 accepts position; clears flags 0x40 and 0x80000 then. Returns
 * whether it created it. owner->field_0x10 must index m_types. */
bool fn_800CA4F0(UnkObject_800CB08C *object, UnkGadgetOwner_800C9CD0 *owner,
                 const Fn8040Vector3 *position);
/* Returns true when the record has flag 0x800 or 0x80000, or when position is within
 * 100 * field_0x23 of the record's position (squared lengths compared). */
bool fn_800CA588(UnkObject_800CB08C *object, UnkGadgetOwner_800C9CD0 *owner,
                 const Fn8040Vector3 *position);
/* The per-frame update for one or two players' positions: creates the gadgets of the inactive
 * records in range and re-activates records according to their flags (see the bodies). Does
 * nothing while m_types is null. */
void fn_800CA644(UnkObject_800CB08C *object, const Fn8040Vector3 *position0,
                 const Fn8040Vector3 *position1);
void fn_800CA820(UnkObject_800CB08C *object, const Fn8040Vector3 *position);
/* Unlinks owner from id's list; does nothing when owner is null or in no list. Unchecked: id must
 * be the list the owner is in, in [0, LIST_COUNT). */
void fn_800CA9C8(UnkObject_800CB08C *object, int id, UnkGadgetOwner_800C9CD0 *owner);
/* Rebuilds id's list from the owners whose record has flag 0x1 and field_0x22 equal to id
 * (fn_800CA9C8 describes the links); fn_800CAAC4 rebuilds every list. */
void fn_800CAA3C(UnkObject_800CB08C *object, int id);
void fn_800CAAC4(UnkObject_800CB08C *object);
/* Frees the entries of setid.bin. */
void fn_800CAB08(UnkObject_800CB08C *object);
/* Frees the parameters of the records with bit 0x200000 of field_0x1C, clears the records and
 * detaches every owner, then empties the object (m_recordCount and m_parameterSize to 0) and
 * links the owners to the records again. */
void fn_800CAB50(UnkObject_800CB08C *object);
/* Loads setid.bin from path into m_setIds and returns true. Unchecked: the load must succeed. */
bool fn_800CAC5C(UnkObject_800CB08C *object, const char *path);
/* Loads the set file at path (fn_800CADBC) and, when it loads, sets setBits and clears clearBits
 * in flags and field_0x1C of each new record. Returns whether it loaded. */
bool fn_800CAD04(UnkObject_800CB08C *object, const char *path, u32 setBits, u32 clearBits);
/* Loads the set file at path: appends its records (field_0x1C copied to flags) and its parameter
 * words, points each new record at its parameters, rebuilds the lists and returns true. Returns
 * false when the file does not load or does not start with "sky2". Unchecked: the records and
 * parameters must fit (OWNER_COUNT records, PARAMETER_BUFFER_SIZE bytes) and each record's
 * parameterSize must be a multiple of 4. */
bool fn_800CADBC(UnkObject_800CB08C *object, const char *path);
/* Write the path of stage's set file of each kind into path: _ds1, _hrd, _nrm and _cmn
 * (stg%04d/stg%04d_*.dat). size is not used. */
void fn_800CB244(char *path, int size, int stage);
void fn_800CB274(char *path, int size, int stage);
void fn_800CB2A4(char *path, int size, int stage);
void fn_800CB2D4(char *path, int size, int stage);
/* Swap the byte order of a setid.bin entry, of the count in setid.bin's header and of a set
 * file's header. */
void fn_800CB304(UnkSetIdEntry_800CB304 *entry);
void fn_800CB340(UnkSetIdHeader_800CB340 *header);
void fn_800CB368(UnkSetFileHeader_800CB368 *header);
}

#endif
