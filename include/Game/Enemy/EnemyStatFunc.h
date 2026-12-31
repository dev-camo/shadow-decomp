#ifndef GAME_ENEMY_ENEMYSTATFUNC_H
#define GAME_ENEMY_ENEMYSTATFUNC_H

/* Original RTTI name; all 44 slots (0x08-0xB4). Method types and qualifiers are inferred. Every
 * slot is defined in the class: the vtable is a weak copy (BkSoldier's file keeps it, at
 * 0x805316AC, USA (GUPE8P)) and lists the bodies at 0x8018F8AC-0x8018F95C that its file emits. */
#include "Game/Common/AttackLevel.h"
#include "Game/Common/CharInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Enemy/EnemyCountFlag.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

class EnemyStatFunc {
  public:
    /* Direction of the damage reaction. The PS2 release (SLUS-21261) writes a signed byte at
     * 0x84 (0x3C38B4, 0x3C3900, 0x3C3B40) and reads it at 0x377FD4. GameCube uses a word.
     * The front reaction covers absolute yaw differences below 135 degrees. The enum and
     * names are inferred. */
    enum DamageDirection { DAMAGE_NONE = -1, DAMAGE_FRONT = 0, DAMAGE_BACK = 1 };

    // Bit numbers for GetStatusFlags(), inferred from the AI states and hit responses.
    enum StatusBit {
        BIT_WAIT_FINISH_DAMAGED = 2,
        BIT_GUARD_REQUESTED = 5,
        BIT_WARP_WAIT = 10,
        BIT_COUNT_BY_PLAYER = 12, // Includes the player's two options.
        BIT_RECOVERING = 13,      // Recover and the GUN soldier's Thanks state.
        BIT_IGNORE_BIND = 14      // Both Bind and Release set this bit.
    };

