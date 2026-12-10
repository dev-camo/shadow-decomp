#ifndef GAME_UNKMODELCOMMAND_804CD558_H
#define GAME_UNKMODELCOMMAND_804CD558_H

#include <dolphin/types.h>
#include "layout_check.h"

/* Three values for one motion of UnkModel_8022F058 (0xC bytes; placeholder name, after the first
 * static table, the Air Wing model's at USA (GUPE8P) 0x804CD558): when the motion changes, the
 * model passes the entry for the new motion to the owner's character in a
 * Player::SetExternalMotionCommand, adding the descriptor's resource offset to each value that is
 * not negative. Unk801B8828::fn_801B982C returns the cars' motions in the same form. */
struct UnkModelCommand_804CD558 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ s32 field_0x4;
    /* 0x8 */ s32 field_0x8;
};
CHECK_SIZEOF(UnkModelCommand_804CD558, 0xC);

#endif
