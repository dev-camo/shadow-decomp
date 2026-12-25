#ifndef GAME_GADGET_H
#define GAME_GADGET_H

#include "Game/SetAdapter.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

class UnkOwnerManager_800C9B84;

extern "C" {
/* Owner lists indexed by the byte id; original names are unknown. */
SetAdapter *fn_800CB560(UnkOwnerManager_800C9B84 *manager, int id);
/* Passes the manager's word at 0x0 to fn_800CA098 when it is not null (behaviour from its body;
 * the SAVEPOINT gadget calls it when it saves). */
void fn_800CB508(UnkOwnerManager_800C9B84 *manager);
/* Passes id and owner on to the manager's field_0x0 when it is set; SetAdapter::Deactivate calls it
 * with the com id of its record (behaviour from its body). */
void fn_800CB534(UnkOwnerManager_800C9B84 *manager, int id, SetAdapter *owner);
/* The manager's operations on its field_0x0 object (behaviour from their bodies). Each passes the
 * call on to field_0x0 only when it is set.
 * fn_800CB4A8 and fn_800CB4D8: clear or set bit 0 of the object's flags (fn_800CA048, fn_800CA070),
 * then call ResumeSetAdapters and SuspendSetAdapters. */
void fn_800CB4A8(UnkOwnerManager_800C9B84 *manager);
void fn_800CB4D8(UnkOwnerManager_800C9B84 *manager);
/* Updates the object for the first player's position, or for both players' positions while the
 * byte at 0xA of lbl_8057D6A0.field_0xA8 is set; only while field_0x4 is set, fn_80177CF8 returns
 * non-zero and no resource is loading. dt is not used. */
void fn_800CB594(UnkOwnerManager_800C9B84 *manager, float dt);
/* fn_800CB654 (fn_800CA0CC) and fn_800CB798 (fn_800CA1E0) restore the records' flags and set
 * field_0x4, then pass the gadget state table (UnkManager_800CB69C) to fn_80169174 or fn_801691F4.
 * fn_800CB758 (fn_800CA194) and fn_800CB7E0 (fn_800CA258) set SetAdapter::FLAG_FINISH of every
 * record, finish the gadget, vehicle and enemy tasks and clear field_0x4. */
void fn_800CB654(UnkOwnerManager_800C9B84 *manager);
void fn_800CB758(UnkOwnerManager_800C9B84 *manager);
void fn_800CB798(UnkOwnerManager_800C9B84 *manager);
void fn_800CB7E0(UnkOwnerManager_800C9B84 *manager);
/* Unloads the stage's set data. */
void fn_800CB820(UnkOwnerManager_800C9B84 *manager);
/* Loads setid.bin and the set files of stage stageNumber (stg%04d/stg%04d_cmn.dat, then _hrd.dat
 * or _nrm.dat, then _ds1.dat), enabling the gadget types that setid.bin lists for stageIndex, and
 * sets field_0x4. */
void fn_800CB86C(UnkOwnerManager_800C9B84 *manager, int stageNumber, int stageIndex);
/* The suspension that SetAdapter::MustFinish tests, bit 0 of a flag word that all adapters share:
 * an event sets it when it starts and clears it when it ends. The last two clear the whole word
 * when a stage's set data is unloaded and before it is loaded (names inferred; code at
 * 0x800C9F68-0x800CBC1C in USA (GUPE8P) calls them). */
void SuspendSetAdapters();
void ResumeSetAdapters();
void FinalizeSetAdapterFlags();
void InitializeSetAdapterFlags();
}

/* Gadget (class name from RTTI): a stage object task registered with a SetAdapter, its owner. */
class Gadget : public Task {
  public:
    Gadget(Task *parent, SetAdapter *owner);
    virtual ~Gadget();
    /* Runs UpdateBody unless IsFinished reports the gadget done (name inferred). */
    virtual void Update(float dt);
    /* Per-frame work of the concrete gadget (name inferred). */
    virtual void UpdateBody(float dt) = 0;
    /* ElecBar's override passes dt on to its bars' updates; the other known overrides ignore it
     * (parameter meaning inferred from that use). */
    virtual void fn_800CBC1C(float dt);
    /* Re-reads the owner's settings (name inferred). */
    virtual void ResetFromOwner(SetAdapter *owner) = 0;
    /* Finishes the task and returns true when MustFinish or IsOutOfRange returns true (name
     * inferred). */
    virtual bool IsFinished();

    /* Call the functions of these names on m_owner when there is one; without one, MustFinish and
     * IsOutOfRange return false (names inferred from those of the owner's functions). */
    void Deactivate();
    void DeactivateAndKeepState();
    void DeactivateUntilOutOfRange();
    void MarkError();
    bool MustFinish();
    bool IsOutOfRange();

    /* Sets Task::m_name (name inferred).
     * Matching workaround: an inline member. Both ArtWork::BreakableOrnament::__ct (USA 0x800E58D0)
     * and ArtWork::Ornament::__ct (USA 0x800E635C) call boost::shared_ptr<GadgetModelInfo>::get()
     * out of line (USA 0x800E590C) when passing fn_801626D8(m_model.get()) to the name store; with
     * a plain `m_name = ...` assignment MWCC (-inline level=1) expands get() inline. No other
     * Gadget subclass assigns m_name from an expression containing an inline call. Revisit if the
     * original setter or accessor is identified. */
    void SetName(const char *name) {
        m_name = name;
    }

    /* The class name the constructor stores in m_name (name inferred). */
    static const char *s_name;

    /* 0x28 */ SetAdapter *m_owner;
    /* 0x2C */ u32 field_0x2C;
};
CHECK_SIZEOF(Gadget, 0x30);

/* The value 2 (fn_8015AA84.cpp; name and meaning unknown), which the ELEVATOR gadget passes to
 * AudioManager::Play as the count. */
extern const s16 lbl_805F4A80;

#endif
