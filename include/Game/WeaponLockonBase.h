#ifndef GAME_WEAPONLOCKONBASE_H
#define GAME_WEAPONLOCKONBASE_H

#include "Game/WeaponBase.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct ColorARGB;

namespace Weapon {

class LockonBaseImpl;
class LockonTarget;

/* Weapon::WeaponLockonBase (class name from RTTI, with Weapon::WeaponBase as its direct base).
 * Constructor (USA (GUPE8P) 0x8005FBEC) allocates the 0x58-byte lock-on helper owned by m_impl;
 * destructor (USA (GUPE8P) 0x8005FB14) releases it through boost::scoped_ptr. Method names are
 * inferred from LockonBaseImpl and call sites. */
class WeaponLockonBase : public WeaponBase {
  public:
    WeaponLockonBase(const boost::weak_ptr<CharInfo> &owner, int maxTargets, Kind::Id kind);
    virtual ~WeaponLockonBase();
    virtual void OnLockon() = 0;
    virtual float OnFire(const boost::shared_ptr<LockonTarget> &target, int frameIndex) = 0;

    void SetDebugColor(const ColorARGB &color);
    void SetSearchRay(Matrix34 *matrix, float range);
    void AddFiredCount(int count);
    /* Tests bit 1 of the lock-on helper's flag word at 0x4 (USA (GUPE8P) 0x8005F8C8; requires
     * m_impl to be non-null). */
    bool IsLockingOn();
    /* Returns the s32 at 0x48 of the lock-on helper (USA (GUPE8P) 0x8005F9A0; requires m_impl to
     * be non-null). */
    int GetFiredCount();
    int GetTargetCount();
    /* Returns the s32 at 0x44 of the lock-on helper (USA (GUPE8P) 0x8005F9EC; requires m_impl to
     * be non-null). */
    int GetMaxTargets();
    /* Clears bit 0 of the lock-on helper's flag word and empties its target list (USA (GUPE8P)
     * 0x8005FA14; requires m_impl to be non-null). */
    void ResetLockon();
    /* Resets bit 0 of the lock-on helper's flag word at 0x4 (USA (GUPE8P) 0x8005FA38; requires
     * m_impl to be non-null). */
    void DisableLockon();
    /* Sets bit 0 of the lock-on helper's flag word at 0x4 (USA (GUPE8P) 0x8005FA68; requires
     * m_impl to be non-null). */
    void EnableLockon();
    /* Sets bit 2 of the lock-on helper's flag word at 0x4 and returns 0.25f (USA (GUPE8P)
     * 0x8005FA98; requires m_impl to be non-null). */
    float StartFire();
    /* Advances lock-on and shot cooldowns, searches for targets while enabled, fires queued
     * shots, and refreshes reticle reference positions (USA (GUPE8P) 0x8005FACC; requires m_impl
     * to be non-null). */
    void TickLockon(float dt);
    /* Non-virtual per-frame lock-on target list maintenance (USA (GUPE8P) 0x8005FAF0; does not
     * override WeaponBase::Update, which stays in slot 2 of WeaponLockonBase's vtable). */
    void UpdateLockon(float dt);

    /* 0x38 */ boost::scoped_ptr<LockonBaseImpl> m_impl;
};
CHECK_SIZEOF(Weapon::WeaponLockonBase, 0x3C);

} // namespace Weapon

#endif
