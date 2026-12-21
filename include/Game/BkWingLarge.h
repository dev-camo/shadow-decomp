#ifndef GAME_BKWINGLARGE_H
#define GAME_BKWINGLARGE_H

#include "Game/BkWingLargeAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/FlyerCommonBase.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "layout_check.h"

class Task;
class UnkGadgetOwner_800C9CD0;

/* BkWingLargeBase's placement parameters (placeholder type name): the shared flyer layout and one
 * more word. BkWingLargeBase copies 0x3C bytes of placement data into it and passes it to
 * FlyerCommonBase::fn_80193790. */
struct UnkBkWingLargeSetData_80190770 : public UnkFlyerSetData_801907A8 {
    /* Defined in the class: the DOL keeps a copy (0x80190770 in USA (GUPE8P), 0x80190AE8 in Japan
     * (GUPJ8P), 0x80190B24 in PAL (GUPP8P)) after its only caller (0x80190714, USA), followed by
     * the weak copy of the shared constructor it calls. */
    UnkBkWingLargeSetData_80190770() : field_0x38(0) {}

    /* BkWingLargeAI tests its low four bits and the four bits above them. */
    /* 0x38 */ unsigned int field_0x38;
};
CHECK_SIZEOF(UnkBkWingLargeSetData_80190770, 0x3C);

/* Original RTTI name; EnemyTemplate<BkWingLargeBase, BkWingLargeAI> combines it with
 * BkWingLargeAI, whose constructor casts the enemy's display component to it. Only the destructor
 * and the members that BkWingLargeAI uses are declared; the rest of its storage is not classified.
 * Its type record (base list 0x8052E0E8, USA) places the shared EnemyReferer base, the last 4
 * bytes, at 0x368. */
class BkWingLargeBase : public FlyerCommonBase {
  public:
    BkWingLargeBase();
    /* Stops the wing sound when it is playing. */
    virtual ~BkWingLargeBase();
    // Defined in the class: the DOL keeps the BkWingLargeAI file's copies (0x801815A8 and
    // 0x8018141C, USA), each after its first caller there.
    virtual bool fn_80183ACC() {
        return m_setData.appearType == 1;
    }
    virtual bool fn_80183AC4() {
        return m_setData.actionType == 1;
    }
    virtual void fn_80183AD4();
    virtual void fn_80183A58();
    virtual int fn_80191A58();
    /* 1 when the low four bits of the placement word are set, else 0 (meaning unknown). */
    virtual bool fn_8017B8CC();
    virtual void fn_801919C0();
    virtual void fn_8019B3A8(float dt);
    virtual void fn_801812C8();
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8017FA78();
    virtual int fn_8018019C() const;
    virtual int fn_8019B4D0() const;
    virtual int fn_80180C58() const;
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual float fn_8019B4E0() const;

    /* 0x310 */ UnkBkWingLargeSetData_80190770 m_setData;
    /* The wing sound, played while the byte at 0x30C is set. */
    /* 0x34C */ UnkSoundHandle_801D3DC8 m_wingSound;
};
CHECK_SIZEOF(BkWingLargeBase, 0x36C);

class BkWingLarge : public EnemyTemplate<BkWingLargeBase, BkWingLargeAI> {
  public:
    BkWingLarge(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~BkWingLarge();
    /* Allocates the enemy under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(BkWingLarge, 0x430);

#endif
