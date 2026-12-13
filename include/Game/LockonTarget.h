#ifndef GAME_LOCKONTARGET_H
#define GAME_LOCKONTARGET_H

#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
struct Fn8040Vector3;
class Target;

namespace Weapon {

class LockonMark;

/* Weapon::LockonTarget (class name from the RTTI of its shared_ptr control block). Method names
 * are placeholders. */
class LockonTarget {
  public:
    LockonTarget();
    ~LockonTarget();

    bool fn_80061110();
    void fn_800610B4(const Fn8040Vector3 &offset);
    /* Returns field_0x0: the body at USA (GUPE8P) 0x80061050 only returns, leaving the object's
     * address as the result, and BulletSatelliteLaser::SatelliteLaser's constructor locks that
     * result as a weak pointer to a Target. The const qualifiers are inferred. */
    const boost::weak_ptr<Target> &fn_80061050() const;
    /* Assigns object to field_0x0 (behaviour inferred from its body; the const reference is
     * inferred, as the bytes do not distinguish it from a pointer). */
    void fn_80061054(const boost::weak_ptr<Target> &object);
    void fn_80060FB4();
    /* Creates the Weapon::LockonMark task, which stores itself in field_0x8 (behaviour inferred). */
    void fn_80060F70();
    void fn_80060F20();
    void fn_80060E58(const boost::weak_ptr<CharInfo> &attacker);

    /* 0x0 */ boost::weak_ptr<Target> field_0x0;
    /* The mark that fn_80060F70 creates stores itself here; the constructor clears it. */
    /* 0x8 */ LockonMark *field_0x8;
};
CHECK_SIZEOF(Weapon::LockonTarget, 0xC);

} // namespace Weapon

#endif
