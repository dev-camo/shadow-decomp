#ifndef GAME_GADGET_H
#define GAME_GADGET_H

#include "Game/SetAdapter.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

extern "C" {
/* The suspension that SetAdapter::MustFinish tests, bit 0 of a flag word that all adapters share:
 * an event sets it when it starts and clears it when it ends. The last two clear the whole word
 * when a stage's set data is unloaded and before it is loaded (names inferred; Suspend, Resume,
 * Unload and Load of SetManager call them). */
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
