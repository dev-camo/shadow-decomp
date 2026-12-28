/* The destructor of the camera triggers' collision shape and the function that builds the probe for
 * one, USA (GUPE8P) 0x801C8470-0x801C88A8. File name inferred: the North American Xbox release
 * links the files of a folder in alphabetical order, and this one (0x165E40) stands behind
 * SetCameraDataManager.cpp there. They are a file of their own: the destructor of
 * UnkSetCameraData_801C7D58 calls ~UnkCameraShape_801C886C (0x801C7D94), which the game's automatic
 * inlining would have expanded within one file, and the next file has a constant 0.0 of its own
 * (0x805F5CC8 behind this one's at 0x805F5CC0). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/SetCameraRange.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliManager.h"

using SonicteamUSA::System::CharaColli::CharaColliBase;

UnkCameraShape_801C886C::~UnkCameraShape_801C886C() {}

/* Builds a CharaColliBase probe for shape->m_range. */
boost::shared_ptr<CharaColliBase> fn_801C8470(const UnkCameraShape_801C886C *shape) {
    int range = shape->m_range;
    boost::shared_ptr<CharaColliBase> probe;
    switch (range) {
    case UnkCameraShape_801C886C::RANGE_SPHERE:
        probe = CharaColliManagerSingleton::Instance()->CreateSphere(
            shape->GetPos(), shape->m_size.v[0], 0, CULLING_GROUP_AREA, 0, g_noOwner, g_zeroVector);
        break;
    case UnkCameraShape_801C886C::RANGE_BOX:
        probe = CharaColliManagerSingleton::Instance()->CreateBox(
            shape->GetPos(), Vector3(shape->m_size.v[0], shape->m_size.v[1], shape->m_size.v[2]),
            shape->GetRot(), ROTATE_ORDER_YXZ, 0, CULLING_GROUP_AREA, 0, g_noOwner, g_zeroVector,
            g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    case UnkCameraShape_801C886C::RANGE_CYLINDER:
        probe = CharaColliManagerSingleton::Instance()->CreateCylinder(
            shape->GetPos(), shape->GetRot(), ROTATE_ORDER_YXZ, 0, CULLING_GROUP_AREA, 0, g_noOwner,
            g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ, shape->m_size.v[1], shape->m_size.v[0]);
        break;
    case UnkCameraShape_801C886C::RANGE_CAPSULE:
        probe = CharaColliManagerSingleton::Instance()->CreateCapsule(
            shape->GetPos(), shape->GetRot(), ROTATE_ORDER_YXZ, 0, CULLING_GROUP_AREA, 0, g_noOwner,
            g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ, shape->m_size.v[1], shape->m_size.v[0]);
        break;
    case UnkCameraShape_801C886C::RANGE_PLANE:
        probe = CharaColliManagerSingleton::Instance()->CreateBox(
            shape->GetPos(), Vector3(shape->m_size.v[0], shape->m_size.v[1], 0.0f), shape->GetRot(),
            ROTATE_ORDER_YXZ, 0, CULLING_GROUP_AREA, 0, g_noOwner, g_zeroVector, g_zeroRotation,
            ROTATE_ORDER_XYZ);
        break;
    }
    return probe;
}
