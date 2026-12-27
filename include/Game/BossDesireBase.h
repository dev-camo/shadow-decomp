#ifndef GAME_BOSSDESIREBASE_H
#define GAME_BOSSDESIREBASE_H

#include "Game/BitSet.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Desire {

/* Boss::Desire::DesireBase (class name from RTTI, with no bases): base class for boss AI desires.
 * Constructor 0x80329640 initializes m_flags, m_name, m_id, and sets m_value to 0.0f. Method and
 * member names are inferred. */
class DesireBase {
  public:
    /* m_flags bits (names inferred from DesireManager::Update). Only Diablon::Desire::Event sets
     * any, the two FORCE bits. */
    enum Flag {
        /* When set, DesireManager::Update skips Update(dt) unless FLAG_FORCE_UPDATE is set. */
        FLAG_PAUSE_UPDATE = 0,
        /* When set, DesireManager::Update skips selection unless FLAG_FORCE_SELECT is set. */
        FLAG_PAUSE_SELECT = 1,
        /* When set, DesireManager::Update calls Update(dt) even while paused. */
        FLAG_FORCE_UPDATE = 2,
        /* When set, DesireManager::Update allows selection even while paused. */
        FLAG_FORCE_SELECT = 3
    };

    DesireBase(const char *name, s32 id);
    virtual ~DesireBase();
    virtual void Update(float dt) {
        (void)dt;
    }
    virtual void OnSelect();

    /* Adds delta to m_value (name inferred). Three native Diablon desire updates (USA (GUPE8P)
     * fn_802E7C7C at 0x802E7CEC, fn_802E8774 at 0x802E87C8, and Boss::Diablon::Desire::Move::Update
     * at 0x8031C440) all call boost::shared_ptr<Diablon>::operator->() out of line before loading
     * m_value and m_params' fill time, dividing dt by fill time, adding, and storing to m_value;
     * at the game's inline depth of 1 that out-of-line operator-> call occurs when the argument is
     * passed to an inline statement-level helper rather than a direct += expression. Matching
     * workaround: the helper exists for that call (revisit if a Diablon desire shows the real
     * accessor). */
    void AddValue(float delta) {
        m_value += delta;
    }
    /* Stores value in m_value (name inferred).
     * Matching workaround: the desire manager's update (USA 0x803370C8) calls
     * boost::shared_ptr<DesireBase>::operator-> out of line (0x803372A8) where it stores 0.98f in
     * a desire's m_value, as for AddValue above; going through this helper keeps that call, a
     * direct store inlines it. Revisit with the real accessor. */
    void SetValue(float value) {
        m_value = value;
    }
    /* Returns whether m_value has reached 1 (name inferred).
     * Matching workaround: the desire manager's update (USA 0x803370C8) calls
     * boost::shared_ptr<DesireBase>::operator-> (0x803372A8) out of line at 0x80337174 before
     * this test and reloads the pointer for the next flag test; going through this inline
     * predicate reproduces that, a direct m_value comparison inlines the operator. Revisit with
     * the real accessor. */
    bool IsFull() const {
        return m_value >= 1.0f;
    }

    /* 0x04 */ BitSet32 m_flags; /* Flag bits */
    /* 0x08 */ const char *m_name;
    /* 0x0C */ s32 m_id;
    /* 0x10 */ float m_value;

  private:
    DesireBase(const DesireBase &);
    DesireBase &operator=(const DesireBase &);
};
CHECK_SIZEOF(Boss::Desire::DesireBase, 0x14);

} // namespace Desire
} // namespace Boss

#endif
