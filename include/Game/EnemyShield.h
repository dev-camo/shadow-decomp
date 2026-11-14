#ifndef GAME_ENEMYSHIELD_H
#define GAME_ENEMYSHIELD_H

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

/* The object the shield's methods forward to (placeholder name); its type is not recovered. */
struct UnkEnemyShieldState_801A7478;

/* The member at EnemyShield 0x0 (placeholder name): it holds the pointer to the state, and its
 * destructor (0x801A77FC, USA) passes that pointer to 0x801A7848, which destroys and frees the
 * state. */
class UnkEnemyShieldHolder_801A77FC {
  public:
    ~UnkEnemyShieldHolder_801A77FC();

    /* 0x0 */ UnkEnemyShieldState_801A7478 *m_state;

  private:
    // Not copyable: the destructor frees the state (declared only, as in C++03).
    UnkEnemyShieldHolder_801A77FC(const UnkEnemyShieldHolder_801A77FC &);
    UnkEnemyShieldHolder_801A77FC &operator=(const UnkEnemyShieldHolder_801A77FC &);
};
CHECK_SIZEOF(UnkEnemyShieldHolder_801A77FC, 0x4);

/* Original RTTI name (from the RTTI of its counted block, sp_counted_base_impl<EnemyShield *,
 * checked_deleter<EnemyShield>>): a 4-byte object whose methods work on the state its member at
 * 0x0 holds. The methods below are the ones the EggPawn file calls; their names are
 * placeholders. */
class EnemyShield {
  public:
    /* Calls fn_801A3B58 on the Unk801A35AC at 0x4 of the state, then stores 2 in the state's word
     * at 0xC and clears its word at 0x0 (0x801A7478, USA). */
    void fn_801A7478();
    void fn_801A74C4();
    /* True when the word at 0xC of the state is 1 or more (0x801A74E8, USA). */
    bool fn_801A74E8();
    void fn_801A7508(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);

    /* Creates the state with new, passing it owner, and stores it at 0x0 (0x801A7890, USA;
     * fn_801A752C passes its owner). */
    explicit EnemyShield(Enemy *owner);
    /* Destroys the member at 0x0 (0x801A77B0, USA). */
    ~EnemyShield();

    /* 0x0 */ UnkEnemyShieldHolder_801A77FC field_0x0;

  private:
    // Not copyable: the member at 0x0 frees the state (declared only, as in C++03).
    EnemyShield(const EnemyShield &);
    EnemyShield &operator=(const EnemyShield &);
};
CHECK_SIZEOF(EnemyShield, 0x4);

/* Creates an EnemyShield for owner with the model parts and the id given and the task that runs
 * it, and returns a weak pointer to it (0x801A752C, USA; behaviour inferred from its body). */
extern "C" boost::weak_ptr<EnemyShield> fn_801A752C(Enemy *owner,
                                                    const Unk801A35ACDescriptor *parts, int id);

#endif
