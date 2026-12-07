#ifndef GAME_WEAPONLOCKONBASE_H
#define GAME_WEAPONLOCKONBASE_H

#include "Game/WeaponBase.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct UnkDebugColor_802E0E84;

namespace Weapon {

class LockonTarget;

/* Weapon::WeaponLockonBase (class name from RTTI, with Weapon::WeaponBase as its direct base).
 * Constructor (USA 0x8005FBEC) passes owner, weaponType and 3 to WeaponBase and allocates the
 * 0x58-byte lock-on helper stored at 0x38; destructor (USA 0x8005FB14) releases field_0x38 via
 * fn_8005FB7C. */
class WeaponLockonBase : public WeaponBase {
  public:
    WeaponLockonBase(const boost::weak_ptr<CharInfo> &owner, int lockonType, int weaponType);
    virtual ~WeaponLockonBase();
    virtual void Update(float dt);
    virtual void fn_80276BB4() = 0;
    virtual float fn_80276BE4(const boost::shared_ptr<LockonTarget> &target, int frameIndex) = 0;

    void fn_8005F830(const UnkDebugColor_802E0E84 &color);
    void fn_8005F854(Fn8040Matrix34 *matrix, float range);
    void fn_8005F878(int count);
    /* Tests bit 1 of the lock-on helper's flag word at 0x4 (USA 0x8005F8C8; requires field_0x38
     * to be non-null). */
    bool fn_8005F8C8();
    /* Returns the s32 at 0x48 of the lock-on helper (USA 0x8005F9A0; requires field_0x38 to be
     * non-null). */
    int fn_8005F9A0();
    int fn_8005F9C8();
    /* Resets bit 0 of the lock-on helper's flag word at 0x4 (USA 0x8005FA38; requires field_0x38
     * to be non-null). */
    void fn_8005FA38();
    /* Sets bit 0 of the lock-on helper's flag word at 0x4 (USA 0x8005FA68; requires field_0x38 to
     * be non-null). */
    void fn_8005FA68();
    /* Sets bit 2 of the lock-on helper's flag word at 0x4 and returns 0.25f (USA 0x8005FA98;
     * requires field_0x38 to be non-null). */
    float fn_8005FA98();
    void fn_8005FACC(float dt);

    /* 0x38 */ void *field_0x38;
};
CHECK_SIZEOF(Weapon::WeaponLockonBase, 0x3C);

} // namespace Weapon

#endif
