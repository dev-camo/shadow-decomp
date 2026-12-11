#ifndef GAME_UNKBOX_8002DBC8_H
#define GAME_UNKBOX_8002DBC8_H

#include "Game/fn_8040_vector_types.h"
#include <rw/rwcore.h>
#include "layout_check.h"

/* A box of a centre, half sizes and a rotation (placeholder name; layout from its constructor at
 * USA (GUPE8P) 0x8002DBC8, which copies the centre to 0x0, the half sizes to 0xC and the rotation
 * to 0x18 and stores its last argument at 0x24). fn_800C7C34 builds its box probe from it,
 * fn_800C7D04 also constructs one, and SonicteamUSA::System::DebugDispBox keeps one (passing 0
 * as arg3). The pointer parameters are inferred. The constructor reads all three without a null
 * check and copies their values, so they must point to readable objects while it runs. */
struct UnkBox_8002DBC8 {
    UnkBox_8002DBC8(const Fn8040Vector3 *center, const Fn8040Vector3 *halfSize,
                    const UnkRotation3 *rotation, int arg3);

    /* 0x00 */ RwV3d m_center;
    /* 0x0C */ RwV3d m_halfSize;
    /* 0x18 */ UnkRotation3 m_rotation;
    /* 0x24 */ int field_0x24;
};
CHECK_SIZEOF(UnkBox_8002DBC8, 0x28);

#endif
