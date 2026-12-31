#ifndef GAME_ADVERTISE_ADVREALBATTLEMODE_H
#define GAME_ADVERTISE_ADVREALBATTLEMODE_H

#include "Game/Advertise/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace BattleMode {

/* AdvReal::BattleMode::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x80557A84):
 * 0x8-byte phase of the two player battle menu, holding a boost::scoped_ptr<phaseImpl> Pimpl. */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x4C-byte phaseImpl (constructor USA 0x802C0EB4). */
    Phase();
    virtual ~Phase();
    /* Forward to phaseImpl (bodies at USA 0x802C3FB0 and 0x802C3F68; requires m_impl). */
    virtual bool Update();
    virtual bool Draw();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace BattleMode
} // namespace AdvReal

#endif
