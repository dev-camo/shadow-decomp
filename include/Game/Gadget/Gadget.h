#ifndef GAME_GADGET_GADGET_H
#define GAME_GADGET_GADGET_H

/* Nothing in this header uses GadgetTypeInfo.h. The include is inferred: SavePointSelect.cpp and
 * StageManager.cpp have no gadget type, but their .rodata has the type names of the RTTI records
 * that GadgetTypeInfo.h makes. In 60 of the 66 gadgets' files that show the order, these records
 * stand before those of CharaColliBase.h, so the include comes first here. */
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Set/SetAdapter.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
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
    /* Shows the gadget for debugging (name inferred): the overrides draw debug shapes, some after
     * placing the gadget's parts. SpringPanel's only sets a colour, and HintController's does
     * nothing. ElecBar's passes dt on to its bars; the others do not use it. Nothing calls this
     * function, in the release or in the E3 2005 prototype (G9SJ8P). It is inline because the kept
     * copy stands in FleetHolder.cpp's code on the GameCube (USA (GUPE8P) 0x800CBC1C) and with
     * Gadget's other functions in the PS2 release (SLUS-21261, 0x2DB500). */
    virtual void UpdateDebug(float dt) {}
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
     * and ArtWork::Ornament::__ct (USA 0x800E635C) call
     * boost::shared_ptr<GadgetModelInfo>::operator-> out of line (USA 0x800E590C) when they pass
     * the model's name to this function; with a plain `m_name = m_model->GetModelName();` MWCC
     * (-inline level=1) expands it. No other Gadget subclass assigns m_name from an expression
     * containing an inline call. Revisit if the original setter or accessor is identified. */
    void SetName(const char *name) {
        m_name = name;
    }

    /* The class name the constructor stores in m_name (name inferred). */
    static const char *s_name;

    /* 0x28 */ SetAdapter *m_owner;
    /* 0x2C */ u32 field_0x2C;
};
CHECK_SIZEOF(Gadget, 0x30);

#endif
