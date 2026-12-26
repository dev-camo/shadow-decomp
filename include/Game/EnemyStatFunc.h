#ifndef GAME_ENEMYSTATFUNC_H
#define GAME_ENEMYSTATFUNC_H

/* Original RTTI name; all 44 slots (0x08-0xB4). Method types and qualifiers are inferred. Every
 * slot is defined in the class: the vtable is a weak copy (BkSoldier's file keeps it, at
 * 0x805316AC, USA (GUPE8P)) and lists the bodies at 0x8018F8AC-0x8018F95C that its file emits. */
#include "Game/CharInfo.h"
#include "Game/UnkBitFlags_80014E04.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

class EnemyStatFunc {
  public:
    virtual void fn_801A9138() {} // 0x08
    virtual void fn_801A8CE8() {} // 0x0C
    virtual void fn_801A86A8(float) {
    } // 0x10; float supported by original single-precision arithmetic
    virtual void fn_801A8440(float) {} // 0x14; float passed by TEnemySetBase::fn_8019B364
    virtual void fn_801A83D8(float) {
    } // 0x18; float supported by original single-precision arithmetic
    virtual void fn_801A833C(float) {} // 0x1C; float passed by TEnemySetBase::fn_8019B364
    // 0x20; bool flag supported; exact original bool/byte spelling not unique. Slots 0x20 and 0x2C
    // are defined in the class: a unit that calls them through this class emits weak copies, and
    // the DOL keeps the EggPawnAI file's (0x8017DE34 and 0x8017DE3C, USA), which follow their
    // first caller there; this class's vtable lists them.
    virtual bool fn_8017B61C(int, bool) {
        return false;
    }
    // 0x24; const inferred: EggPawnBase's const override of EnemyParaFunc's slot 0x20 calls it.
    // Defined in the class like 0x20 and 0x2C: the DOL keeps the BkWingLargeAI file's copy
    // (0x801811BC, USA), which follows its first caller there.
    virtual int fn_8017B6F8() const {
        return -1;
    }
    // 0x28; defined in the class like 0x20 and 0x2C: the DOL keeps the BkSoldierAI file's copy
    // (0x8017FA70, USA), which follows its first caller there; the copy of this class's vtable at
    // 0x805316AC lists it.
    virtual unsigned char fn_8017B708() {
        return 0;
    }
    virtual unsigned char fn_8017B700() { // 0x2C
        return 0;
    }
    // 0x30, 0x3C and 0x74 are defined in the class like 0x20 and 0x2C: the DOL keeps the EggPawn
    // file's copies (0x8017C3C4, 0x8017C3C0 and 0x8017C758, USA), which follow their first callers
    // there.
    virtual void fn_8017B710(unsigned char) {} // 0x30
    // 0x34; defined in the class like 0x28: the DOL keeps the BkSoldierAI file's copy (0x801801A4,
    // USA), which the copy of this class's vtable at 0x805316AC lists.
    virtual unsigned char fn_8017B720() {
        return 0;
    }
    virtual void fn_801A7FA0() {}              // 0x38
    virtual void fn_8017B718(unsigned char) {} // 0x3C
    virtual unsigned char fn_8017B728() {
        return 0;
    } // 0x40
    virtual bool fn_801A8494() {
        return false;
    } // 0x44
    virtual unsigned char fn_8017B730() {
        return 0;
    } // 0x48
    // 0x4C and 0x80 are defined in the class like 0x28: the DOL keeps the GunSoldierAI file's
    // copies (0x80187810 and 0x8018795C, USA), which follow their first callers there; the copy
    // of this class's vtable at 0x805316AC lists them.
    virtual unsigned char fn_8017B738() {
        return 0;
    }
    virtual unsigned char fn_8017B740() {
        return 0;
    } // 0x50
    virtual unsigned char fn_8017B748() {
        return 0;
    } // 0x54
    virtual unsigned char fn_8017B750() {
        return 0;
    } // 0x58
    virtual unsigned char fn_8017B758() {
        return 0;
    } // 0x5C
    virtual unsigned char fn_8017B760() {
        return 0;
    } // 0x60
    virtual unsigned char fn_8017B768() {
        return 0;
    } // 0x64
    virtual unsigned char fn_8017B770() {
        return 0;
    } // 0x68
    virtual unsigned char fn_8017B778() {
        return 0;
    } // 0x6C
    // 0x70; the base (0x801A8020) locks the CharaColliAttack weak pointer at 0x0 of its argument,
    // stores 1 at 0x54 and reads the damage at 0x50: an attack callback parameter (pointer rather
    // than reference is inferred).
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *) {}
    virtual int fn_8017B780() const { // 0x74
        return 0;
    }
    virtual bool fn_801A8388(float) {
        return false;
    } // 0x78
    // 0x7C and 0x90 are defined in the class: the DOL keeps the BkWormAI file's copies
    // (0x80182840 and 0x8018283C, USA), which follow their first caller there.
    virtual void fn_8017B7D8(unsigned char, unsigned char) {}             // 0x7C
    virtual void fn_8017B788(unsigned char) {}                            // 0x80
    virtual void fn_8017B790(unsigned int) {}                             // 0x84; raw word setter
    virtual void fn_8017B7B4(unsigned int) {}                             // 0x88; raw word setter
    virtual void fn_8017B7FC(bool) {}                                     // 0x8C; boolean choice
    virtual void fn_801A7F64(bool) {}                                     // 0x90; boolean choice
    virtual void UpdateEnemyCounts(int) {}                                // 0x94
    virtual void AddKillScore(boost::shared_ptr<CharInfo> &) {}           // 0x98
    virtual void AddRecoveryScore(const boost::shared_ptr<CharInfo> &) {} // 0x9C
    virtual void fn_801A84DC() {}                                         // 0xA0
    virtual void fn_801A84D8() {}                                         // 0xA4
    // 0xA8; the base returns the address of a flags object of its own, constructed on first use.
    // The DOL's copy of the function is at 0x801875B8 (USA); its guard and object are the first
    // of the enemy headers' function-local statics in the EggPawn file's .sbss (0x805EF340 and
    // 0x805EF344).
    virtual UnkBitFlags_80014E04 *fn_8017B83C() {
        static UnkBitFlags_80014E04 flags;
        return &flags;
    }
    virtual float fn_8017B844() const {
        return 0.0f;
    } // 0xAC
    virtual float fn_8017B84C() {
        return 0.0f;
    } // 0xB0
    virtual void fn_8017B854(float) {} // 0xB4
};
CHECK_SIZEOF(EnemyStatFunc, 0x4);

#endif
