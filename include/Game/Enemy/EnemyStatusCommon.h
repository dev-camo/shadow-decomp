#ifndef GAME_ENEMY_ENEMYSTATUSCOMMON_H
#define GAME_ENEMY_ENEMYSTATUSCOMMON_H

#include "Game/Common/AttackLevel.h"
#include "Game/System/Callback.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Enemy/EnemyReferer.h"
#include "Game/System/FlagHistory.h"
#include "Game/Enemy/MotionSequenceModule.h"
#include "Game/Common/ScoreData.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Enemy;
class EnemyTarget;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace SonicteamUSA {
namespace System {
namespace Collision {
class CollisionResultList;
} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* Original name, from the type name of the boost::bind expression in EnemyStatusCommon::OnAppear
 * (.rodata 0x804CCA90, USA), which binds slot 0xD0 with an EnemyColliDetectArgs & argument.
 * EnemyCharaColliModule::DispatchHits builds one on its stack from its collision object's hit list
 * and the collision object itself. */
struct EnemyColliDetectArgs {
    /* 0x0 */ SonicteamUSA::System::Collision::CollisionResultList *m_hits;
    /* 0x4 */ SonicteamUSA::System::CharaColli::CharaColliBase *m_collision;
};
CHECK_SIZEOF(EnemyColliDetectArgs, 0x8);

/* Original class name, from the type name of the boost::bind expression in this class's Create
 * (.rodata 0x804CC9C0, USA (GUPE8P)), which binds one of its members to itself with an
 * AttackCallbackParam & argument. EnemyStatusCommon holds one at 0x08. Its constructor sets the
 * enemy pointer here and in m_motionSequence (0x8018F314 and 0x8018F320, USA). */
class EnemyCharaColliModule : public EnemyReferer {
  public:
    EnemyCharaColliModule();
    ~EnemyCharaColliModule();

    // Create falls back to a sphere if the enemy has no collision data or the manager
    // cannot create the object from it. It binds OnHitBefore and OnDamage if it can lock
    // the new object's attack. Method names inferred.
    void Create();
    void Release();

    // A selector of -1 switches the object itself. BkChaos also switches a range by its id.
    void Enable(u32 selector);
    void Disable(u32 selector);
    // Applies the same flags to every range.
    void SetRangeFlags(int flags);
    // SetSize with -2 changes the first range. BkChaos, the only caller, has a sphere there.
    void SetRadius(float radius);

    void SetAttackStrength(AttackLevel strength);
    void SetDefense(AttackLevel defense);
    // Both set the same two flags. AI states call the first through EnemyStatFunc.
    // Death, revival and a GunSoldier starting in Hinshi use the second. The PS2 release
    // (SLUS-21261) also has both bodies at 0x3C4D80 and 0x3C4FA0.
    void SetAttackAndDamageEnabled(bool attackEnabled, bool damageEnabled);
    void SetLifeStateAttackFlags(bool attackEnabled, bool damageEnabled);

    // The enemy's status can change the initial result of ATTACK_RESULT_BLOCKED.
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    // Stores the offset from the attacker to the hit point. While the enemy's damage
    // timer runs, it cancels hits on players.
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void DispatchHits();

    /* 0x04 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_collision;
    /* OnAppear binds EnemyStatusCommon::OnColliDetect (slot 0xD0) here. */
    /* 0x0C */ CallbackSlot<void, EnemyColliDetectArgs &> m_detectCallback;

