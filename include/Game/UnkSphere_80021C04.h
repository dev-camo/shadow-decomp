#ifndef GAME_UNK_SPHERE_80021C04_H
#define GAME_UNK_SPHERE_80021C04_H

#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

/* A sphere of a centre and a radius (placeholder name; layout from the constructor at 0x80021C04,
 * which copies the centre to 0x0 and stores the radius at 0xC). */
struct UnkSphere_80021C04 {
    UnkSphere_80021C04();
    UnkSphere_80021C04(const Fn8040Vector3 *center, float radius)
        : m_center(*center), m_radius(radius) {}

    /* 0x00 */ Fn8040Vector3 m_center;
    /* 0x0C */ float m_radius;
};
CHECK_SIZEOF(UnkSphere_80021C04, 0x10);

#endif
