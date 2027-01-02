#ifndef GAME_SET_SETDATACONTROL_H
#define GAME_SET_SETDATACONTROL_H

#include "Game/System/BitSet.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Set/SetControl.h"
#include "Game/Set/SetFileFormat.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct GadgetTypeInfo;

/* The data of a stage's set objects, which SetManager allocates: the records of the loaded set
 * files, one adapter per record, the lists of the adapters by com id and the entries of setid.bin.
 * The class and Load, LoadBitTable and SetUpSetAdapter have their names from messages of the North
 * American Xbox release (0x472658-0x4726CF, for example "SetDataControl::Load : load %s", passed on
 * in 0x259D30), where the class's functions take the object in ecx and remove their own arguments.
 * The names of the other functions and of the members are inferred from what they do. Unchecked:
 * every adapter must have its record (ResetAdapters links them). */
class SetDataControl {
  public:
    enum { ADAPTER_COUNT = 0x800, LIST_COUNT = 0x100 };
    /* Not one of the enumerators above: with this value among them the PS2 release (SLUS-21261)
     * would compare unsigned with the counts, and it compares signed (slti at 0x2D955C). */
    static const int PARAMETER_BUFFER_SIZE = 0x10000;

    /* The bit of m_flags: both forms of Update skip the adapters whose record lacks
     * SetAdapter::FLAG_DS1_SET. */
    enum { FLAG_SUSPENDED };

    SetDataControl();
    ~SetDataControl();

    /* Calls callback with each adapter whose record is active in its initial flags, and when
     * args->m_comId is not negative only with those that have its low byte as their com id; stops
     * when callback returns null. */
    void ForEachAdapter(SetAdapterCallback callback, SetAdapterEventArgs *args);
    /* Clear and set FLAG_SUSPENDED. */
    void Resume();
    void Suspend();
    /* Sets FLAG_SAVED of every record that has FLAG_KEEP_STATE (the SAVEPOINT gadget calls it
     * through SetManager::Save when it saves). */
    void Save();
    /* For each record where neither initialFlags nor flags has FLAG_SAVED: copies initialFlags to
     * flags, then clears FLAG_ACTIVE when initialFlags has FLAG_INACTIVE_ON_CONTINUE, or else keeps
     * FLAG_KEEP_STATE_ON_CONTINUE when flags had it, or else deletes the adapter's state
     * (SetAdapter::DeleteState). Then rebuilds the lists. */
    void Continue();
    /* Set FLAG_FINISH of every record and finish the gadget, vehicle and enemy tasks
     * (TaskManager::ResetSetObjects). The two functions have the same body. */
    void FinishForContinue();
    void FinishForRestart();
    /* Copies initialFlags to flags in every record, deletes every adapter's state and rebuilds the
     * lists. */
    void Restart();
    /* Returns the first adapter of the list of id, or null when the list is empty or id is outside
     * [0, LIST_COUNT). */
    SetAdapter *GetAdapters(int id);
    /* Stores in each adapter with a record the index in m_types of the type whose id is the
     * record's kind, or -1. Unchecked: m_types must be set (the North American Xbox release has a
     * check here). */
    void SetUpSetAdapter();
    /* For each type up to the null entry that has GadgetTypeInfo::FLAG_SELECTED, call its finalize
     * (FinalizeGadgetTypes) or initialize (InitializeGadgetTypes) when set; InitializeGadgetTypes
     * also stores the number of types in m_typeCount. */
    void FinalizeGadgetTypes(GadgetTypeInfo **types);
    void InitializeGadgetTypes(GadgetTypeInfo **types);
    /* Returns false when setid.bin is not loaded. Otherwise clears GadgetTypeInfo::FLAG_SELECTED of
     * every type, sets it in the types that setid.bin lists for stage, and returns true. stage is a
     * Stage::Id, but an int in the original: in the PS2 release (SLUS-21261) SetManager::Load
     * extends its byte to a word for this call (0x2DAE38). Unchecked: it must be in [0, 64) (two
     * mask words). */
    bool SelectGadgetTypes(GadgetTypeInfo **types, int stage);
    /* Creates the adapter's object with its type's create function when its record has neither
     * FLAG_HAS_TASK nor FLAG_ASLEEP and IsInRange accepts position; clears FLAG_REACTIVATE and
     * FLAG_IN_RANGE_ONCE then. Returns whether it created it. adapter->m_typeIndex must index
     * m_types. */
    bool CreateInRange(SetAdapter *adapter, const Vector3 *position);
    /* Returns true when the record has FLAG_ALWAYS_IN_RANGE or FLAG_IN_RANGE_ONCE, or when position
     * is within 100 times the range of the record's position (squared lengths compared). */
    bool IsInRange(SetAdapter *adapter, const Vector3 *position);
    /* The per-frame update for the positions of one or two cameras: creates the objects of the
     * active records that are in range and have none yet (CreateInRange), and makes inactive
     * records active again according to their flags (see the bodies). Does nothing while m_types is
     * null. */
    void Update(const Vector3 *position0, const Vector3 *position1);
    void Update(const Vector3 *position);
    /* Appends adapter, which must be in no list, to the list of id.
     * Matching workaround: an inferred inline member (name inferred, after RemoveAdapter). The PS2
     * release (SLUS-21261) calls BuildAdapterLists (0x2D936C, for example) although it is short.
     * Its compiler does that when such a function calls another one that it could expand, and
     * BuildAdapterList is too long for that with this code in it; five other ways to write the code
     * there did not change this. Revisit when a release with a copy turns up. */
    void AddAdapter(int id, SetAdapter *adapter);
    /* Takes adapter out of the list of id; does nothing when adapter is null or in no list.
     * Unchecked: id must be the com id of its record. */
    void RemoveAdapter(int id, SetAdapter *adapter);
    /* Rebuilds the list of id from the adapters whose record is active and has id as its comId
     * (SetAdapter::m_prev describes the links); BuildAdapterLists rebuilds every list. */
    void BuildAdapterList(int id);
    void BuildAdapterLists();
    /* Frees the entries of setid.bin. */
    void UnloadBitTable();
    /* Frees the parameters of the records whose initialFlags have FLAG_OWNS_PARAMETERS, clears the
     * records and resets every adapter, then empties the object (m_recordCount and m_parameterSize
     * to 0) and links the adapters to the records again. */
    void Unload();
    /* Loads setid.bin from path into m_setIds and returns true. Unchecked: the load must succeed
     * (the North American Xbox release has a check here with the text "not found file"). */
    bool LoadBitTable(const char *path);
    /* Loads the set file at path (Load) and, when it loads, sets setBits and clears clearBits in
     * flags and initialFlags of each new record. Returns whether it loaded. */
    bool Load(const char *path, u32 setBits, u32 clearBits);
    /* Loads the set file at path: appends its records (initialFlags copied to flags) and its
     * parameter words, points each new record at its parameters, rebuilds the lists and returns
     * true. Returns false when the file does not load or does not start with "sky2". Unchecked: the
     * records and parameters must fit (ADAPTER_COUNT records, PARAMETER_BUFFER_SIZE bytes) and each
     * record's parameterSize must be a multiple of 4. */
    bool Load(const char *path);