  private:
    // This also prevents copying the enclosing EnemyStatusCommon. A memberwise copy
    // would leave the attack callbacks bound to the old module and m_detectCallback
    // bound to the old status object. The original declarations are unknown.
    EnemyCharaColliModule(const EnemyCharaColliModule &);
    EnemyCharaColliModule &operator=(const EnemyCharaColliModule &);
};
CHECK_OFFSETOF(EnemyCharaColliModule, m_enemy, 0x0);
CHECK_SIZEOF(EnemyCharaColliModule, 0x18);

/* Original RTTI name. Its RTTI base list (0x8053ACD0, USA) has EnemyReferer at 0x3C and
 * MotionSequenceModule at 0x0. EnemyStatusCommon's constructor stores the enemy in the EnemyReferer
 * pointer. Its vtable (0x8053ACE4, USA) replaces the destructor and both of MotionSequenceModule's
 * virtual functions. The copies of its constructor and destructor (0x8018F3AC, 0x8018EAA4) follow
 * EnemyStatusCommon's (0x8018F294, 0x8018EA30). The destructor is defined in the class: the vtable
 * is in EnemyStatusCommon's file, where IsLoopFinished is defined, and the destructor's copy is
 * not. The constructor is defined in the class too: its copy is in BkSoldier's file, behind its
 * only caller. */
class EnemyMotionSequenceModule : public MotionSequenceModule, public EnemyReferer {
  public:
    /* Clears the EnemyReferer pointer and field_0x40 (0x8018F3AC, USA). */
    EnemyMotionSequenceModule() {
        field_0x40 = false;
    }
    virtual ~EnemyMotionSequenceModule() {}
    /* Slot 0x0C (USA (GUPE8P) 0x801A9314). Ends a loop with MOTION_LOOP_IN_AIR when the enemy is
     * not in the air. Any other with MOTION_LOOP_RANDOM ends when it has gone more than
     * RandomInt(4) + 2 rounds, a new number in every frame. */
    virtual bool IsLoopFinished();
    /* Slot 0x10 (0x801A9288, USA). Clears field_0x40 and selects the enemy's wait motion as it is
     * now, not m_defaultSequence. */
    virtual bool SelectDefaultSequence();

    /* Takes the table and the wait motion, the default sequence, from the enemy's parameters and
     * selects the wait motion. Inline: the PS2 release (SLUS-21261) has it expanded in its only
     * caller, EnemyStatusCommon::SetupStatus (0x3C4930), with calls to the two setters. It is
     * defined in EnemyStatusCommon.cpp, where Enemy is complete; its copy (0x801A9214, USA)
     * stands behind that caller. */
    void Initialize();

    /* 0x40 */ bool field_0x40;
};
CHECK_SIZEOF(EnemyMotionSequenceModule, 0x44);

/* Original RTTI name. Its vtable replaces all 44 EnemyStatFunc slots, then adds GetScoreId
 * (pure at 0xB8), the virtual destructor (0xBC), four damage hooks and OnColliDetect. */
class EnemyStatusCommon : public virtual EnemyReferer, public EnemyStatFunc {
  public:
    /* Constructs and initialises the members. Defined in the class: the DOL keeps the BkSoldier
     * file's copy (0x8018F294, USA), and BkChaos.cpp and EggPierrot.cpp compile one too. The linker
     * leaves the space of the vtables that it drops from the .data of those two files, and two of
     * them come with this constructor and the movement component's: EnemyStatFunc's (0xB8 bytes)
     * and EnemyMoveFlyer's or EnemyMoveWalker's (0x38). */
    EnemyStatusCommon() {
        m_charaColli.SetEnemy(m_enemy);
        m_motionSequence.SetEnemy(m_enemy);
        m_hasAppeared = false;
        m_isHidden = true;
        m_requestedMotion = -1;
        m_damageTaken = false;
        m_knockbackPending = false;
        m_lethalDamage = false;
        m_pushOutEnabled = true;
        m_fullHp = 0.0f;
        m_hp = 0.0f;
        field_0x88.Reset(false);
        m_damagedFlag.Reset(false);
        m_knockedBackFlag.Reset(false);
        m_inAirFlag.Reset(false);
        m_deadFlag.Reset(false);
        m_damageTimer = 0.0f;
    }

