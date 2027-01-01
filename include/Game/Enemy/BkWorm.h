#ifndef GAME_ENEMY_BKWORM_H
#define GAME_ENEMY_BKWORM_H

#include "Game/Enemy/EnemyWalkerCommon.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/Enemy/AI/BkWormAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "Game/Enemy/EnemySetData.h"
#include "Game/Weapon/WeaponKind.h"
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

/* BkWormBase's placement parameters (type name inferred): the common enemy entries, then the
 * BK_WORM table's MoveSpeedRatio, WeaponType, AttackTimes and IntervalSec entries, whose defaults
 * the constructor stores. BkWormBase's constructor (0x801931A8) stores all ten defaults itself. */
struct BkWormSetData : public EnemySetDataCommon {
    /* Repeats EnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in BkWormBase's (see EnemySetData). */
    BkWormSetData() {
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
    /* 0x1C */ int weaponType; /* a BkWormBase::WeaponType */
    /* 0x20 */ int attackTimes;
    /* 0x24 */ float intervalSec;
};
CHECK_SIZEOF(BkWormSetData, 0x28);

/* What the worm shoots with each WeaponType, and from where (type name inferred). */
struct BkWormWeaponParam {
    /* The nodes of the model that the shots start from, for GetNodeMatrix. */
    /* 0x0 */ const BkWormNode::Id *nodeIds;
    /* 0x4 */ int nodeCount;
    /* The weapon kind of the bullets (Weapon::Bullet::Create) and of the weapon that the enemy
     * drops (SpawnScatteringWeapon). */
    /* 0x8 */ Weapon::Kind::Id kind;
};
CHECK_SIZEOF(BkWormWeaponParam, 0xC);

/* Original RTTI name. Method names are those of the classes that introduce them; the declaration
 * order of the overrides reached through secondary bases is the order of their entries appended to
 * the primary vtable. */
class BkWormBase : public EnemyWalkerCommon {
  public:
    /* The values of BkWormSetData::weaponType, named after the labels of the table. */
    enum WeaponType { WEAPON_NORMAL = 0, WEAPON_WIDE = 1, WEAPON_BIG = 2 };

    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants and not an enum because the original has no branch in
     * GetWaitMotion, which returns one of two. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_APPEAR = 1;
    static const int MOTION_WAIT_APPEAR = 2;
    static const int MOTION_ATTACK = 3;
    static const int MOTION_DAMAGE = 4;
    static const int MOTION_MOVE = 5;

    /* The holes in the ground, named after the states that use them: Move digs one at its
     * destination, and WaitAppear one at the worm's position. */
    enum Hole { HOLE_MOVE = 0, HOLE_APPEAR = 1, HOLE_COUNT = 2 };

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

    /* Shoots a bullet from each of the weapon's nodes at the lock-on target with the same index and
     * lets go of the target (name inferred). For odd indices it also plays SE_EN040_BKWORMSHOOTER.
     * Nodes for which GetNodeMatrix returns null are skipped. */
    void Shoot();
    /* Stores a newly allocated lock-on target for each of the weapon's nodes (a null pointer when
     * the allocation fails). When the character info that PlayerManager::GetPlayer returns for
     * g_player1Id still exists, is a Player::PlayerBase and has an m_target, the lock-on target
     * gets that object's Target and a mark, through the stored pointer without a test for null
     * (name inferred). */
    void LockOn();
    /* When frame is not null, shoots a bullet of kind at target (Weapon::Bullet::Create). The owner
     * is the enemy's weak pointer at 0x38, the side Side::Enemy, the position the frame's
     * translation, the direction the frame applied to (0, 0, -1) and the shooter's velocity
     * g_zeroVector (name inferred). */
    void ShootBullet(Matrix34 *frame, const boost::shared_ptr<Weapon::LockonTarget> &target,
                     Weapon::Kind::Id kind);
    /* Both holes have COMMON_EFFECT_WORMHOLE. The method and field names are inferred. */
    void StopHoleEffect(Hole hole);
    /* Requests a stop for the hole's live effect, if there is one, before starting its
     * replacement. */
    void PlayHoleEffect(const Vector3 &position, Hole hole);

    /* Matching workaround: this inline getter is inferred. The PS2 release (SLUS-21261) stores a
     * word in the constructor (0x3DBDE4), but the five functions that use the weapon type load one
     * byte (0x3DB744 in OnDeath). In USA (GUPE8P), OnDeath loads the type at 0x80192DEC, before it
     * builds the arguments of SpawnScatteringWeapon. Reading the member there, with or without a
     * cast, moves the load behind them. Revisit if a build retains the getter. */
    WeaponType GetWeaponType() const {
        return static_cast<WeaponType>(m_setData.weaponType);
    }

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

    /* 0x270 */ BkWormSetData m_setData;
    /* COMMON_EFFECT_WORM_BREATH follows the head. UpdateDisplay requests a stop while the worm
     * is hidden. Otherwise it starts the effect if none is live. */
    /* 0x298 */ boost::weak_ptr<Effect::System::EffectElement> m_breathEffect;
    /* 0x2A0 */ boost::weak_ptr<Effect::System::EffectElement> m_holeEffects[HOLE_COUNT];
    /* Countdown to SE_EN041_BKWORMVOICE1. Starts at a random 8-12 and resets in the same
     * range when it drops below zero. Only counts down while the target is inside the boundary.
     * An update that requests SE_EN042_BKWORMVOICE2 skips the countdown. */
    /* 0x2B0 */ float m_voiceTimer;
    /* For each shot, from LockOn to Shoot. */
    /* 0x2B4 */ boost::shared_ptr<Weapon::LockonTarget> m_lockonTargets[6];
};
CHECK_SIZEOF_GC(BkWormBase, 0x2E8);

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
CHECK_SIZEOF_GC(BkWorm, 0x3A0);
CHECK_SIZEOF_PS2(BkWorm, 0x460);

#endif
