#ifndef GAME_GUNBEETLE_H
#define GAME_GUNBEETLE_H

#include "Game/FlyerCommonBase.h"
#include "layout_check.h"

/* Original RTTI name; EnemyTemplate<GunBeetleBase, GunBeetleAI> combines it with GunBeetleAI, whose
 * constructor casts the enemy's display component to it. Only the destructor and the members that
 * GunBeetleAI uses are declared; its own storage is not classified. Its type record (base list
 * 0x8052F2A0, USA) places the shared EnemyReferer base, the last 4 bytes, at 0x3A4. */
class GunBeetleBase : public FlyerCommonBase {
  public:
    /* The original (0x8019475C, USA) first handles the object held at 0x358, if any: it deletes
     * the object that one holds at 0x4 through its virtual destructor when set and clears that
     * pointer, then deletes it and clears 0x358. When locking the weak pointer to an effect element
     * at 0x35C gives a non-null shared pointer, it clears bit 0 of the element's word at 0x18. It
     * calls fn_801D455C on each UnkSoundHandle_801D3DC8 at 0x36C and 0x388 whose first word is set,
     * then destroys the weak pointer and runs FlyerCommonBase's destructor. */
    virtual ~GunBeetleBase();
    // Defined in the class: the DOL keeps the GunBeetleAI file's copy (0x80184620, USA), which
    // follows its first caller there.
    virtual bool fn_80183ACC() {
        return field_0x32C == 1;
    }
    virtual void fn_80183AD4();
    virtual void fn_80183A58();

    // Unclassified storage.
    /* 0x310 */ unsigned char field_0x310[0x32C - 0x310];
    /* 0x32C */ int field_0x32C;
    // Unclassified storage.
    /* 0x330 */ unsigned char field_0x330[0x3A4 - 0x330];
};
CHECK_SIZEOF(GunBeetleBase, 0x3A8);

#endif
