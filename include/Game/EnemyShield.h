#ifndef GAME_ENEMYSHIELD_H
#define GAME_ENEMYSHIELD_H

#include "boost/scoped_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Enemy;
struct Unk801A35ACDescriptor;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* The 0x3C-byte state owned by EnemyShield (placeholder name; internal to EnemyShield.cpp). */
struct UnkEnemyShieldState_801A7478;

/* Original RTTI name (from the RTTI of its counted block, sp_counted_base_impl<EnemyShield *,
 * checked_deleter<EnemyShield>>): a 4-byte object whose methods work on the state its scoped_ptr
 * holds. The methods below are the ones the EggPawn file calls; their names are placeholders. */
class EnemyShield {
  public:
    /* Calls fn_801A3B58 on the Unk801A35AC at 0x4 of the state, then stores 2 in the state's word
     * at 0xC and clears its word at 0x0 (0x801A7478, USA). All four methods below dereference
     * m_impl unchecked (requiring successful state allocation in the constructor); fn_801A7508 also
     * dereferences param unchecked. */
    void fn_801A7478();
    void fn_801A74C4();
    /* True when the word at 0xC of the state is 1 or more (0x801A74E8, USA). */
    bool fn_801A74E8();
    void fn_801A7508(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);

    /* Creates the state with new, passing it owner, and stores it at 0x0 (0x801A7890, USA;
     * fn_801A752C passes its owner). The state stores owner as a borrowed raw pointer while
     * EnemyShieldTask holds a shared_ptr to the shield; while that pointer is retained, owner
     * must remain live (attached updates read owner->field_0xEC for alpha and detachment reads
     * fn_8017C684(owner) for rotation), or the shield must be detached (fn_801A74C4) or cleared
     * (fn_801A7478) before owner teardown. */
    explicit EnemyShield(Enemy *owner);
    /* Destroys the scoped_ptr at 0x0 (0x801A77B0, USA). */
    ~EnemyShield();

    /* 0x0 */ boost::scoped_ptr<UnkEnemyShieldState_801A7478> m_impl;

  private:
    // Not copyable: boost::scoped_ptr is non-copyable (declared only, as in C++03).
    EnemyShield(const EnemyShield &);
    EnemyShield &operator=(const EnemyShield &);
};
CHECK_SIZEOF(EnemyShield, 0x4);

/* Creates an EnemyShield for owner with the model parts and the id given and the task that runs
 * it, and returns a weak pointer to it (0x801A752C, USA; behaviour inferred from its body). parts
 * must refer to a live descriptor even when the allocation fails (all three direct callers pass
 * one at sp+0x10). When EnemyShield allocation succeeds, requires non-null m_impl (plus non-null
 * owner->m_display when owner is non-null). */
extern "C" boost::weak_ptr<EnemyShield> fn_801A752C(Enemy *owner,
                                                    const Unk801A35ACDescriptor &parts, int id);

#endif
