#ifndef GAME_DIABLONDESIREBASE_H
#define GAME_DIABLONDESIREBASE_H

#include "Game/Diablon.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Desire {

/* Boss::Desire::DesireBase (class name from RTTI, with no bases): base class for boss AI desires.
 * Constructor 0x80329640 initializes field_0x4, m_name, m_id, and sets m_value to 0.0f. Method
 * and member names are inferred. */
class DesireBase {
  public:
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
     * under GC/2.7 -inline noauto that out-of-line operator-> call occurs when the argument is
     * passed to an inline statement-level helper rather than a direct += expression.
     * Matching workaround: the helper exists for that call (revisit if a Diablon desire shows
     * the real accessor). */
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

    /* 0x04 */ UnkBitFlags_80014E04 field_0x4;
    /* 0x08 */ const char *m_name;
    /* 0x0C */ s32 m_id;
    /* 0x10 */ float m_value;

  private:
    DesireBase(const DesireBase &);
    DesireBase &operator=(const DesireBase &);
};
CHECK_SIZEOF(Boss::Desire::DesireBase, 0x14);

} // namespace Desire

namespace Diablon {
namespace Desire {

/* Boss::Diablon::Desire::DiablonDesireBase (class name from RTTI, with Boss::Desire::DesireBase
 * as its only base): adds the Diablon shared pointer. Constructor 0x802D5EC8, destructor
 * 0x802D5E60, OnSelect 0x802D5E5C (empty). Method and member names are inferred. */
class DiablonDesireBase : public Boss::Desire::DesireBase {
  public:
    DiablonDesireBase(const boost::shared_ptr<Diablon> &diablon, const char *name, s32 id);
    virtual ~DiablonDesireBase();
    virtual void OnSelect();

    /* 0x14 */ boost::shared_ptr<Diablon> m_diablon;

  private:
    DiablonDesireBase(const DiablonDesireBase &);
    DiablonDesireBase &operator=(const DiablonDesireBase &);
};
CHECK_SIZEOF(Boss::Diablon::Desire::DiablonDesireBase, 0x1C);

} // namespace Desire
} // namespace Diablon
} // namespace Boss

extern "C" {
/* The factories of the five Diablon desires (Move, Wipe, Beam, Bomb and Event, defined in
 * DiablonDesire{Move,Wipe,Beam,Bomb,Event}.cpp). The controller (RegisterDesires, 0x802D5BB8) converts each result
 * from a shared_ptr<DiablonDesireBase> to the shared_ptr<DesireBase> it registers, so each
 * factory returns the base pointer. */
boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_8031C074(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E8434(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E73BC(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E798C(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E7E5C(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
}

#endif
