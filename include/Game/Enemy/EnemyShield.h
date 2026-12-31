#ifndef GAME_ENEMY_ENEMYSHIELD_H
#define GAME_ENEMY_ENEMYSHIELD_H

#include "boost/scoped_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Enemy;
struct EnemyModelDesc;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* The counted block's RTTI names EnemyShield. The nested type and method names are inferred.
 * The task holds a shared pointer to the shield. The enemy keeps the weak pointer that
 * Create returns. */
class EnemyShield {
  public:
    class Impl;

    /* Look up frameId in the owner's model and attach the shield if the frame exists.
     * A non-null owner must have a display. Shield operations assume a live Impl. */
    static boost::weak_ptr<EnemyShield> Create(Enemy *owner, const EnemyModelDesc &parts,
                                               int frameId);

    explicit EnemyShield(Enemy *owner);
    ~EnemyShield();

    /* Release drops the model immediately. Detach lets it fall and fade first. Both
     * clear the borrowed owner pointer, which must stay valid until then. */
    void Release();
    void Detach();
    /* Includes a shield that has already finished or been released. */
    bool IsDetached() const;
    /* Pass a live attack record. The damage left over goes back in param->m_damage. */
    void AbsorbDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);

    /* 0x00 */ boost::scoped_ptr<Impl> m_impl;

  private:
    EnemyShield(const EnemyShield &);
    EnemyShield &operator=(const EnemyShield &);
};
CHECK_SIZEOF(EnemyShield, 0x4);

#endif
