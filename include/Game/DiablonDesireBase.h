#ifndef GAME_DIABLONDESIREBASE_H
#define GAME_DIABLONDESIREBASE_H

#include "Game/BossDesireBase.h"
#include "Game/Diablon.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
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
