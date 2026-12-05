#ifndef GAME_BKWINGLARGE_H
#define GAME_BKWINGLARGE_H

#include "Game/FlyerCommonBase.h"
#include "layout_check.h"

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
    /* The original (0x801904C4, USA) calls fn_801D455C on the UnkSoundHandle_801D3DC8 at 0x34C
     * when its first word is set, then runs FlyerCommonBase's destructor. */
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

    /* 0x310 */ UnkBkWingLargeSetData_80190770 m_setData;
    // Unclassified storage; the destructor treats its start (0x34C) as an UnkSoundHandle_801D3DC8.
    /* 0x34C */ unsigned char field_0x34C[0x368 - 0x34C];
};
CHECK_SIZEOF(BkWingLargeBase, 0x36C);

#endif
