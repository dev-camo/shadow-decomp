#ifndef GAME_ADVERTISE_ADVREALSTORYLIBRARY_H
#define GAME_ADVERTISE_ADVREALSTORYLIBRARY_H

#include "Game/Advertise/AdvBase.h"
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

    /* Allocates the 0x11C-byte phaseImpl (constructor USA 0x802BA050); when openLibrary is
     * non-zero (MODE_LIBRARY) it opens on the library directly, otherwise on the story menu
     * (MODE_STORY_MODE). */
    Phase(int openLibrary);
    virtual ~Phase();
    /* Forward to phaseImpl (bodies at USA 0x802BC91C and 0x802BBA0C; requires m_impl
     * non-null). */
    virtual bool Update();
    virtual bool Draw();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace StoryLibrary
} // namespace AdvReal

#endif
