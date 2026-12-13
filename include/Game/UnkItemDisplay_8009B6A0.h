#ifndef GAME_UNKITEMDISPLAY_8009B6A0_H
#define GAME_UNKITEMDISPLAY_8009B6A0_H

#include "Game/Singleton.h"
#include "layout_check.h"
#include <dolphin/types.h>

/* Singleton object returned by UnkItemDisplaySingleton_8009B6A0::Instance()
 * (USA (GUPE8P) 0x8009B6A0; placeholder name). Constructed at USA 0x803450C0 and destroyed at
 * USA 0x80344FDC; GetItemCommand::fn_801D9CFC calls fn_80344E78 on it when field_0x1C is set. */
class UnkItemDisplay_8009B6A0 {
  public:
    UnkItemDisplay_8009B6A0();
    ~UnkItemDisplay_8009B6A0();

    void fn_80344E78(int playerIdx, int item, int count);

    /* 0x00 */ u8 field_0x0[0x10];
};
CHECK_SIZEOF(UnkItemDisplay_8009B6A0, 0x10);

typedef Sonicteam::System::Singleton<UnkItemDisplay_8009B6A0,
                                     Sonicteam::System::CreateStatic<UnkItemDisplay_8009B6A0> >
    UnkItemDisplaySingleton_8009B6A0;

#endif
