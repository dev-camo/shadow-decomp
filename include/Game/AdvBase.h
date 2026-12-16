#ifndef GAME_ADVBASE_H
#define GAME_ADVBASE_H

#include "layout_check.h"

namespace AdvReal {

/* AdvReal::AdvBase (class name from RTTI): 0x4-byte base class for advertise-mode phases
 * (constructor USA 0x802B5224, destructor USA 0x802B51DC). */
class AdvBase {
  public:
    AdvBase();
    virtual ~AdvBase();
    /* Both return true here (the Logo, MemoryCheck, Movie and Synopsis phases override both). The
     * bool return types are inferred. UnkObject_802B7534::fn_802B74D8 forwards UnkSlot1's result
     * unchanged and AdvFolder::Update tests only its low byte. Nothing tests UnkSlot2's result
     * (fn_802B7498 forwards it and Update ignores it); every phase returns only 0 or 1 from it. */
    virtual bool UnkSlot1();
    virtual bool UnkSlot2();
};
CHECK_SIZEOF(AdvBase, 0x4);

} // namespace AdvReal

#endif
