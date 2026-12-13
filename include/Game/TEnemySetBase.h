#ifndef GAME_TENEMYSETBASE_H
#define GAME_TENEMYSETBASE_H

#include "Game/EnemySetFunc.h"
#include "Game/EnemyReferer.h"
#include "Game/TBlockManage.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* Original RTTI name. Replaces the first nine EnemySetFunc slots and adds the virtual destructor
 * (0x30). */
class TEnemySetBase : public virtual EnemyReferer, public EnemySetFunc {
  public:
    /* The original (0x801A7400) stores 1 at 0x8, clears the two words at 0xC (0x8003A118) and
     * clears the bytes at 0x14 and 0x15. */
    TEnemySetBase();

    // Slots 0x08, 0x0C, 0x10 and 0x28 are defined in the class: the DOL keeps the EggPawn file's
    // copies (0x8017B538-0x8017B554, USA), among that file's copies for EggPawn's vtable.
    virtual bool fn_8018EBA0() {
        return field_0x14;
    }
    virtual bool fn_8019B350() {
        return field_0x15;
    }
    virtual void fn_80180BE4() {
        field_0x14 = 1;
    }
    virtual void fn_8019B358();
    virtual void fn_80187CB8();
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B364(float);
    virtual bool fn_8019B368() {
        return field_0x8 >= 3;
    }
    virtual ~TEnemySetBase();

    void fn_801A724C(UnkGadgetOwner_800C9CD0 *owner);

    /* 0x08 */ int field_0x8;
    /* 0x0C */ boost::shared_ptr<TBlockManage::forBlockCheck> field_0xC;
    /* 0x14 */ bool field_0x14;
    /* 0x15 */ bool field_0x15;
};
CHECK_OFFSETOF(TEnemySetBase, field_0x8, 0x8);
CHECK_OFFSETOF(TEnemySetBase, field_0x15, 0x15);
CHECK_SIZEOF(TEnemySetBase, 0x1C);

#endif
