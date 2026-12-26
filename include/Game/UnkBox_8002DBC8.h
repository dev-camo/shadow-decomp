#ifndef GAME_UNKBOX_8002DBC8_H
#define GAME_UNKBOX_8002DBC8_H

#include "Game/RotateOrder.h"
#include "Game/fn_8040_vector_types.h"
#include <rw/rwcore.h>
#include "layout_check.h"

/* A box of a centre, half sizes and a rotation (placeholder name; layout from its constructor at
 * USA (GUPE8P) 0x8002DBC8, which copies the centre to 0x0, the half sizes to 0xC and the rotation
 * to 0x18 and stores its last argument at 0x24). The collision world's fn_800C7C34 and fn_800C7D04
 * build their probes from it, and SonicteamUSA::System::DebugDispBox keeps one. order belongs to
 * the rotation: RangeBox passes both to RotateMatrix. */
struct UnkBox_8002DBC8 {
    UnkBox_8002DBC8(const Vector3 &center, const Vector3 &halfSize, const UnkRotation3 &rotation,
                    RotateOrder order);

    /* 0x00 */ RwV3d m_center;
    /* 0x0C */ RwV3d m_halfSize;
    /* 0x18 */ UnkRotation3 m_rotation;
    /* 0x24 */ RotateOrder m_order; /* name inferred */
};
CHECK_SIZEOF(UnkBox_8002DBC8, 0x28);

#endif
