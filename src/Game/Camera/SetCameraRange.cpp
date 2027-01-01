/* The destructor of a set camera's range and the function that makes its collision object, USA
 * (GUPE8P) 0x801C8470-0x801C88A8. File name inferred: the North American Xbox release links this
 * part of the folder in alphabetical order, and this one (0x165E40) stands behind
 * SetCameraDataManager.cpp there. They are a file of their own: ~SetCameraData calls
 * ~SetCameraRange (0x801C7D94), which the game's automatic inlining would have expanded within one
 * file, and the next file has a constant 0.0 of its own (0x805F5CC8 behind this one's at
 * 0x805F5CC0). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Camera/SetCameraRange.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliManager.h"

using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace PJSCamera {

SetCameraRange::~SetCameraRange() {}

boost::shared_ptr<CharaColliBase> SetCameraRange::CreateColli() const {
    int type = m_type;
    boost::shared_ptr<CharaColliBase> colli;
    switch (type) {
    case TYPE_SPHERE:
        colli = CharaColliManagerSingleton::Instance()->CreateSphere(
            GetPos(), m_size.v[0], 0, CULLING_GROUP_AREA, 0, g_noOwner, g_zeroVector);
        break;
    case TYPE_BOX:
        colli = CharaColliManagerSingleton::Instance()->CreateBox(
            GetPos(), Vector3(m_size.v[0], m_size.v[1], m_size.v[2]), GetRot(), ROTATE_ORDER_YXZ, 0,
            CULLING_GROUP_AREA, 0, g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    case TYPE_CYLINDER:
        colli = CharaColliManagerSingleton::Instance()->CreateCylinder(
            GetPos(), m_size.v[1], m_size.v[0], GetRot(), ROTATE_ORDER_YXZ, 0, CULLING_GROUP_AREA,
            0, g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    case TYPE_CAPSULE:
        colli = CharaColliManagerSingleton::Instance()->CreateCapsule(
            GetPos(), m_size.v[1], m_size.v[0], GetRot(), ROTATE_ORDER_YXZ, 0, CULLING_GROUP_AREA,
            0, g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    case TYPE_PLANE:
        colli = CharaColliManagerSingleton::Instance()->CreateBox(
            GetPos(), Vector3(m_size.v[0], m_size.v[1], 0.0f), GetRot(), ROTATE_ORDER_YXZ, 0,
            CULLING_GROUP_AREA, 0, g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    }
    return colli;
}

} // namespace PJSCamera
