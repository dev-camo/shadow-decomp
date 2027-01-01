#ifndef GAME_WEAPON_WEAPONLOCKONBASE_H
#define GAME_WEAPON_WEAPONLOCKONBASE_H

#include "Game/Weapon/WeaponBase.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct ColorARGB;

namespace Weapon {

class LockonBaseImpl;
class LockonTarget;

/* Weapon::WeaponLockonBase (class name from RTTI, with Weapon::WeaponBase as its direct base): the
 * base class of the weapons that lock on to several targets and then shoot at them one after the
 * other. The functions that are not virtual pass on to a LockonBaseImpl
 * (WeaponLockonBase.cpp), which does the work. The names are inferred. */
class WeaponLockonBase : public WeaponBase {
  public:
    WeaponLockonBase(const boost::weak_ptr<CharInfo> &owner, int maxTargets, Kind::Id kind);
    virtual ~WeaponLockonBase();
    /* Called for every new target. */
    virtual void OnLockon() = 0;
    /* Shoots at target, which has the index shotIndex among the targets, and returns the seconds
     * until the next shot. target is empty when the weapon fires without having found one. */
    virtual float OnFire(const boost::shared_ptr<LockonTarget> &target, int shotIndex) = 0;

    /* The colour of the line that shows the search ray (DrawDebugLine). Alpha 0 hides it. */
    void SetDebugColor(const ColorARGB &color);
    /* The targets are searched from the position of matrix along its z axis, as far as range. */
    void SetSearchRay(Matrix34 *matrix, float range);
    /* Counts count more fired shots and goes on to the next target. */
    void AddFiredCount(int count);
    /* True while the weapon searches for targets: when that is enabled and it is not firing. */
    bool IsLockingOn();
    /* The number of shots fired since the last UpdateLockon. */
    int GetFiredCount();
    int GetTargetCount();
    int GetMaxTargets();
    /* Stops the search and forgets the targets. */
    void ResetLockon();
    /* Stop and start the search for targets. */
    void DisableLockon();
    void EnableLockon();
    /* Lets TickLockon shoot at the targets. Returns the seconds until the weapon may lock on again,
     * 0.25. */
    float StartFire();
    /* Searches for a target while that is enabled, shoots at the targets after StartFire, and moves
     * their marks. */
    void TickLockon(float dt);
    /* Starts a new count of the fired shots and forgets the targets that no longer exist. The
     * weapons call it at the start of their Update. */
    void UpdateLockon(float dt);

    /* 0x38 */ boost::scoped_ptr<LockonBaseImpl> m_impl;
};
CHECK_SIZEOF_GC(Weapon::WeaponLockonBase, 0x3C);

} // namespace Weapon

#endif
