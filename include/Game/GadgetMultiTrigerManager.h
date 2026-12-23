#ifndef GAME_GADGETMULTITRIGERMANAGER_H
#define GAME_GADGETMULTITRIGERMANAGER_H

#include <dolphin/types.h>
#include "Game/Singleton.h"
/* boost/shared_ptr.hpp before <map>: the original's .sdata holds the tree's two bool constants
 * (USA 0x805E6690) before checked_deleter<TrigerCounter>'s type record (0x805E6694), the order
 * MWCC gives when the boost templates are declared first. */
#include "boost/shared_ptr.hpp"
#include <map>
#include "layout_check.h"

class TrigerCounter;

/* The switch counter (its constructor is at USA 0x801660A0 and its destructor at 0x80165F7C). It
 * keeps a TrigerCounter per communication id, the com id of the gadgets that use it. The North
 * American Xbox release names the class and the id in a check of the function at 0x17E8C0, the
 * counterpart of fn_80165770: "GadgetMultiTrigerManager This ComunicationId is not exist." The
 * methods are named after the functions that implement them. */
class GadgetMultiTrigerManager {
  public:
    GadgetMultiTrigerManager();
    ~GadgetMultiTrigerManager();

    /* True when the id has a counter (behaviour inferred). */
    bool fn_80165944(u8 comunicationId) const;
    /* Adds a counter for the id with the number to reach and the starting count, unless it already
     * has one (behaviour inferred). */
    void fn_80165A08(u8 comunicationId, int target, int count);
    /* Adds delta to the count of the id and, when the count is then at least the target, sets state
     * 1 of the id in the UnkManager_800CB69C (behaviour inferred). The id must already have a
     * counter and its pointer must be live: the lookup (fn_80165770) does not check for the end of
     * the map, and the count is then read through the pointer without a null check; an entry whose
     * TrigerCounter allocation failed holds a null pointer. The state is set on every call that
     * leaves the count at or above the target, not only the first; fn_801690D0 ignores it when the
     * manager has no table. */
    void fn_801658AC(u8 comunicationId, int delta);
    /* When the byte at 0x10 is set, puts every counter back to its starting count (behaviour
     * inferred). Every pointer in the map must then be live, since each is used without a null
     * check. */
    void fn_80165D4C();
    /* Removes every counter and clears the byte at 0x10, when it is set (behaviour inferred). */
    void fn_80165EFC();
    /* Removes every counter and sets the byte at 0x10, when it is clear (behaviour inferred). */
    void fn_80165F3C();

  private:
    /* The counters by id (CounterMap and m_counters: names inferred). */
    typedef std::map<u8, boost::shared_ptr<TrigerCounter> > CounterMap;

    /* Returns a copy of the id's counter. The lookup's result is used without a check against the
     * end of the map. */
    boost::shared_ptr<TrigerCounter> fn_80165770(u8 comunicationId) const;

    /* 0x00 */ CounterMap m_counters;
    /* 0x10 */ u8 field_0x10;
};
CHECK_SIZEOF(GadgetMultiTrigerManager, 0x14);

/* The switch counter accessor (alias and template use inferred). Its 27 instructions at USA
 * (GUPE8P) 0x8012D064 match the character table accessor at 0x800DDF20 apart from addresses.
 * Both construct a local static on first use, register its destructor and cache its address.
 * All nine calls use the copy in CandleStick. */
typedef Sonicteam::System::Singleton<GadgetMultiTrigerManager,
                                     Sonicteam::System::CreateStatic<GadgetMultiTrigerManager> >
    GadgetMultiTrigerManagerSingleton;

#endif
