#ifndef GAME_SETCAMERARANGE_H
#define GAME_SETCAMERARANGE_H

#include "Game/CharaColliBase.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* Collision-volume description embedded at +0x1C of each camera trigger entry (placeholder name;
 * USA destructor 0x801C886C, position getter 0x801C7D3C, rotation getter 0x801C8810). */
struct UnkCameraShape_801C886C {
    struct Size {
        float v[3];
    };

    /* The shapes: the set camera editor that the North American Xbox release still contains prints
     * the member's value as "RANGE:[%s]" (0x168FF4) with these names (table at 0x500E34). The name
     * of the type is inferred. */
    enum Range { RANGE_SPHERE, RANGE_BOX, RANGE_CAPSULE, RANGE_CYLINDER, RANGE_PLANE };

    UnkCameraShape_801C886C(const UnkCameraShape_801C886C &other)
        : m_range(other.m_range), m_posX(other.m_posX), m_posY(other.m_posY), m_posZ(other.m_posZ),
          m_rotX(other.m_rotX), m_rotY(other.m_rotY), m_rotZ(other.m_rotZ), m_size(other.m_size) {}
    ~UnkCameraShape_801C886C();

    Vector3 GetPos() const {
        return Vector3(m_posX, m_posY, m_posZ);
    }
    Angle3 GetRot() const {
        Angle3 rot;
        rot.x = m_rotX;
        rot.y = m_rotY;
        rot.z = m_rotZ;
        return rot;
    }

    /* 0x00 */ int m_range;
    /* 0x04 */ float m_posX;
    /* 0x08 */ float m_posY;
    /* 0x0C */ float m_posZ;
    /* 0x10 */ float m_rotX;
    /* 0x14 */ float m_rotY;
    /* 0x18 */ float m_rotZ;
    /* By the editor's labels (0x16B600): the radius of a sphere, the half lengths of a box, the
     * radius and the half height of a capsule or a cylinder, the half lengths of a plane. */
    /* 0x1C */ Size m_size;
};
CHECK_SIZEOF(UnkCameraShape_801C886C, 0x28);

/* Builds a CharaColliBase probe for a camera set-data trigger shape (placeholder name; USA
 * 0x801C8470). Supports five shape types (0..4) and returns an empty shared_ptr otherwise. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_801C8470(const UnkCameraShape_801C886C *shape);

#endif
