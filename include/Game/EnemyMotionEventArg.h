#ifndef GAME_ENEMYMOTIONEVENTARG_H
#define GAME_ENEMYMOTIONEVENTARG_H

#include <dolphin/types.h>
#include "layout_check.h"

/* EnemyMotion passes an event ID and its payload to the callback by non-const
 * reference. EnemyDispCommon and EggLastMech both bind handlers whose RTTI names
 * contain EnemyMotionEventArg &. A typedef would name the underlying type there.
 *
 * Only the accessed prefix is known. EnemyMotion::Update stores the halfword and
 * pointer at offsets 0 and 4 (USA 0x801A4A04 and 0x801A4A0C). Four unused bytes
 * follow this copy on the stack before the saved registers. The size check covers
 * the known fields only. Their names follow Player::MotionEventArgs. */
struct EnemyMotionEventArg {
    /* A frame event fires as playback crosses its frame. A window fires on each
     * update from its start through its end, inclusive. The dash and hover clips
     * use -1 for the end of the motion. Event names are inferred. */
    enum Id {
        MOTION_ATTRIBUTE = 0x5000,
        DISPLAY_FRAME = 0x5003,
        ATTACK_WINDOW = 0xD000,
        DISPLAY_WINDOW = 0xD004
    };

    EnemyMotionEventArg(u16 id, void *data) : eventId(id), payload(data) {}

    /* 0x0 */ u16 eventId;
    /* 0x4 */ void *payload;
};
CHECK_SIZEOF(EnemyMotionEventArg, 0x8);

#endif
