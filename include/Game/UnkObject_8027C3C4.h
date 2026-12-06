#ifndef GAME_UNKOBJECT_8027C3C4_H
#define GAME_UNKOBJECT_8027C3C4_H

#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The three values that fn_8027C3C4 passes to SetGenerator::Manager's constructor
 * (placeholder name; the original type is unknown). Its two known users zero the block, then store
 * their values one by one. The BA GUNSHIP and SET GENERATOR gadgets fill it from their parameters
 * "ComId", "num" and "delay", so the member names are inferred from those. */
struct UnkObjectParams_8027C3C4 {
    UnkObjectParams_8027C3C4() : comId(0), num(0), delay(0.0f) {}

    /* 0x0 */ s32 comId;
    /* 0x4 */ s32 num;
    /* 0x8 */ float delay;
};
CHECK_SIZEOF(UnkObjectParams_8027C3C4, 0xC);

/* The 0x1C-byte implementation object that SetGenerator::Manager's constructor allocates and
 * constructs from the parameters (0x8027CB14; placeholder name). */
class UnkObjectInner_8027CB14;

namespace SetGenerator {

/* SetGenerator::Manager (class name from RTTI): 4-byte handle owning an UnkObjectInner_8027CB14
 * instance. Allocated and returned in a boost::shared_ptr by fn_8027C3C4. */
class Manager {
  public:
    explicit Manager(UnkObjectParams_8027C3C4 &params);
    ~Manager();

    /* Returns the inner implementation pointer (name inferred). */
    UnkObjectInner_8027CB14 *GetImpl() const;
    /* Returns the remaining spawn count from offset 0xC of the inner object (requires non-null
     * field_0x0). */
    s32 fn_8027C5F8() const;
    /* Tests bit 3 (finished) of the flags at 0x18 of the inner object (requires non-null
     * field_0x0). */
    bool fn_8027C624() const;
    /* Clear (fn_8027C650) or set (fn_8027C67C) bit 0 of the flags at 0x18 of the inner object
     * (require non-null field_0x0). */
    void fn_8027C650();
    void fn_8027C67C();
    /* Passes dt to the update of the inner object (fn_8027C7DC; requires non-null field_0x0). */
    void fn_8027C6A8(float dt);

    /* 0x0 */ boost::scoped_ptr<UnkObjectInner_8027CB14> field_0x0;
};
CHECK_SIZEOF(Manager, 0x4);

} // namespace SetGenerator

extern "C" {
/* Creates a SetGenerator::Manager from params and returns it in a shared pointer; the pointer is
 * null when allocation fails. */
boost::shared_ptr<SetGenerator::Manager> fn_8027C3C4(UnkObjectParams_8027C3C4 &params);
}

#endif
