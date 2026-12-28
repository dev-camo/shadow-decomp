#ifndef GAME_BKWORM_H
#define GAME_BKWORM_H

#include "Game/EnemyWalkerCommon.h"
#include "Game/BkWormAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/UnkEnemySetData.h"
#include "Game/WeaponKind.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Task;
class SetAdapter;

namespace Effect {
namespace System {
class EffectElement;
} // namespace System
} // namespace Effect

namespace Weapon {
class LockonTarget;
} // namespace Weapon

/* BkWormBase's placement parameters (placeholder type name): the common enemy entries, then the
 * BK_WORM table's MoveSpeedRatio, WeaponType, AttackTimes and IntervalSec entries, whose defaults
 * the constructor stores. BkWormBase's constructor (0x801931A8) stores all ten defaults itself. */
struct UnkBkWormSetData_801931A8 : public UnkEnemySetDataCommon {
    /* Repeats UnkEnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in BkWormBase's (see UnkEnemySetData). */
    UnkBkWormSetData_801931A8() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        weaponType = 0;
        attackTimes = 1;
        intervalSec = 3.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* 0x1C */ int weaponType; /* 0 to 2: NORMAL, WIDE, BIG (the table's labels) */
    /* 0x20 */ int attackTimes;
    /* 0x24 */ float intervalSec;
};
CHECK_SIZEOF(UnkBkWormSetData_801931A8, 0x28);

/* One entry of the weapon table that WeaponType indexes (placeholder type name). */
struct UnkBkWormWeapon_804C97C0 {
    /* The model frames (name inferred) the shots start from: ids for the display's fn_8019448C. */
    /* 0x0 */ const int *frames;
    /* 0x4 */ int count;
    /* The weapon kind of the bullets (Weapon::Bullet::Create) and of the weapon that the enemy
     * drops (SpawnScatteringWeapon). */
    /* 0x8 */ Weapon::Kind::Id kind;
};
CHECK_SIZEOF(UnkBkWormWeapon_804C97C0, 0xC);

/* Original RTTI name. Method names are the slot placeholders of the classes that introduce them;
 * the declaration order of the overrides reached through secondary bases is the order of their
 * entries appended to the primary vtable. The non-virtual methods keep address placeholders. */
class BkWormBase : public EnemyWalkerCommon {
  public:
    BkWormBase();
    virtual ~BkWormBase();
    virtual void fn_8019B3A8(float dt);
    virtual ScoreId GetScoreId();
    virtual void fn_801A7FA0();
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual void fn_801A84DC();
    virtual void fn_801919C0();
    virtual void fn_801834D4();
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual void fn_801A128C();
    virtual void fn_8019B418();
    virtual int fn_8017E14C() const;
    virtual int fn_8019B4D0() const;

    /* For each of the weapon's frames that the display returns, fires a shot from it with the
     * frame's slot (fn_80192608) and empties the slot; for odd slots it also passes sound 0x6028
     * to fn_8019AA40 (behaviour inferred). Frames the display does not return are skipped. */
    void fn_80192268();
    /* Stores a newly allocated lock-on target in each of the weapon's slots (a null pointer when
     * the allocation fails). When the character info that PlayerManager::GetPlayer returns for
     * g_player1Id still exists, is a Player::PlayerBase and has an m_target, it calls the slot's
     * SetTarget with that object's Target and then its CreateMark, through the stored pointer
     * without testing it (behaviour inferred). */
    void fn_80192394();
    /* When frame is not null, shoots a bullet of kind at target (Weapon::Bullet::Create). The owner
     * is the enemy's weak pointer at 0x38, the side Side::Enemy, the position the frame's
     * translation, the direction the frame applied to (0, 0, -1) and the shooter's velocity
     * g_zeroVector (behaviour inferred). */
    void fn_80192608(Matrix34 *frame, const boost::shared_ptr<Weapon::LockonTarget> &target,
                     Weapon::Kind::Id kind);
    /* Move uses slot 0 at the point the worm faces. WaitAppear uses slot 1 at the worm's
     * position. Both play effect 0x83. The method and field names are inferred. */
    void StopBurrowEffect(int index);
    /* Requests a stop for any live effect in the slot before starting its replacement. */
    void PlayBurrowEffect(const Vector3 *position, int index);

    /* IntervalSec in the BK_WORM table gives the initial delay in WaitAppear. The PS2
     * getter is at 0x3DD4F0 in SLUS-21261. The GameCube copy follows WaitAppear::Enter (USA
     * 0x801832F8). The name, const qualifier and inline definition are inferred. */
    float GetIntervalSec() const {
        return m_setData.intervalSec;
    }

    /* The class's own name, which no function uses, so the linker dropped the pointer. Its string
     * stands between the parameter groups and the model tables (USA (GUPE8P) 0x804C9814), ahead of
     * the file's type names, and BkWormBase's type information shares it. The North American Xbox
     * release keeps the pointer (0x4FD898), which nothing reads there either. */
    static const char *s_name;

    /* 0x270 */ UnkBkWormSetData_801931A8 m_setData;
    /* Effect 0x6D on frame 0xBBF: slot 0x10 starts it when the enemy's status slot 0x40 returns
     * false and the previous one has expired, and requests its stop when that slot returns true. */
    /* 0x298 */ boost::weak_ptr<Effect::System::EffectElement> m_nodeEffect;
    /* 0x2A0 */ boost::weak_ptr<Effect::System::EffectElement> m_burrowEffects[2];
    /* Starts at a random 8-12. In updates that do not pass sound 0x602A, slot 0x10 subtracts dt
     * when IsInBoundary accepts the vector of the control component's slot 0x10; when the result
     * is below 0 it is reset to a random 8-12 and sound 0x6029 goes to fn_8019A954. */
    /* 0x2B0 */ float field_0x2B0;
    /* 0x2B4 */ boost::shared_ptr<Weapon::LockonTarget> field_0x2B4[6];
};
CHECK_SIZEOF(BkWormBase, 0x2E8);

/* Original RTTI name: the BK_WORM gadget. */
class BkWorm : public EnemyTemplate<BkWormBase, BkWormAI> {
  public:
    BkWorm(Task *parent, SetAdapter *owner);
    virtual ~BkWorm();
    virtual void fn_8019B35C(SetAdapter *owner);
    virtual void fn_8019B360(SetAdapter *owner);
    virtual bool fn_80187CBC();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF(BkWorm, 0x3A0);

#endif
