#ifndef GAME_ENEMYSTATUSCOMMON_H
#define GAME_ENEMYSTATUSCOMMON_H

#include "Game/AttackLevel.h"
#include "Game/Callback.h"
#include "Game/EnemyStatFunc.h"
#include "Game/EnemyReferer.h"
#include "Game/FlagHistory.h"
#include "Game/MotionSequenceModule.h"
#include "Game/ScoreData.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class Enemy;
class EnemyTarget;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
class CharaColliBase;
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

/* Original name, from the type name of the boost::bind expression in EnemyStatusCommon::fn_801A8CE8
 * (.rodata 0x804CCA90, USA), which binds slot 0xD0 with an EnemyColliDetectArgs & argument.
 * EnemyCharaColliModule::fn_801A9910 builds one on its stack from its collision object's hit list
 * and the collision object itself. */
struct EnemyColliDetectArgs {
    /* 0x0 */ SonicteamUSA::System::Collision::CollisionResultList *m_hits;
    /* 0x4 */ SonicteamUSA::System::CharaColli::CharaColliBase *m_collision;
};
CHECK_SIZEOF(EnemyColliDetectArgs, 0x8);

/* Original class name, from the type name of the boost::bind expression in this class's fn_801A9C70
 * (.rodata 0x804CC9C0, USA (GUPE8P)), which binds one of its members to itself with an
 * AttackCallbackParam & argument. EnemyStatusCommon holds one at 0x08. Its constructor sets the
 * enemy pointer here and in m_motionSequence (0x8018F314 and 0x8018F320, USA). */
class EnemyCharaColliModule : public EnemyReferer {
  public:
    EnemyCharaColliModule();
    /* Calls 0x801AA344 (USA) and destroys the members at 0xC and 0x4 (0x801AA384, USA). */
    ~EnemyCharaColliModule();

    /* Passes m_collision to CharaColliManager::Release when it is set (0x801AA344, USA; behaviour
     * from its body). */
    void fn_801AA344();

