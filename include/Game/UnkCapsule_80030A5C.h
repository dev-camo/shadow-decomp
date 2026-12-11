#ifndef GAME_UNKCAPSULE_80030A5C_H
#define GAME_UNKCAPSULE_80030A5C_H

#include "Game/fn_8040_vector_types.h"
#include <rw/rwcore.h>
#include "layout_check.h"

/* A capsule of a centre, a half length, a radius and a rotation (placeholder name; layout from its
 * constructor at USA (GUPE8P) 0x80030A5C, which converts the centre to an RwV3d at 0x0, stores the
 * two floats at 0xC and 0x10, copies the rotation to 0x14 and stores its int argument at 0x20).
 * It has the layout of UnkCylinder_80034854 but its own constructor.
 * SonicteamUSA::System::DebugDispCapsule keeps one (passing 0 as arg2) and draws it with the half
 * length along z and the radius across x and y; fn_800C78D4 builds one for a collision probe. The
 * pointer parameters and the float names are inferred. The constructor reads center and rotation
 * without a null check and copies their values, so both must point to readable objects while it
 * runs. */
struct UnkCapsule_80030A5C {
    UnkCapsule_80030A5C(const Fn8040Vector3 *center, const UnkRotation3 *rotation, int arg2,
                        float halfLength, float radius);

    /* 0x00 */ RwV3d m_center;
    /* 0x0C */ float m_halfLength;
    /* 0x10 */ float m_radius;
    /* 0x14 */ UnkRotation3 m_rotation;
    /* 0x20 */ int field_0x20;
};
CHECK_SIZEOF(UnkCapsule_80030A5C, 0x24);

#endif