    // Matching workaround: slots 0xB8 and 0xBC are declared before the EnemyStatFunc overrides.
    // MWCC creates a derived class's adjustment thunks in this class's declaration order: this
    // order gives BkWorm's thunks (0x8019339C-0x801933BC, USA) their original order, which
    // declaring the added slots after the overrides does not. The slot offsets are the same
    // either way. Revisit if a later file shows a different order.
    virtual ScoreId GetScoreId() = 0; /* what the enemy is worth (name inferred) */
    // Defined in the class: the original keeps this class's vtable (0x8053ABFC, USA) in this
    // class's file, so its first virtual function defined out of line is in that file, while the
    // destructor's copy (0x8018EA30) is in another file.
    virtual ~EnemyStatusCommon() {}
    virtual void SetupStatus();
    virtual void OnAppear();
    virtual void BeginStatusUpdate(float);
    virtual void CheckMotionEnd(float);
    virtual void UpdateMotionSequence(float);
    virtual void EndStatusUpdate(float);
    // The members defined in the class have no out-of-line definition: the DOL keeps the EggPawn
    // file's copies (0x8017B61C-0x8017B8D4, USA), among that file's copies for EggPawn's vtable,
    // in the order in which they are declared here (the order the compiler emits them in).
    /* Selects the sequence with the index motion in the enemy's table, or for any negative index
     * the enemy's present wait motion, to play from the start, and returns SelectSequence's result.
     * Only when restart is false and motion is the index that is selected already, it leaves the
     * sequence as it is and returns true without looking at the table. */
    virtual bool SetMotion(int motion, bool restart) {
        m_requestedMotion = motion;
        bool selected;
        if (motion < 0) {
            selected = m_motionSequence.SelectDefaultSequence();
        } else {
            m_motionSequence.field_0x40 = false;
            if (restart) {
                selected = m_motionSequence.SelectSequence(motion);
            } else if (motion != m_motionSequence.m_sequenceIndex) {
                selected = m_motionSequence.SelectSequence(motion);
            } else {
                selected = true;
            }
        }
        return selected;
    }
    virtual int GetCurrentMotion() const {
        return m_motionSequence.m_sequenceIndex;
    }
    virtual bool IsSequenceFinished() {
        return m_motionSequence.m_finished;
    }
    virtual bool IsMotionEnd() {
        return m_motionSequence.m_motionEnded;
    }
    virtual void SetAppeared(bool appeared) {
        m_hasAppeared = appeared;
    }
    virtual void SetHidden(bool hidden) {
        m_isHidden = hidden;
    }
    virtual bool HasAppeared() {
        return m_hasAppeared;
    }
    virtual void CheckAppearance();
    virtual bool IsHidden() {
        return m_isHidden;
    }
    virtual bool IsDamageTimerActive();
    virtual bool fn_8017B730() {
        return field_0x88.GetCurrent();
    }
    virtual bool IsDamaged() {
        return m_damagedFlag.GetCurrent();
    }
    virtual bool IsKnockedBack() {
        return m_knockedBackFlag.GetCurrent();
    }
    virtual bool IsInAir() {
        return m_inAirFlag.GetCurrent();
    }
    virtual bool IsDead() {
        return m_deadFlag.GetCurrent();
    }
    virtual bool fn_8017B758() {
        return field_0x88.GetPrevious();
    }
    virtual bool WasDamaged() {
        return m_damagedFlag.GetPrevious();
    }
    virtual bool WasKnockedBack() {
        return m_knockedBackFlag.GetPrevious();
    }
    virtual bool WasInAir() {
        return m_inAirFlag.GetPrevious();
    }
    virtual bool WasDead() {
        return m_deadFlag.GetPrevious();
    }
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual int GetDamageDirection() const {
        return m_damageDirection;
    }
    virtual bool TakeDamage(float);
    virtual void SetPushOutEnabled(bool enabled) {
        m_pushOutEnabled = enabled;
    }
    virtual void SetAttackStrength(AttackLevel strength) {
        m_charaColli.SetAttackStrength(strength);
    }
    virtual void SetDefense(AttackLevel defense) {
        m_charaColli.SetDefense(defense);
    }
    virtual void SetAttackAndDamageEnabled(bool attackEnabled, bool damageEnabled) {
        m_charaColli.SetAttackAndDamageEnabled(attackEnabled, damageEnabled);
    }
    virtual void SetCollisionEnabled(bool enabled) {
        if (enabled) {
            m_charaColli.Enable(-1);
        } else {
            m_charaColli.Disable(-1);
        }
    }
    virtual void SetTargetsEnabled(bool enable);
    /* Reports death or revival to EnemyManager (name inferred). */
    virtual void UpdateEnemyCounts(EnemyCountFlag change);
    // Gives the character the points for defeating or capturing the enemy, those of the row that
    // GetScoreId returns (name inferred). The reference is not to const: here and in BkChaos's
    // override the original reads the pointer behind the register saves (USA (GUPE8P) 0x801A85C8,
    // 0x802AFAE8), and the compiler moves a read of a const object in front of them.
    virtual void AddKillScore(boost::shared_ptr<CharInfo> &);
    // Gives the character the points for healing the enemy, those of the "Recovery" row for its
    // category (name inferred).
    virtual void AddRecoveryScore(const boost::shared_ptr<CharInfo> &);
    virtual void OnDeath();
    virtual void OnRevive();
    virtual BitSet32 *GetStatusFlags() {
        return &m_statusFlags;
    }
    virtual float GetHp() const {
        return m_hp;
    }
    virtual float GetFullHp() {
        return m_fullHp;
    }
    /* The recovery command adds its amount, capped at GetFullHp(). */
    virtual void AddHp(float amount) {
        if ((m_hp += amount) > GetFullHp()) {
            m_hp = GetFullHp();
        }
    }
    // 0xC0. BkNinja and BkSoldier leave their vehicles before StartKnockback.
    // Names and signatures of these four slots are inferred.
    virtual void OnKnockback();
    // 0xC4. BkWingLarge can postpone the count until destruction. Its destructor
    // tests the result of the override as a byte and also checks IsDead().
    virtual bool ShouldDeferDeathCount() {
        return false;
    }
    // 0xC8. Turn on knockback or lethal damage. Some enemies keep their heading.
    virtual bool ShouldTurnOnDamage();
    // 0xCC. OnDamage requests knockback when HP drops from above this threshold to
    // the threshold or below.
    virtual float GetKnockbackThreshold() {
        return 0.5f * m_fullHp;
    }
    // Adds the horizontal part of the separation to the enemy's movement when push-out
    // is enabled (slot 0xD0, name inferred).
    virtual void OnColliDetect(EnemyColliDetectArgs &args);

