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
    FlyerCommonBase(int kind);
    virtual ~FlyerCommonBase();
    virtual void fn_801A7FA0();
    // The five slots FlyerCommonBase adds are defined in the class: the DOL keeps the copies in
    // the FlyerCommonAI file (USA 0x80183A58, 0x80183AC4, 0x80183ACC, 0x80183AD4 and 0x80183EB4),
    // each after its first caller there.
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
     * BkWingSmallBase's call). */
    void fn_80193790(const UnkFlyerSetData_801907A8 *setData);
    /* The update while the enemy follows its path (0x80193460; behaviour from its body, name a
     * placeholder). Both callers pass the float at 0x20 of their AI object; dt as the frame time
     * is inferred from its uses as a multiplier of the float at 0x2E0 and of field_0x2FC. */
    void fn_80193460(float dt);
    /* Returns whether fn_80183AC4 returns true and the float at 0x2E4 lies between those at
     * 0x2E8 and 0x2EC, both included (0x80193720; behaviour from its body, name a placeholder). */
    bool fn_80193720();
    /* Returns field_0x2F0 when fn_80183ACC and fn_80183AC4 both return true, otherwise 0.0f
     * (behaviour from its body, name a placeholder; USA 0x80183A5C, defined in the FlyerCommonAI
     * file). */
    float fn_80183A5C();

    // Constructed and destroyed by the constructor (0x80190888) and destructor (0x801905B4).
    /* 0x268 */ Unk801A6844 field_0x268;
    // Unclassified storage: the end of Unk801A6844 is not established.
    /* 0x2D4 */ unsigned char field_0x2D4[0x2D8 - 0x2D4];
    /* FlyerCommonAI's floating state switches on this word (0 to 3) and uses field_0x2DC as the
     * width of its swing. */
    /* 0x2D8 */ int field_0x2D8;
    /* 0x2DC */ float field_0x2DC;
    // Unclassified storage.
    /* 0x2E0 */ unsigned char field_0x2E0[0x2F0 - 0x2E0];
    /* 0x2F0 */ float field_0x2F0;
    // Unclassified storage.
    /* 0x2F4 */ unsigned char field_0x2F4[0x2F8 - 0x2F4];
    /* FlyerCommonAI's path state sets both to 1 on entry. */
    /* 0x2F8 */ float field_0x2F8;
    /* 0x2FC */ float field_0x2FC;
    // Unclassified storage.
    /* 0x300 */ unsigned char field_0x300[0x30C - 0x300];
    /* Set to 1 by FlyerCommonAI's path state on entry and cleared on exit. */
    /* 0x30C */ unsigned char field_0x30C;
};
CHECK_OFFSETOF(FlyerCommonBase, field_0x268, 0x268);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2D4, 0x2D4);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2D8, 0x2D8);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2DC, 0x2DC);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2F0, 0x2F0);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2F8, 0x2F8);
CHECK_OFFSETOF(FlyerCommonBase, field_0x2FC, 0x2FC);
CHECK_OFFSETOF(FlyerCommonBase, field_0x30C, 0x30C);
CHECK_SIZEOF(FlyerCommonBase, 0x314);

#endif
