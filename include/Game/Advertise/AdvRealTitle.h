#ifndef GAME_ADVERTISE_ADVREALTITLE_H
#define GAME_ADVERTISE_ADVREALTITLE_H

#include "Game/Advertise/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace Title {

/* AdvReal::Title::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x80557964):
 * 0x8-byte phase of the title screen and its menus, holding a boost::scoped_ptr<phaseImpl> Pimpl
 * (defined in AdvRealTitle.cpp). */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x38-byte phaseImpl (constructor USA 0x802BCC34). */
    Phase();
    virtual ~Phase();
    /* Forward to phaseImpl (bodies at USA 0x802BE128 and 0x802BD360; requires m_impl
     * non-null). */
    virtual bool Update();
    virtual bool Draw();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace Title
} // namespace AdvReal

#endif
