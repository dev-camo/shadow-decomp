#ifndef GAME_FLYERCOMMONBASE_H
#define GAME_FLYERCOMMONBASE_H

#include "Game/EnemyFlyerCommon.h"
#include "Game/UnkEnemySetData.h"
#include "Game/Unk801A6844.h"
#include "layout_check.h"

/* Placement parameters of the flying enemies (placeholder type name): the common enemy block
 * followed by the flyer entries every flying enemy's parameter table lists (BK_WINGSMALL's table
 * names every word except 0x24). The constructor stores the defaults the flyer tables list. */
struct UnkFlyerSetData_801907A8 : public UnkEnemySetData {
    UnkFlyerSetData_801907A8()
        : appearType(0), actionType(0), field_0x24(0), floatWidth(0.0f), attackStart(0.4f),
          attackEnd(0.6f), pathMirror(0) {}

    /* 0x1C */ int appearType;
    /* 0x20 */ int actionType;
    /* 0x24 */ int field_0x24;
    /* 0x28 */ float floatWidth;
    /* 0x2C */ float attackStart;
    /* 0x30 */ float attackEnd;
    /* 0x34 */ int pathMirror;
};
CHECK_SIZEOF(UnkFlyerSetData_801907A8, 0x38);

/* Original RTTI name. Replaces EnemyStatusCommon slot 0x38 (fn_801A7FA0) and appends five virtual
 * functions; the int/bool/float returns follow the base bodies. */
class FlyerCommonBase : public EnemyFlyerCommon {
  public:
    /* Defined in the class: the original's copy (0x80190800, USA) is among the inline copies in
     * BkWingLarge's file. */
    FlyerCommonBase(UnkEnemyKind kind) : EnemyFlyerCommon(kind), field_0x30C(0) {
        field_0x2D8 = 0;
        field_0x2DC = 0.0f;
        field_0x2E0 = 0.0f;
        field_0x2E4 = 0.0f;
        field_0x2E8 = -1.0f;
        field_0x2EC = -1.0f;
        field_0x2F0 = 0.0f;
        field_0x2F8 = 0.0f;
        field_0x2FC = 0.0f;
    }
    /* Defined in the class: the original emits FlyerCommonBase's vtable and type records with
     * fn_801A7FA0 in the file at 0x80193434, while the destructor's copy (0x8019055C) is among
     * the inline copies in Game/BkWingLarge.cpp. */
    virtual ~FlyerCommonBase() {}
    virtual void fn_801A7FA0();
    // The five in-class slots have copies in FlyerCommonAI (USA 0x80183A58, 0x80183AC4,
    // 0x80183ACC, 0x80183AD4 and 0x80183EB4), behind the functions there that call them.
    virtual bool fn_80183ACC() {
        return false;
    }
    virtual bool fn_80183AC4() {
        return false;
    }
    virtual float fn_80183EB4() {
        return 20.0f;
    }
    virtual void fn_80183AD4() {}
    virtual void fn_80183A58() {}

    /* Applies placement parameters (behaviour, class and parameter type inferred from
     * BkWingSmallBase's call). The pointer is not to const: the original loads attackStart and
     * attackEnd again after its stores to field_0x2E8 and field_0x2EC, which this compiler does
     * for a pointer to non-const data only (measured: with a pointer to const, this function
     * has 88 words and omits the two reloads; with this pointer it has the original's 90). */
    void fn_80193790(UnkFlyerSetData_801907A8 *setData);
    /* Gets the position at field_0x2EC along the path into position (0x80193434; behaviour from
     * its body, name a placeholder). Its one caller (0x80181CA0) ignores any result, so it
     * returns nothing (inferred). */
    void fn_80193434(Vector3 *position);
    /* The update while the enemy follows its path (0x80193460; behaviour from its body, name a
     * placeholder). Both callers pass the float at 0x20 of their AI object; dt as the frame time
     * is inferred from its uses as a multiplier of field_0x2E0 (the speed, inferred) and of
     * field_0x2FC. */
    void fn_80193460(float dt);
    /* Returns whether fn_80183AC4 returns true and field_0x2E4 lies between field_0x2E8 and
     * field_0x2EC, both included (0x80193720; behaviour from its body, name a placeholder). */
    bool fn_80193720();
    /* Returns field_0x2F0 when fn_80183ACC and fn_80183AC4 both return true, otherwise 0.0f
     * (behaviour from its body, name a placeholder). Defined in the class: the DOL keeps the
     * FlyerCommonAI file's copy (0x80183A5C, USA) among the copies behind its one caller, the path
     * state's Update. */
    float fn_80183A5C() {
        if (fn_80183ACC() && fn_80183AC4()) {
            return field_0x2F0;
        }
        return 0.0f;
    }
    /* The width of the floating state's swing.
     *
     * Matching workaround: the function and its name are inferred, and no release has a copy. The
     * floating state stores the stepped offset and compares it with the width in one condition.
     * There the original does not read the AI's pointer again after the store (USA (GUPE8P)
     * 0x80183CC0 and 0x80183CEC), which the compiler does with field_0x2DC itself in its place. A
     * local copy of that pointer matches as well, but the North American Xbox release reads it
     * again (0x12F08E and 0x12F0B5). Revisit if a copy turns up. */
    float GetFloatWidth() const {
        return field_0x2DC;
    }

