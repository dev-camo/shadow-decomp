#ifndef GAME_BKGIANT_H
#define GAME_BKGIANT_H

#include "Game/BkGiantAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/EnemyWalkerCommon.h"
#include "Game/UnkEnemySetData.h"
#include "layout_check.h"

class EnemyWeapon;
class Task;
class UnkGadgetOwner_800C9CD0;

namespace BkGiant {

/* BkGiant's placement parameters (placeholder type name), in the order of the BK_GIANT
 * parameter table. */
struct UnkBkGiantSetData_80289538 : public UnkEnemySetDataCommon {
    /* Repeats UnkEnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in BkGiant's (see UnkEnemySetData). */
    UnkBkGiantSetData_80289538() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        weaponType = 0;
        offsetY = 0.0f;
        guard = 1;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* 0 (WAIT) or 1 (DROP), the table's labels. */
    /* 0x1C */ int appearType;
    /* 0 to 2: BLACK_SWORD, DARK_HAMMER and BIG_BARREL. Indexes the weapon kind table unchecked. */
    /* 0x20 */ int weaponType;
    /* Added to the start height for the DROP appear type (1). */
    /* 0x24 */ float offsetY;
    /* The "Gurad : ON" entry (spelled so in the table): when set, fn_801A8020 blocks some attacks
     * from the front. */
    /* 0x28 */ int guard;
};
CHECK_SIZEOF(UnkBkGiantSetData_80289538, 0x2C);

/* Original RTTI name. Its vtable (0x805502F0, USA (GUPE8P)) appends to the primary part, at
 * 0x234-0x28C, the entries of its overrides of secondary-base slots, in the order declared below;
 * each is also reached through an adjustment thunk in that base's part. */
class BkGiant : public EnemyWalkerCommon {
  public:
    BkGiant();
    virtual ~BkGiant();
    virtual void fn_8019B3A8(float dt);                                                     // 0x234
    virtual void fn_801A7FA0();                                                             // 0x238
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param); // 0x23C
    virtual int fn_80191A58();                                                              // 0x240
    virtual bool fn_801A84AC();                                                             // 0x244
    virtual void fn_801919C0();                                                             // 0x248
    virtual void fn_8019B3A0();                                                             // 0x24C
    virtual void fn_8019B408(EnemyMotionEventArg &event);                                   // 0x250
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);                            // 0x254
    virtual void fn_801834D4();                                                             // 0x258
    virtual void fn_801812C8();                                                             // 0x25C
    virtual float fn_8019B4E8() const;                                                      // 0x260
    virtual int fn_8017E14C() const;                                                        // 0x264
    virtual int fn_8017EE98();                                                              // 0x268
    virtual int fn_8019B4C8();                                                              // 0x26C
    virtual int fn_8018019C() const;                                                        // 0x270
    virtual int fn_8017FA78();                                                              // 0x274
    virtual int fn_8019B4D0() const;                                                        // 0x278
    virtual int fn_80180C58() const;                                                        // 0x27C
    virtual int fn_8019B4D8();                                                              // 0x280
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);                               // 0x284
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);                               // 0x288
    virtual void fn_801A84DC();                                                             // 0x28C

    /* Returns the weapon type of the placement parameters. Matching workaround: an inferred inline
     * member (name inferred); no release has a copy. fn_8019B3A0 loads the type before it builds
     * the weapon's first constructor argument (USA (GUPE8P) 0x80289138 against 0x80289144), where
     * the compiler reads an inline function's result. In the plain form the second argument names
     * the member, which is then read after the calls of the first. Revisit when a release with a
     * copy turns up. */
    int GetWeaponType() const {
        return m_setData.weaponType;
    }

    /* 0x270 */ UnkBkGiantSetData_80289538 m_setData;
    /* Created by fn_8019B3A0 with the kind of m_setData.weaponType; fn_801A84DC drops it (after
     * placing it at an offset from the enemy) and the destructor deletes it. */
    /* 0x29C */ EnemyWeapon *m_weapon;
    /* Counts the hits by attacks with bit 3 of their flags (fn_801A8020); fn_8019B3A8 clears it
     * once field_0x2A4 passes 10. */
    /* 0x2A0 */ int field_0x2A0;
    /* Time since the last such hit: fn_801A8020 clears it and fn_8019B3A8 advances it. */
    /* 0x2A4 */ float field_0x2A4;
    /* Time to the next idle sound: fn_8019B3A8 counts it down and restarts it at 8 to 12. */
    /* 0x2A8 */ float field_0x2A8;
};
CHECK_SIZEOF(BkGiant, 0x2B0);

/* BkGiant::BkGiantTask (class name from RTTI): the BK_GIANT gadget. */
class BkGiantTask : public EnemyTemplate<BkGiant, BkGiantAI> {
  public:
    BkGiantTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~BkGiantTask();
    /* Allocates the enemy under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(BkGiantTask, 0x360);

} // namespace BkGiant

#endif
