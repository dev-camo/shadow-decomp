#ifndef GAME_UNKSTATE_802C7FC0_H
#define GAME_UNKSTATE_802C7FC0_H

#include "dolphin/types.h"
#include "layout_check.h"

/* A selection with a current and a saved copy (placeholder name; the original class is unknown).
 * AdvReal::SelectMode keeps its menu position in one (s_settings, constructed by the file's static
 * initializer); its methods are defined at the start of the ElecCircuitExit unit. */
struct UnkStateFields_802C7FC0 {
    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ bool field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ bool field_0x10;
};
CHECK_SIZEOF(UnkStateFields_802C7FC0, 0x14);

class UnkState_802C7FC0 {
  public:
    /* Clears the current copy and saves it (0x802C7FC0). */
    UnkState_802C7FC0();
    /* Clears the current copy, saves it and sets index to -1. */
    void fn_802C7FF0();
    /* Copies the current copy to the saved one and clears dirty. */
    void fn_802C8034();

    /* 0x00 */ UnkStateFields_802C7FC0 cur;
    /* 0x14 */ UnkStateFields_802C7FC0 saved;
    /* 0x28 */ bool dirty;
    /* 0x2C */ s32 index;
};
CHECK_SIZEOF(UnkState_802C7FC0, 0x30);

#endif
