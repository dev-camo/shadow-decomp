#ifndef GAME_ENEMYPARAFUNC_H
#define GAME_ENEMYPARAFUNC_H

#include "layout_check.h"

/* Original type name unknown. The parameter setters retain a borrowed pointer to
 * an immutable per-enemy record; the record layout is not needed here. */
struct UnkEnemyParaData_8017B8E4;
struct UnkEnemyParaEntry_801A6230;

/* EnemyParaFunc is the original RTTI name. Method names identify the base
 * implementations in its original vtable. Query types are inferred from the
 * implementations and their consumers; no semantic getter names are claimed. */
class EnemyParaFunc {
  public:
    /* 0x08 */ virtual int fn_8019B464() const;
    /* 0x0C */ virtual const char *fn_8019B46C() const;
    /* 0x10 */ virtual const char *fn_8019B474() const;
    /* 0x14 */ virtual const char *fn_8019B47C() const;
    /* 0x18 */ virtual const char *fn_8019B484() const;
    /* 0x1C */ virtual const float *fn_8019B48C() const;
    // Defined in the class like slot 0x3C: the DOL keeps the BkWingSmallAI file's copy
    // (0x80181F04, USA), which follows its first caller there (a virtual call).
    /* 0x20 */ virtual float fn_80181F04() const {
        return 0.0f;
    }
    /* 0x24 */ virtual float fn_8019B494() const;
    /* 0x28 */ virtual float fn_8019B49C() const;
    /* 0x2C */ virtual float fn_8019B4A4() const;
    /* 0x30 */ virtual float fn_8019B4AC() const;
    /* 0x34 */ virtual float fn_8019AD04() const;
    /* 0x38 */ virtual int fn_8019B4B4() const;
    // Defined in the class: a unit that calls it emits a weak copy (BkWorm's follows its first
    // caller, BkWormBase's override of EnemyDispFunc slot 0x4C), and the DOL keeps BkWorm's at
    // 0x80192B58.
    /* 0x3C */ virtual int fn_80192B58() const {
        return 0;
    }
    /* 0x40 */ virtual void fn_8019B4BC(const UnkEnemyParaData_8017B8E4 *data);
    /* 0x44 */ virtual const UnkEnemyParaData_8017B8E4 *fn_8019B4C0();
    // const is inferred: BkWormBase's override (0x80192B68) matches only with a const this (its
    // first load through this is scheduled above the link-register save).
    // Defined in the class like slot 0x3C: the DOL keeps the EggPawnAI file's copy (0x8017E14C),
    // which follows its first caller there.
    /* 0x48 */ virtual int fn_8017E14C() const {
        return -1;
    }
    // Slots 0x4C, 0x54 and 0x58 are defined in the class like slot 0x48: the DOL keeps the
    // BkSoldierAI file's copies (0x8017EE98, 0x8018019C and 0x8017FA78, USA), which this class's
    // vtable (0x8053A538, USA) lists.
    /* 0x4C */ virtual int fn_8017EE98() {
        return -1;
    }
    /* 0x50 */ virtual int fn_8019B4C8();
    // const is inferred: BkGiant's override of slot 0x48 (0x80288CD4, USA), which is const,
    // calls this slot through the vtable.
    /* 0x54 */ virtual int fn_8018019C() const {
        return -1;
    }
    /* 0x58 */ virtual int fn_8017FA78() {
        return -1;
    }
    /* 0x5C */ virtual int fn_8019B4D0() const;
    // Defined in the class like slot 0x3C: the DOL keeps the BkWingLargeAI file's copy
    // (0x80180C58, USA), which follows its first caller there.
    /* 0x60 */ virtual int fn_80180C58() const {
        return -1;
    }
    /* 0x64 */ virtual int fn_8019B4D8();
    /* 0x68 */ virtual float fn_8019B4E0() const;
    /* 0x6C */ virtual float fn_8019B4E8() const;
    /* 0x70 */ virtual const float *fn_8019B4F0() const;
    /* 0x74 */ virtual const UnkEnemyParaEntry_801A6230 *fn_8019B4F8() const;
};
CHECK_SIZEOF(EnemyParaFunc, 0x4);

#endif