    void fn_801A95F8(bool arg0, bool arg1);
    void fn_801A9508(int arg0);
    void fn_801A9540(int arg0);
    /* Passes -2, arg0 and a constant twice to slot 0x48 of the object at 0x4 when it is not null
     * (behaviour from its body). */
    void fn_801A95B4(float arg0);
    /* Set the levels on the collision object's attack, if it exists (names inferred). */
    void SetDefense(AttackLevel defense);
    void SetAttackStrength(AttackLevel strength);
    /* Stores arg0 in m_attackEnabled and arg1 in m_damageEnabled of the collision object's attack
     * while it exists, as fn_801A95F8 does. */
    void fn_801A9844(bool arg0, bool arg1);
    /* Calls m_detectCallback with the hits of m_collision when there are any. */
    void fn_801A9910();
    /* fn_801A9C70 installs the first as the damage callback of the attack object and the second as
     * its callback before a hit. The first sets param.m_result to ATTACK_RESULT_BLOCKED and passes
     * the parameter to the status's fn_801A8020, which can change it. The second stores the hit
     * position relative to the attacker in param.m_direction. If IsDamageTimerActive returns true
     * and the defender belongs to a player (CATEGORY_PLAYER), it sets param.m_isCancelled. */
    void fn_801A93B0(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_801A93EC(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Creates the collision object (from the enemy's collision data when it has an entry, else a
     * sphere) and, when that succeeds, stores it in m_collision. Only when the object's attack
     * collider also locks are fn_801A93EC and fn_801A93B0 bound as its callbacks. */
    void fn_801A9C70();
    /* Passes flags and -1 to slot 0x58 of m_collision when it is not null. */
    void fn_801A9578(unsigned int flags);

    /* 0x04 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_collision;
    /* Holds the bind of EnemyStatusCommon's slot 0xD0 (fn_801A8CE8). */
    /* 0x0C */ CallbackSlot<void, EnemyColliDetectArgs &> m_detectCallback;

  private:
    // Declared only, as in C++03: the class is not copied.
    EnemyCharaColliModule(const EnemyCharaColliModule &);
    EnemyCharaColliModule &operator=(const EnemyCharaColliModule &);
};
CHECK_OFFSETOF(EnemyCharaColliModule, m_enemy, 0x0);
CHECK_SIZEOF(EnemyCharaColliModule, 0x18);

/* Original RTTI name. Its RTTI base list (0x8053ACD0, USA) has EnemyReferer at 0x3C and
 * MotionSequenceModule at 0x0. EnemyStatusCommon's constructor stores the enemy in the
 * EnemyReferer pointer. Its vtable (0x8053ACE4, USA) replaces the destructor and both of
 * MotionSequenceModule's virtual functions. The copies of its constructor and destructor
 * (0x8018F3AC, 0x8018EAA4) follow EnemyStatusCommon's (0x8018F294, 0x8018EA30). The destructor
 * is defined in the class: the vtable is in EnemyStatusCommon's file, where fn_800C954C is
 * defined, and the destructor's copy is not. The constructor is defined in the class too: its
 * copy is in BkSoldier's file, behind its only caller. */
class EnemyMotionSequenceModule : public MotionSequenceModule, public EnemyReferer {
  public:
    /* Clears the EnemyReferer pointer and field_0x40 (0x8018F3AC, USA). */
    EnemyMotionSequenceModule() {
        field_0x40 = false;
    }
    virtual ~EnemyMotionSequenceModule() {}
    /* Slot 0x0C (USA (GUPE8P) 0x801A9314). With flag 0x2 set in the current entry's byte
     * at 0x7, return !IsInAir(). Otherwise, with flag 0x4 set, return whether
     * field_0x30 is greater than RandomInt(4) + 2. With neither flag set, return false. */
    virtual bool fn_800C954C();
    /* Slot 0x10 (0x801A9288, USA). Clears field_0x40 and selects the group whose index slot 0x48
     * of the enemy's parameter interface returns, as fn_800C9484 does. */
    virtual bool fn_800C9528();

    /* Loads the motion data and the initial group index from the enemy's parameter interface
     * (slots 0x44 and 0x48) and selects that group through slot 0x10 (behaviour from its body).
     * Inline: the PS2 release (SLUS-21261) has it expanded in its only caller,
     * EnemyStatusCommon::fn_801A9138 (0x3C4930), with calls to the two setters. It is defined in
     * Game/EnemyStatusCommon.cpp, where Enemy is complete; its copy (0x801A9214, USA) stands behind
     * that caller. */
    void fn_801A9214();

    /* 0x40 */ bool field_0x40;
};
CHECK_SIZEOF(EnemyMotionSequenceModule, 0x44);

/* Original RTTI name. Its vtable replaces all 44 EnemyStatFunc slots, then adds a pure slot (0xB8,
 * named after the first known implementation, BkWingSmallBase's), the virtual destructor (0xBC)
 * and five slots; the parameter lists of 0xC0-0xCC are not recovered. */
class EnemyStatusCommon : public virtual EnemyReferer, public EnemyStatFunc {
  public:
    /* Constructs and initialises the members. Defined in the class: the DOL keeps the BkSoldier
     * file's copy (0x8018F294, USA), and BkChaos.cpp and EggPierrot.cpp compile one too. The linker
     * leaves the space of the vtables that it drops from the .data of those two files, and two of
     * them come with this constructor and the movement component's: EnemyStatFunc's (0xB8 bytes)
     * and EnemyMoveFlyer's or EnemyMoveWalker's (0x38). */
    EnemyStatusCommon() {
        field_0x8.SetEnemy(m_enemy);
        m_motionSequence.SetEnemy(m_enemy);
        field_0x6C = 0;
        field_0x6D = 1;
        field_0x70 = -1;
        m_damageTaken = false;
        m_knockbackPending = false;
        m_lethalDamage = false;
        field_0x77 = 1;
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
    virtual void fn_801A9138();
    virtual void fn_801A8CE8();
    virtual void BeginStatusUpdate(float);
    virtual void fn_801A8440(float);
    virtual void fn_801A83D8(float);
    virtual void EndStatusUpdate(float);
    // The members defined in the class have no out-of-line definition: the DOL keeps the EggPawn
    // file's copies (0x8017B61C-0x8017B8D4, USA), among that file's copies for EggPawn's vtable,
    // in the order in which they are declared here (the order the compiler emits them in).
    /* Records index in field_0x70. For a negative index returns the result of the motion
     * sequence's slot 0x10, called through its vtable (MotionSequenceModule's fn_800C9528 selects
     * the group field_0x24; EnemyMotionSequenceModule's override clears field_0x40 and selects the
     * group index that the enemy's parameter interface returns). Otherwise clears
     * m_motionSequence.field_0x40 and returns fn_800C9484's result for index, except that without
     * flag an index that is already the current group only returns true. */
    virtual bool fn_8017B61C(int index, bool flag) {
        field_0x70 = index;
        if (index < 0) {
            return m_motionSequence.fn_800C9528();
        }
        m_motionSequence.field_0x40 = false;
        if (flag) {
            return m_motionSequence.fn_800C9484(index);
        }
        if (index != m_motionSequence.m_groupIndex) {
            return m_motionSequence.fn_800C9484(index);
        }
        return true;
    }
    virtual int fn_8017B6F8() const {
        return m_motionSequence.m_groupIndex;
    }
    virtual unsigned char fn_8017B700() {
        return m_motionSequence.m_finished;
    }
    virtual unsigned char fn_8017B708() {
        return m_motionSequence.field_0x1B;
    }
    virtual void fn_8017B710(unsigned char value) {
        field_0x6C = value;
    }
    virtual void fn_8017B718(unsigned char value) {
        field_0x6D = value;
    }
    virtual unsigned char fn_8017B720() {
        return field_0x6C;
    }
    virtual void fn_801A7FA0();
    virtual unsigned char fn_8017B728() {
        return field_0x6D;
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
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *);
    virtual DamageDirection GetDamageDirection() const {
        return m_damageDirection;
    }
    virtual bool TakeDamage(float);
    virtual void fn_8017B788(unsigned char value) {
        field_0x77 = value;
    }
    virtual void SetAttackStrength(AttackLevel strength) {
        field_0x8.SetAttackStrength(strength);
    }
    virtual void SetDefense(AttackLevel defense) {
        field_0x8.SetDefense(defense);
    }
    virtual void fn_8017B7D8(bool arg0, bool arg1) {
        field_0x8.fn_801A95F8(arg0, arg1);
    }
    virtual void fn_8017B7FC(bool flag) {
        if (flag) {
            field_0x8.fn_801A9540(-1);
        } else {
            field_0x8.fn_801A9508(-1);
        }
    }
    virtual void fn_801A7F64(bool);
    /* Reports death or revival to EnemyManager (name inferred). */
    virtual void UpdateEnemyCounts(int change);
    // Gives the character the points for defeating or capturing the enemy, those of the row that
    // GetScoreId returns (name inferred). The reference is not to const: here and in BkChaos's
    // override the original reads the pointer behind the register saves (USA (GUPE8P) 0x801A85C8,
    // 0x802AFAE8), and the compiler moves a read of a const object in front of them.
    virtual void AddKillScore(boost::shared_ptr<CharInfo> &);
    // Gives the character the points for healing the enemy, those of the "Recovery" row for its
    // category (name inferred).
    virtual void AddRecoveryScore(const boost::shared_ptr<CharInfo> &);
    virtual void fn_801A84DC();
    virtual void fn_801A84D8();
    virtual BitSet32 *fn_8017B83C() {
        return &field_0x80;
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
    virtual void fn_801A84D4();
    /* bool: BkWingLarge's destructor tests its override's result as a byte. */
    virtual bool fn_8017B8CC() {
        return 0;
    }
    virtual bool fn_801A84AC();
    virtual float fn_8017B8D4() {
        return 0.5f * m_fullHp;
    }
    virtual void fn_801A8258(EnemyColliDetectArgs &);

    /* Passes both flags to field_0x8.fn_801A9844. Its copy (0x801A89CC, USA) follows
     * BeginStatusUpdate among that function's other inline helpers. The PS2 release
     * (SLUS-21261) has no separate function for it. */
    void fn_801A89CC(bool arg0, bool arg1) {
        field_0x8.fn_801A9844(arg0, arg1);
    }

    /* 0x08 */ EnemyCharaColliModule field_0x8;
    /* 0x20 */ EnemyMotionSequenceModule m_motionSequence; /* name from its type */
    // The enemy's Target objects (name inferred): fn_801A9138 (USA (GUPE8P)) stores
    // EnemyTarget::Create's result here.
    /* 0x64 */ boost::shared_ptr<EnemyTarget> m_targets;
    /* 0x6C */ unsigned char field_0x6C; /* the constructor stores 0 */
    /* 0x6D */ unsigned char field_0x6D; /* the constructor stores 1 */
    /* 0x70 */ int field_0x70;           /* the constructor stores -1 */
    // EndStatusUpdate clears m_damageTaken and m_knockbackPending. Lethal damage blocks a
    // second kill score from the attack callback until revival. Field names inferred.
    /* 0x74 */ bool m_damageTaken;
    /* 0x75 */ bool m_knockbackPending;
    /* 0x76 */ bool m_lethalDamage;
    /* 0x77 */ unsigned char field_0x77;
    /* 0x78 */ float m_fullHp;
    /* 0x7C */ float m_hp;
    /* 0x80 */ BitSet32 field_0x80;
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

  private:
    // Not copyable while the shared owner at 0x64 is stored as bytes (declared only, as in
    // C++03).
    EnemyStatusCommon(const EnemyStatusCommon &);
    EnemyStatusCommon &operator=(const EnemyStatusCommon &);
};
CHECK_SIZEOF(EnemyStatusCommon, 0x9C);

#endif
