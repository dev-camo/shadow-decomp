#ifndef GAME_UNKCYLINDER_80034854_H
#define GAME_UNKCYLINDER_80034854_H

#include "Game/RotateOrder.h"
#include "Game/fn_8040_vector_types.h"
#include <rw/rwcore.h>
#include "layout_check.h"

/* A cylinder of a centre, a half length, a radius and a rotation (placeholder name; layout from its
 * constructor at USA (GUPE8P) 0x80034854, which converts the centre to an RwV3d at 0x0, stores the
 * two floats at 0xC and 0x10, copies the rotation to 0x14 and stores the order at 0x20).
 * SonicteamUSA::System::DebugDispCylinder keeps one and draws it with the half length along z and
 * the radius across x and y; the collision world's fn_800C7B4C and fn_800C7A84 build their probes
 * from it. order belongs to the rotation: RangeCylinder passes both to RotateMatrix. The float
 * names are inferred. */
struct UnkCylinder_80034854 {
    UnkCylinder_80034854(const Vector3 &center, const UnkRotation3 &rotation, RotateOrder order,
                         float halfLength, float radius);
    /* Read the half length and the radius (names inferred). Matching workaround: no out-of-line
     * copy exists, so these inline accessors are inferred from the code they give. Reading the
     * fields directly instead makes RangeCylinder's UnkSlot13 and fn_80033960 (USA (GUPE8P)
     * 0x80032CB8 and 0x80033960) four words shorter each and changes fn_80033258; all three match
     * through the accessors. Revisit if a name source for the cylinder's members turns up. */
    float GetHalfLength() const {
        return m_halfLength;
    }
    float GetRadius() const {
        return m_radius;
    }

    /* 0x00 */ RwV3d m_center;
    /* 0x0C */ float m_halfLength;
    /* 0x10 */ float m_radius;
    /* 0x14 */ UnkRotation3 m_rotation;
    /* 0x20 */ RotateOrder m_order; /* name inferred */
};
CHECK_SIZEOF(UnkCylinder_80034854, 0x24);

#endif
