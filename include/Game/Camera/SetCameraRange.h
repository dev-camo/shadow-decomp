#ifndef GAME_CAMERA_SETCAMERARANGE_H
#define GAME_CAMERA_SETCAMERARANGE_H

#include "Game/Collision/CharaColliBase.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

/* The range of a set camera: a shape with its place, as it stands in the file (names inferred). */
struct SetCameraRange {
    struct Size {
        float v[3];
    };

    /* The shapes: the set camera editor that the North American Xbox release still contains prints
     * the member's value as "RANGE:[%s]" (0x168FF4) with these names (table at 0x500E34). */
    enum Type { TYPE_SPHERE, TYPE_BOX, TYPE_CAPSULE, TYPE_CYLINDER, TYPE_PLANE };

    SetCameraRange(const SetCameraRange &other)
        : m_type(other.m_type), m_posX(other.m_posX), m_posY(other.m_posY), m_posZ(other.m_posZ),
          m_rotX(other.m_rotX), m_rotY(other.m_rotY), m_rotZ(other.m_rotZ), m_size(other.m_size) {}
    ~SetCameraRange();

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
    /* Makes the collision object of the range (USA (GUPE8P) 0x801C8470). Returns an empty pointer
     * for a type that does not exist. A member in the North American Xbox release (0x165E40; name
     * inferred). */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> CreateColli() const;

    /* 0x00 */ int m_type; /* Type */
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
CHECK_SIZEOF(SetCameraRange, 0x28);

} // namespace PJSCamera

#endif
