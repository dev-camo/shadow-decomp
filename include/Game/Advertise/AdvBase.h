#ifndef GAME_ADVERTISE_ADVBASE_H
#define GAME_ADVERTISE_ADVBASE_H

#include "layout_check.h"

namespace AdvReal {

/* AdvReal::AdvBase (class name from RTTI): 0x4-byte base class for advertise-mode phases
 * (constructor USA 0x802B5224, destructor USA 0x802B51DC). */
class AdvBase {
  public:
    AdvBase();
    virtual ~AdvBase();
    /* Virtual phase hooks (names and bool return types inferred; both return true here, and the
     * nine AdvReal phases override both). AdvModeManager::Update forwards Update's result
     * unchanged and AdvFolder::Update tests only its low byte. Nothing tests Draw's result
     * (AdvModeManager::Draw forwards it and AdvFolder::Update ignores it); every phase returns
     * only 0 or 1 from it. */
    virtual bool Update();
    virtual bool Draw();
};
CHECK_SIZEOF(AdvBase, 0x4);

} // namespace AdvReal

#endif
