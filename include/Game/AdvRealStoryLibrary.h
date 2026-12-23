#ifndef GAME_ADVREALSTORYLIBRARY_H
#define GAME_ADVREALSTORYLIBRARY_H

#include "Game/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace StoryLibrary {

/* AdvReal::StoryLibrary::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x8055792C):
 * 0x8-byte phase of the title screen's story menu and story library, holding a
 * boost::scoped_ptr<phaseImpl> Pimpl (defined in AdvRealStoryLibrary.cpp). */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x11C-byte phaseImpl (constructor USA 0x802BA050).
     * UnkObject_802B7534::fn_802B6470 passes 0 for MODE_STORY_MODE (open on the story menu) and 1
     * for MODE_LIBRARY (open on the library). */
    Phase(int arg);
    virtual ~Phase();
    /* Forward to phaseImpl (bodies at USA 0x802BC91C and 0x802BBA0C; requires m_impl
     * non-null). */
    virtual bool UnkSlot1();
    virtual bool UnkSlot2();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace StoryLibrary
} // namespace AdvReal

#endif