    // Constructed and destroyed by the constructor (0x80190888) and destructor (0x801905B4).
    /* 0x268 */ Unk801A6844 field_0x268;
    // Unclassified storage: the end of Unk801A6844 is not established.
    /* 0x2D4 */ unsigned char field_0x2D4[0x2D8 - 0x2D4];
    /* fn_80193790 stores the placement parameters' field_0x24 and floatWidth in these two when
     * fn_80183ACC returns false. FlyerCommonAI's floating state switches on field_0x2D8 (0 to 3)
     * and uses field_0x2DC as the width of its swing. */
    /* 0x2D8 */ int field_0x2D8;
    /* 0x2DC */ float field_0x2DC;
    /* fn_80193790 sets it to the placement parameters' moveSpeedRatio times the parameter
     * object's fn_80181F04; fn_80193460 advances field_0x2E4 along the path by it times dt. */
    /* 0x2E0 */ float field_0x2E0;
    /* The distance along the path (inferred: fn_80193460 passes it to field_0x268's fn_801A6588
     * and takes field_0x268.field_0x58 off it once it is larger). */
    /* 0x2E4 */ float field_0x2E4;
    /* When fn_80183ACC and fn_80183AC4 both return true, fn_80193790 sets these to attackStart
     * and attackEnd times field_0x268.field_0x58, and field_0x2F0 to (attackEnd - attackStart)
     * times field_0x268.field_0x58 divided by field_0x2E0 when field_0x2E0 is above 0.1, else
     * to 1. */
    /* 0x2E8 */ float field_0x2E8;
    /* 0x2EC */ float field_0x2EC;
    /* 0x2F0 */ float field_0x2F0;
    /* fn_80193460's state: 0 while it moves the enemy towards the path, 1 after fn_801A6588
     * returned true (meanings inferred); fn_80193790 sets it to 0. */
    /* 0x2F4 */ int field_0x2F4;
    /* fn_80193460 lowers field_0x2F8 by dt times field_0x2FC and, while it stays above 0, turns
     * the rotation it gets from the path towards the character info's rotation by field_0x2F8;
     * it sets both to 1 while fn_80193720's condition holds. FlyerCommonAI's path state sets both
     * to 1 on entry. */
    /* 0x2F8 */ float field_0x2F8;
    /* 0x2FC */ float field_0x2FC;
    /* What fn_80193460 adds to the enemy's vector from fn_80181F0C: in state 0 the step towards
     * the path; on the change to state 1 it is normalised, and from then on it is added times
     * field_0x2E0 and dt. */
    /* 0x300 */ Vector3 field_0x300;
    /* Cleared by the constructor; set to 1 by FlyerCommonAI's path state on entry and cleared on
     * exit. */
    /* 0x30C */ unsigned char field_0x30C;
};
CHECK_OFFSETOF(FlyerCommonBase, field_0x268, 0x268);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2D4, 0x2D4);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2D8, 0x2D8);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2DC, 0x2DC);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2E0, 0x2E0);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2E4, 0x2E4);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2E8, 0x2E8);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2EC, 0x2EC);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2F0, 0x2F0);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2F4, 0x2F4);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2F8, 0x2F8);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2FC, 0x2FC);
CHECK_OFFSETOF(FlyerCommonBase, field_0x300, 0x300);
CHECK_OFFSETOF(FlyerCommonBase, field_0x30C, 0x30C);
CHECK_SIZEOF(FlyerCommonBase, 0x314);

#endif
