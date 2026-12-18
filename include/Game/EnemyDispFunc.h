#ifndef GAME_ENEMY_DISP_FUNC_H
#define GAME_ENEMY_DISP_FUNC_H

#include "Game/EnemyMotionEventArg.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class Unk801A35AC;
class Unk801A4430;
struct Unk801A35ACDescriptor;
/* Opaque model wrapper and its field0 pointee; original names not recovered.
 * These declarations imply no layout and must be unified with later recovery. The wrapper's
 * 8-byte view and its members that the EggLastMech boss calls are in Game/Unk802CD448.h. */
class Unk802CD448;
struct Unk802CD448Data;

/* Creates a model wrapper from two resource entries and a parts descriptor (behaviour inferred from
 * BkWingSmallBase's use; the descriptor is passed on to Unk801A35AC::fn_801A3CE4). */
extern "C" boost::shared_ptr<Unk802CD448> fn_802CDB08(int key, const Unk801A35ACDescriptor &parts,
                                                      unsigned int resourceId,
                                                      unsigned int resourceValue);
/* Creates a model wrapper from one resource key and a parts descriptor (behaviour from its body:
 * it constructs the wrapper and, when that worked, passes key and parts on to fn_802CD848, which
 * adds 0 and calls fn_802CDF28). */
extern "C" boost::shared_ptr<Unk802CD448> fn_802CD8E4(int key, const Unk801A35ACDescriptor &parts);

/* Argument of slot 0x44 (placeholder name); its implementations switch on the word at 0x0. */
struct UnkEnemyDispEvent_8019B40C {
    /* 0x00 */ int field_0x0;
};
CHECK_SIZEOF(UnkEnemyDispEvent_8019B40C, 0x4);

/* RTTI-proven class with 21 virtual slots (0x08-0x58). Slots 0x40-0x58 return nothing in the
 * base (except 0x44, which returns 0); their parameter lists are not recovered unless noted.
 * EnemyDispCommon binds slot 0x40 as the callback of its model's Unk801A4430
 * (0x801A1798-0x801A1814), so slot 0x40 receives that object's motion events.
 * The original constructor stores the vptr at 0xC, after the vector at 0.
 */
class EnemyDispFunc {
  public:
    /* 0x00 */ Fn8040Vector3 field_0x0;

    virtual void fn_8019B3A0();                  // 0x08
    virtual void fn_8019B3A4(float);             // 0x0C
    virtual void fn_8019B3A8(float);             // 0x10
    virtual const Fn8040Matrix34 *fn_8019B3AC(); // 0x14
    virtual Unk801A35AC *fn_8019B3B4();          // 0x18
    // 0x1C; defined in the class: the DOL keeps the EggPawn file's copy (0x8017CC74, USA), which
    // follows its first caller there; this class's vtable (0x8053A480, USA) lists it.
    virtual Unk801A4430 *fn_8017CC74() {
        return 0;
    }
    // 0x20 and 0x50 are defined in the class: the DOL keeps the BkWingLargeAI file's copies
    // (0x80181038 and 0x801812C8, USA), each after its first caller there.
    virtual boost::shared_ptr<Unk802CD448> fn_80181038() {
        return boost::shared_ptr<Unk802CD448>();
    }
    virtual Fn8040Matrix34 *fn_8019448C(unsigned int); // 0x24
    virtual Fn8040Vector3 fn_8019B3BC();               // 0x28
    virtual Fn8040Vector3 fn_8019B3DC();               // 0x2C
    // 0x30; slots 0x30 and 0x3C are defined in the class like 0x1C: the DOL keeps the
    // SoldierCommonAI file's copy of 0x30 (0x80188E0C, USA) and the BkSoldierAI file's of 0x3C
    // (0x8017F234), which follow their first callers there; this class's vtable lists them.
    virtual void fn_80188E0C(float) {}
    virtual float fn_8019B3FC(); // 0x34
    // 0x38; the second vector is taken by value: BkWingSmallBase copies it before the call.
    virtual void fn_8019B404(const Fn8040Vector3 &, UnkRotation3);
    virtual void fn_8017F234(bool) {}                            // 0x3C
    virtual void fn_8019B408(EnemyMotionEventArg &event);        // 0x40
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event); // 0x44
    // 0x48. The two vectors are inferred from EnemyStatusCommon::fn_801A8020, which passes the
    // attack parameter's vectors at 0x18 and 0x34; EnemyDispCommon's override passes the second
    // to fn_8003B9E8 as a direction. The parameter names are inferred.
    virtual void fn_8019B414(const Fn8040Vector3 &position, const Fn8040Vector3 &direction);
    // 0x4C; defined in the class: the DOL keeps the BkWormAI file's copy (0x801834D4, USA), which
    // follows its first caller there.
    virtual void fn_801834D4() {}
    virtual void fn_801812C8() {}   // 0x50
    virtual void fn_8019B418();     // 0x54
    virtual void fn_8019B41C(bool); // 0x58; its override stores a byte like 0x3C's (bool inferred)
};
CHECK_SIZEOF(EnemyDispFunc, 0x10);

#endif
