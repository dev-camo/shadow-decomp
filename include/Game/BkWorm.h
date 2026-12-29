#ifndef GAME_BKWORM_H
#define GAME_BKWORM_H

#include "Game/EnemyWalkerCommon.h"
#include "Game/BkWormAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/EnemySetData.h"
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
struct UnkBkWormSetData_801931A8 : public EnemySetDataCommon {
    /* Repeats EnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in BkWormBase's (see EnemySetData). */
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
    /* Node ids for the shots' starting positions, passed to GetNodeMatrix. */
    /* 0x0 */ const int *frames;
    /* 0x4 */ int count;
    /* The weapon kind of the bullets (Weapon::Bullet::Create) and of the weapon that the enemy
     * drops (SpawnScatteringWeapon). */
    /* 0x8 */ Weapon::Kind::Id kind;
};
CHECK_SIZEOF(UnkBkWormWeapon_804C97C0, 0xC);

/* Original RTTI name. Method names are those of the classes that introduce them; the declaration
 * order of the overrides reached through secondary bases is the order of their entries appended to
 * the primary vtable. */
class BkWormBase : public EnemyWalkerCommon {
  public:
    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants and not an enum because the original has no branch in
     * GetWaitMotion, which returns one of two. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_APPEAR = 1;
    static const int MOTION_WAIT_APPEAR = 2;
    static const int MOTION_ATTACK = 3;
    static const int MOTION_DAMAGE = 4;
    static const int MOTION_MOVE = 5;

    BkWormBase();
    virtual ~BkWormBase();
    virtual void UpdateDisplay(float dt);
    virtual ScoreId GetScoreId();
    virtual void CheckAppearance();
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual void OnDeath();
    virtual void CreateRender();
    virtual void PlayDeathEffect();
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual void QueueShadow();
    virtual void PlayWarpEffect();
    virtual int GetWaitMotion() const;
    virtual int GetDamageMotion() const;

    /* For each of the weapon's frames that the display returns, fires a shot from it with the
     * frame's slot (fn_80192608) and empties the slot. For odd slots it also calls PlaySound
     * with SE_EN040_BKWORMSHOOTER. Frames the display does not return are skipped. */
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
    /* Move uses slot 0 at its destination. WaitAppear uses slot 1 at the worm's position. Both play
     * effect 0x83, called "wormhole" in COMMONEFFECT.EFD. The method and field names are
     * inferred. */
    void StopHoleEffect(int index);
    /* Requests a stop for any live effect in the slot before starting its replacement. */
    void PlayHoleEffect(const Vector3 &position, int index);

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
    /* "Worm_Breath" (0x6D) follows frame 0xBBF. UpdateDisplay requests a stop while
     * the worm is hidden. Otherwise it starts the effect if none is live. */
    /* 0x298 */ boost::weak_ptr<Effect::System::EffectElement> m_breathEffect;
    /* 0x2A0 */ boost::weak_ptr<Effect::System::EffectElement> m_holeEffects[2];
    /* Countdown to SE_EN041_BKWORMVOICE1. Starts at a random 8-12 and resets in the same
     * range when it drops below zero. Only counts down while the target is inside the boundary.
     * An update that requests SE_EN042_BKWORMVOICE2 skips the countdown. */
    /* 0x2B0 */ float field_0x2B0;
    /* 0x2B4 */ boost::shared_ptr<Weapon::LockonTarget> field_0x2B4[6];
};
CHECK_SIZEOF(BkWormBase, 0x2E8);

/* Original RTTI name: the BK_WORM gadget. */
class BkWorm : public EnemyTemplate<BkWormBase, BkWormAI> {
  public:
    BkWorm(Task *parent, SetAdapter *owner);
    virtual ~BkWorm();
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);
    virtual bool IsOnDeadlyGround();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF(BkWorm, 0x3A0);

#endif