    /* The number of records loaded from the set files. */
    /* 0x000 */ s32 m_recordCount;
    /* The number of gadget types in the table that InitializeGadgetTypes was given. */
    /* 0x004 */ s32 m_typeCount;
    /* The number of adapters whose record has FLAG_HAS_TASK, counted by both forms of Update
     * without the adapters that FLAG_SUSPENDED makes them skip. */
    /* 0x008 */ s32 m_skippedCount;
    /* 0x00C */ s32 m_setIdCount;
    /* The entries of setid.bin, allocated by LoadBitTable. */
    /* 0x010 */ SetIdEntry *m_setIds;
    /* g_gadgetTypeInfos, null until the first stage is loaded; unloading a stage does not clear
     * it. */
    /* 0x014 */ GadgetTypeInfo **m_types;
    /* ADAPTER_COUNT adapters; adapter i uses record i. */
    /* 0x018 */ SetAdapter *m_adapters;
    /* The first adapter of each com id's list (see SetAdapter::m_prev). */
    /* 0x01C */ SetAdapter *m_lists[LIST_COUNT];
    /* ADAPTER_COUNT records. */
    /* 0x41C */ SetAdapterRecord *m_records;
    /* PARAMETER_BUFFER_SIZE bytes for the records' parameter words. */
    /* 0x420 */ u32 *m_parameters;
    /* The bytes of m_parameters in use. */
    /* 0x424 */ s32 m_parameterSize;
    /* 0x428 */ BitSet32 m_flags;

  private:
    /* Resets every adapter and links adapter i to record i, then clears the records (name
     * inferred). The constructor and Unload expand it. In the North American Xbox release it is a
     * function of its own (0x259120), and both call it. */
    void ResetAdapters();

    /* Safeguards: the destructor frees the arrays and the buffers. */
    SetDataControl(const SetDataControl &);
    SetDataControl &operator=(const SetDataControl &);
};
CHECK_OFFSETOF(SetDataControl, m_records, 0x41C);
CHECK_SIZEOF(SetDataControl, 0x42C);

#endif
