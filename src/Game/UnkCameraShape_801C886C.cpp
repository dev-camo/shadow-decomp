/* The destructor of the camera triggers' collision shape and the function that builds the probe for
 * one, USA (GUPE8P) 0x801C8470-0x801C88A8 (the original file name is unknown; the unit is named
 * after the class). They are a file of their own: the destructor of UnkSetCameraData_801C7D58 calls
 * ~UnkCameraShape_801C886C (0x801C7D94), which the game's automatic inlining would have expanded
 * within one file, and the next file has a constant 0.0 of its own (0x805F5CC8 behind this one's at
 * 0x805F5CC0). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/SetCameraDataManager.h"
#include "Game/CharInfo.h"
#include "Game/UnkWorld_80021B08.h"

using SonicteamUSA::System::CharaColli::CharaColliBase;

UnkCameraShape_801C886C::~UnkCameraShape_801C886C() {}

/* Builds a CharaColliBase probe for shape->m_range. */
boost::shared_ptr<CharaColliBase> fn_801C8470(const UnkCameraShape_801C886C *shape) {
    int range = shape->m_range;
    boost::shared_ptr<CharaColliBase> probe;
    switch (range) {
    case UnkCameraShape_801C886C::RANGE_SPHERE:
        probe = WorldSingleton::Instance()->fn_800C7EA8(shape->GetPos(), shape->m_size.v[0], 0, 0xE,
                                                        0, lbl_805EE698, lbl_805E07A0);
        break;
    case UnkCameraShape_801C886C::RANGE_BOX:
        probe = WorldSingleton::Instance()->fn_800C7D04(
            shape->GetPos(), Vector3(shape->m_size.v[0], shape->m_size.v[1], shape->m_size.v[2]),
            shape->GetRot(), 1, 0, 0xE, 0, lbl_805EE698, lbl_805E07A0, lbl_805E07B8, 0);
        break;
    case UnkCameraShape_801C886C::RANGE_CYLINDER:
        probe = WorldSingleton::Instance()->fn_800C7B4C(shape->GetPos(), shape->GetRot(), 1, 0, 0xE,
                                                        0, lbl_805EE698, lbl_805E07A0, lbl_805E07B8,
                                                        0, shape->m_size.v[1], shape->m_size.v[0]);
        break;
    case UnkCameraShape_801C886C::RANGE_CAPSULE:
        probe = WorldSingleton::Instance()->fn_800C799C(shape->GetPos(), shape->GetRot(), 1, 0, 0xE,
                                                        0, lbl_805EE698, lbl_805E07A0, lbl_805E07B8,
                                                        0, shape->m_size.v[1], shape->m_size.v[0]);
        break;
    case UnkCameraShape_801C886C::RANGE_PLANE:
        probe = WorldSingleton::Instance()->fn_800C7D04(
            shape->GetPos(), Vector3(shape->m_size.v[0], shape->m_size.v[1], 0.0f), shape->GetRot(),
            1, 0, 0xE, 0, lbl_805EE698, lbl_805E07A0, lbl_805E07B8, 0);
        break;
    }
    return probe;
}
