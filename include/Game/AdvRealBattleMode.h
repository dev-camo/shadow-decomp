#ifndef GAME_ADVREALBATTLEMODE_H
#define GAME_ADVREALBATTLEMODE_H

#include "Game/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace BattleMode {

/* AdvReal::BattleMode::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x80557A84):
 * 0x8-byte advertise-mode phase holding a boost::scoped_ptr<phaseImpl> Pimpl. Only the
 * constructor and destructor, which the phase holder UnkObject_802B7534 uses, are declared here. */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x4C-byte phaseImpl (constructor USA 0x802C0EB4). */
    Phase();
    ~Phase();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace BattleMode
} // namespace AdvReal

#endif
