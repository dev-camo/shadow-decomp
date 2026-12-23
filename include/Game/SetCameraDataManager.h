#ifndef GAME_SETCAMERADATAMANAGER_H
#define GAME_SETCAMERADATAMANAGER_H

#include "Game/CameraModeUser.h"
#include "Game/CharaColliBase.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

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

    Vector3 GetPos() const {
        return Vector3(m_posX, m_posY, m_posZ);
    }
    UnkRotation3 GetRot() const {
        UnkRotation3 rot;
        rot.x = m_rotX;
        rot.y = m_rotY;
        rot.z = m_rotZ;
        return rot;
    }

    /* 0x00 */ int m_type;
    /* 0x04 */ float m_posX;
    /* 0x08 */ float m_posY;
    /* 0x0C */ float m_posZ;
    /* 0x10 */ float m_rotX;
    /* 0x14 */ float m_rotY;
    /* 0x18 */ float m_rotZ;
    /* 0x1C */ Size m_size;
};
CHECK_SIZEOF(UnkCameraShape_801C886C, 0x28);

/* Bits of UnkSetCameraData_801C7D58::field_0x10 that tell for which layout of the stage's objects
 * an entry is meant (names inferred). The stage camera manager tests bit 1 when
 * lbl_8057D6A0.field_0xCC.field_0x59 is set, for which the objects of stgXXXX_hrd.dat are loaded,
 * and bit 0 otherwise, for stgXXXX_nrm.dat. An enumeration: the PS2 release (SLUS-21261) narrows
 * the chosen value to one byte (0x42F344), the size of a small enumeration there. */
enum UnkSetCameraBit_801C7D58 { SET_CAMERA_BIT_NORMAL = 0, SET_CAMERA_BIT_HARD = 1 };

/* Single camera set-data entry loaded from stgXXXX/stgXXXX_cam.dat (placeholder name; USA copy
 * constructor 0x801C80A4, destructor 0x801C7D58). */
struct UnkSetCameraData_801C7D58 {
    ~UnkSetCameraData_801C7D58();

    /* The flags that a camera entry gets from this set-data entry: 0x1, 0x4 and 0x8 for bits 5, 7
     * and 8 of field_0x10.
     * Matching workaround: the function and its name are inferred. The GameCube, PS2 and Xbox
     * releases have only expanded copies: in the camera sources' GetFlags (USA (GUPE8P) 0x801C8CC4,
     * PS2 (SLUS-21261) 0x447648, North American Xbox 0x160840) and in the stage camera manager's
     * SetState (USA 0x801CA394, PS2 0x42FBBC, Xbox 0x16198F). With the tests written out in
     * SetState, the compiler assigns other registers there (r27 instead of r26 at USA 0x801CA1FC
     * and 0x801CA5C4). The original keeps the address of the flag word in a register (USA
     * 0x801C8CFC, PS2 0x44764C), so the function takes a reference to it: with field_0x10 itself in
     * the three tests, GetFlags differs in 30 of its 40 words. Revisit if a copy is found or
     * written-out tests give these registers. */
    u32 GetEntryFlags() const {
        u32 flags = 0;
        const UnkBitFlags_80014E04 &bits = field_0x10;

        if (bits.Test(5)) {
            flags |= 0x1;
        }
        if (bits.Test(7)) {
            flags |= 0x4;
        }
        if (bits.Test(8)) {
            flags |= 0x8;
        }
        return flags;
    }

    /* 0x00 */ u32 field_0x0;
    /* Compared as signed: with 0 at 0x801C9BA8 and with a camera mode's UnkSlot0 result at
     * 0x801CA6C8 and 0x801CA76C. */
    /* 0x04 */ int field_0x4;
    /* Compared as signed: with an int argument at 0x801C9E30 and with -1 at 0x801CA984. */
    /* 0x08 */ int field_0x8;
    /* 0x0C */ u32 field_0xC;
    /* 0x10 */ UnkBitFlags_80014E04 field_0x10;
    /* Compared as signed with an int argument at 0x801C9D78. */
    /* 0x14 */ int field_0x14;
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

    /* The first entry, the end and the number of entries of m_data (names inferred). The stage
     * camera manager is their first caller: the linked copies (USA 0x801C9CF0, 0x801C9CCC and
     * 0x801C9D14) follow its trigger builder (0x801C9B00). */
    std::vector<UnkSetCameraData_801C7D58 *>::iterator GetDataBegin() {
        return m_data.begin();
    }
    std::vector<UnkSetCameraData_801C7D58 *>::iterator GetDataEnd() {
        return m_data.end();
    }
    size_t GetDataCount() {
        return m_data.size();
    }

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