    // The copy at 0x801A89CC (USA) follows BeginStatusUpdate among its inline helpers.
    // The PS2 release (SLUS-21261) calls the module directly there.
    void SetLifeStateAttackFlags(bool attackEnabled, bool damageEnabled) {
        m_charaColli.SetLifeStateAttackFlags(attackEnabled, damageEnabled);
    }

    /* 0x08 */ EnemyCharaColliModule m_charaColli;
    /* 0x20 */ EnemyMotionSequenceModule m_motionSequence; /* name from its type */
    // Created in SetupStatus in the USA versions (GUPE8P and SLUS-21261), in OnAppear in the
    // others.
    /* 0x64 */ boost::shared_ptr<EnemyTarget> m_targets;
    /* 0x6C */ bool m_hasAppeared;
    /* 0x6D */ bool m_isHidden;
    /* 0x70 */ int m_requestedMotion; /* the last one given to SetMotion; nothing reads it */
    // EndStatusUpdate clears m_damageTaken and m_knockbackPending. Lethal damage blocks a
    // second kill score from the attack callback until revival. Field names inferred.
    /* 0x74 */ bool m_damageTaken;
    /* 0x75 */ bool m_knockbackPending;
    /* 0x76 */ bool m_lethalDamage;
    // The setter only receives false and true. An unsigned byte gives the same code.
    /* 0x77 */ bool m_pushOutEnabled;
    /* 0x78 */ float m_fullHp;
    /* 0x7C */ float m_hp;
    /* 0x80 */ BitSet32 m_statusFlags;
    // EndStatusUpdate resets the direction to DAMAGE_NONE after the display update.
    /* 0x84 */ DamageDirection m_damageDirection;
    // Five current/previous flag pairs. The constructor gives both bytes of each pair the same
    // value, one byte of .sdata per pair (USA 0x805E76E8-0x805E76EC).
    /* 0x88 */ FlagHistory field_0x88;
    /* 0x8A */ FlagHistory m_damagedFlag;
    /* 0x8C */ FlagHistory m_knockedBackFlag;
    // BeginStatusUpdate samples !IsOnGround() before the movement update.
    /* 0x8E */ FlagHistory m_inAirFlag;
    /* 0x90 */ FlagHistory m_deadFlag;
    // TakeDamage adds one second per positive hit. BeginStatusUpdate counts down to zero.
    /* 0x94 */ float m_damageTimer;
};
CHECK_SIZEOF_GC(EnemyStatusCommon, 0x9C);

#endif