    // The SET task calls SetupStatus once after loading the placement data. It calls
    // CheckAppearance until HasAppeared is true, then calls OnAppear before the first update.
    virtual void SetupStatus() {} // 0x08
    virtual void OnAppear() {}    // 0x0C
    // The active SET task calls BeginStatusUpdate before the AI and EndStatusUpdate
    // after movement and display. Frame and damage names inferred.
    virtual void BeginStatusUpdate(float) {
    } // 0x10; float supported by original single-precision arithmetic
    // TEnemySetBase::UpdateSet calls CheckMotionEnd before the AI, which reads IsMotionEnd and
    // IsSequenceFinished, and UpdateMotionSequence after it.
    virtual void CheckMotionEnd(float) {} // 0x14; float passed by TEnemySetBase::UpdateSet
    virtual void UpdateMotionSequence(float) {
    } // 0x18; float supported by original single-precision arithmetic
    virtual void EndStatusUpdate(float) {} // 0x1C; float passed by TEnemySetBase::UpdateSet
    // The motions of an enemy are the sequences of its table: the numbers that EnemyParaFunc's
    // GetWaitMotion and the functions after it return.
    // 0x20; bool flag supported; exact original bool/byte spelling not unique. Slots 0x20 and 0x2C
    // are defined in the class: a unit that calls them through this class emits weak copies, and
    // the DOL keeps the EggPawnAI file's (0x8017DE34 and 0x8017DE3C, USA), which follow their
    // first caller there; this class's vtable lists them.
    virtual bool SetMotion(int motion, bool restart) {
        return false;
    }
    // 0x24; const inferred: EggPawnBase's const override of EnemyParaFunc's slot 0x20 calls it.
    // Defined in the class like 0x20 and 0x2C: the DOL keeps the BkWingLargeAI file's copy
    // (0x801811BC, USA), which follows its first caller there.
    virtual int GetCurrentMotion() const {
        return -1;
    }
    // 0x28; defined in the class like 0x20 and 0x2C: the DOL keeps the BkSoldierAI file's copy
    // (0x8017FA70, USA), which follows its first caller there; the copy of this class's vtable at
    // 0x805316AC lists it.
    // Whether the motion of the .MTP file that plays has reached its end. A loop reaches it on
    // every round.
    virtual bool IsMotionEnd() {
        return false;
    }
    // Whether the last motion of the sequence has.
    virtual bool IsSequenceFinished() { // 0x2C
        return false;
    }
    // Appearance and visibility are independent. A BkWorm can start updating while hidden,
    // and a BkNinja can hide again later. The setters take only 0 and 1, suggesting bool.
    // 0x30, 0x3C and 0x74 are defined in the class like 0x20 and 0x2C: the DOL keeps the EggPawn
    // file's copies (0x8017C3C4, 0x8017C3C0 and 0x8017C758, USA), which follow their first callers
    // there.
    virtual void SetAppeared(bool) {} // 0x30
    // 0x34; defined in the class like 0x28: the DOL keeps the BkSoldierAI file's copy (0x801801A4,
    // USA), which the copy of this class's vtable at 0x805316AC lists.
    virtual bool HasAppeared() {
        return false;
    }
    virtual void CheckAppearance() {} // 0x38
    virtual void SetHidden(bool) {}   // 0x3C
    virtual bool IsHidden() {
        return false;
    } // 0x40
    virtual bool IsDamageTimerActive() {
        return false;
    } // 0x44
    virtual bool fn_8017B730() {
        return false;
    } // 0x48
    // 0x4C and 0x80 are defined in the class like 0x28: the DOL keeps the GunSoldierAI file's
    // copies (0x80187810 and 0x8018795C, USA), which follow their first callers there; the copy
    // of this class's vtable at 0x805316AC lists them.
    virtual bool IsDamaged() {
        return false;
    }
    // Reports the start of knockback. The movement itself can span several frames.
    virtual bool IsKnockedBack() {
        return false;
    } // 0x50
    // BkNinja suppresses both air tests while warping and GunBigfoot while hovering.
    virtual bool IsInAir() {
        return false;
    } // 0x54
    virtual bool IsDead() {
        return false;
    } // 0x58
    virtual bool fn_8017B758() {
        return false;
    } // 0x5C
    virtual bool WasDamaged() {
        return false;
    } // 0x60
    virtual bool WasKnockedBack() {
        return false;
    } // 0x64
    virtual bool WasInAir() {
        return false;
    } // 0x68
    virtual bool WasDead() {
        return false;
    } // 0x6C
    // 0x70. EnemyCharaColliModule passes the damage callback argument here. A shield can
    // block the hit before TakeDamage runs. Name and pointer type inferred.
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {}
    // 0x74. Returns int rather than DamageDirection: callers in the PS2 release (SLUS-21261)
    // compare the full returned word without byte sign-extension (e.g. BkGiant::OnDeath 0x5588E0,
    // BkNinja::GetDeadMotion 0x592520, EggPawnBase::OnDeath 0x48F850).
    virtual int GetDamageDirection() const { // 0x74
        return DAMAGE_FRONT;
    }
    // Returns true if a positive hit leaves no HP.
    virtual bool TakeDamage(float) {
        return false;
    } // 0x78
    // An enemy can take damage without attacking. It can also ignore the push from a hit
    // while its collision object stays enabled. Collision names inferred.
    // 0x7C and 0x90 are defined in the class: the DOL keeps the BkWormAI file's copies
    // (0x80182840 and 0x8018283C, USA), which follow their first caller there.
    virtual void SetAttackAndDamageEnabled(bool, bool) {}                 // 0x7C
    virtual void SetPushOutEnabled(bool) {}                               // 0x80
    virtual void SetAttackStrength(AttackLevel) {}                        // 0x84
    virtual void SetDefense(AttackLevel) {}                               // 0x88
    virtual void SetCollisionEnabled(bool) {}                             // 0x8C
    virtual void SetTargetsEnabled(bool) {}                               // 0x90
    virtual void UpdateEnemyCounts(EnemyCountFlag) {}                     // 0x94
    virtual void AddKillScore(boost::shared_ptr<CharInfo> &) {}           // 0x98
    virtual void AddRecoveryScore(const boost::shared_ptr<CharInfo> &) {} // 0x9C
    // BeginStatusUpdate calls these when the dead flag changes. Vacuum capture also
    // calls OnDeath before requesting removal. Names inferred.
    virtual void OnDeath() {}  // 0xA0
    virtual void OnRevive() {} // 0xA4
    // 0xA8; the base returns a pointer to a shared bit set constructed on first use.
    // The DOL's copy of the function is at 0x801875B8 (USA); its guard and object are the first
    // of the enemy headers' function-local statics in the EggPawn file's .sbss (0x805EF340 and
    // 0x805EF344).
    virtual BitSet32 *GetStatusFlags() {
        static BitSet32 flags;
        return &flags;
    }
    virtual float GetHp() const {
        return 0.0f;
    } // 0xAC
    virtual float GetFullHp() {
        return 0.0f;
    } // 0xB0
    virtual void AddHp(float) {} // 0xB4
};
CHECK_SIZEOF(EnemyStatFunc, 0x4);

#endif
