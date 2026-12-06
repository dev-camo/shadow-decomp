#ifndef GAME_SETCAMERADATAMANAGER_H
#define GAME_SETCAMERADATAMANAGER_H

#include "Game/CameraModeUser.h"
#include "Game/CharaColliBase.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

/* Placeholder struct for the 4-byte field at +0x10 of UnkSetCameraData_801C7D58; its copy
 * constructor (USA 0x801C7E80) copies the single word out of line. */
struct UnkCameraFlag_801C7E80 {
    UnkCameraFlag_801C7E80(const UnkCameraFlag_801C7E80 &other);

    /* 0x00 */ u32 field_0x0;
};
CHECK_SIZEOF(UnkCameraFlag_801C7E80, 0x4);

/* Collision-volume description embedded at +0x1C of each camera trigger entry (placeholder name;
 * USA destructor 0x801C886C, position getter 0x801C7D3C, rotation getter 0x801C8810). */
struct UnkCameraShape_801C886C {
    struct Size {
        float v[3];
    };

    UnkCameraShape_801C886C(const UnkCameraShape_801C886C &other)
        : m_type(other.m_type), m_posX(other.m_posX), m_posY(other.m_posY), m_posZ(other.m_posZ),
          m_rotX(other.m_rotX), m_rotY(other.m_rotY), m_rotZ(other.m_rotZ), m_size(other.m_size) {}
    ~UnkCameraShape_801C886C();

    Fn8040Vector3 GetPos() const {
        return Fn8040Vector3(m_posX, m_posY, m_posZ);
    }
    UnkRotation3 GetRot() const {
        UnkRotation3 rot;
        rot.x = m_rotX;
        rot.y = m_rotY;
        rot.z = m_rotZ;
        return rot;
    }

    /* 0x00 */ u32 m_type;
    /* 0x04 */ float m_posX;
    /* 0x08 */ float m_posY;
    /* 0x0C */ float m_posZ;
    /* 0x10 */ float m_rotX;
    /* 0x14 */ float m_rotY;
    /* 0x18 */ float m_rotZ;
    /* 0x1C */ Size m_size;
};
CHECK_SIZEOF(UnkCameraShape_801C886C, 0x28);

/* Single camera set-data entry loaded from stgXXXX/stgXXXX_cam.dat (placeholder name; USA copy
 * constructor 0x801C80A4, destructor 0x801C7D58). */
struct UnkSetCameraData_801C7D58 {
    ~UnkSetCameraData_801C7D58();

    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u32 field_0xC;
    /* 0x10 */ UnkCameraFlag_801C7E80 field_0x10;
    /* 0x14 */ u32 field_0x14;
    /* 0x18 */ u32 field_0x18;
    /* 0x1C */ UnkCameraShape_801C886C m_shape;
    /* 0x44 */ UnkCameraModeParams_8000EBB0 m_modeParams;
    /* 0xB0 */ UnkCameraParams_8000B31C m_cameraParams;
};
CHECK_SIZEOF(UnkSetCameraData_801C7D58, 0xDC);
CHECK_OFFSETOF(UnkSetCameraData_801C7D58, m_shape, 0x1C);
CHECK_OFFSETOF(UnkSetCameraData_801C7D58, m_modeParams, 0x44);
CHECK_OFFSETOF(UnkSetCameraData_801C7D58, m_cameraParams, 0xB0);

/* SetCameraDataManager (class and RequestFileLoad method name from the warning string at USA
 * 0x804CF0C0): loads a stage's stgXXXX/stgXXXX_cam.dat camera set-data file and owns the parsed
 * list of UnkSetCameraData_801C7D58 entries. Other method and member names are inferred. */
class SetCameraDataManager {
  public:
    SetCameraDataManager(int stageId);
    ~SetCameraDataManager();

    void RequestFileLoad();
    bool ParseData(const void *data);
    void Clear();

    /* 0x00 */ int m_stageId;
    /* 0x04 */ int m_state;
    /* 0x08 */ char m_path[0x20];
    /* 0x28 */ std::vector<UnkSetCameraData_801C7D58 *> m_data;
};
CHECK_SIZEOF(SetCameraDataManager, 0x34);
CHECK_OFFSETOF(SetCameraDataManager, m_path, 0x08);
CHECK_OFFSETOF(SetCameraDataManager, m_data, 0x28);

/* Builds a CharaColliBase probe for a camera set-data trigger shape (placeholder name; USA
 * 0x801C8470). Supports five shape types (0..4) and returns an empty shared_ptr otherwise. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_801C8470(const UnkCameraShape_801C886C *shape);

#endif
