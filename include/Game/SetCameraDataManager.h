#ifndef GAME_SETCAMERADATAMANAGER_H
#define GAME_SETCAMERADATAMANAGER_H

#include "Game/CameraAdjustParam.h"
#include "Game/CameraModeParam.h"
#include "Game/CameraRequest.h"
#include "Game/CharaColliBase.h"
#include "Game/BitSet.h"
#include "Game/Geometry.h"
#include <dolphin/types.h>
#include <vector>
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

/* The bits of UnkSetCameraData_801C7D58::m_setFlag. The set camera editor of the North American
 * Xbox release has a check box with a label for each (0x16AC81 to 0x16B113): NormalSet, HardSet,
 * UseComId, NoUtility, CancelUtil, ResetStart, OnlyGravity, NoColli and NoLookColli. The first two
 * tell for which layout of the stage's objects an entry is meant: the stage camera manager tests
 * SET_CAMERA_BIT_HARD_SET when g_gameState.sequence.isHardMode is set, for which the objects of
 * stgXXXX_hrd.dat are loaded, and SET_CAMERA_BIT_NORMAL_SET otherwise, for stgXXXX_nrm.dat. An
 * enumeration: the PS2 release (SLUS-21261) narrows the chosen value to one byte (0x42F344), the
 * size of a small enumeration there. The name of the type is a placeholder. */
enum UnkSetCameraBit_801C7D58 {
    SET_CAMERA_BIT_NORMAL_SET,
    SET_CAMERA_BIT_HARD_SET,
    SET_CAMERA_BIT_USE_COM_ID,
    SET_CAMERA_BIT_NO_UTILITY,
    SET_CAMERA_BIT_CANCEL_UTIL,
    SET_CAMERA_BIT_RESET_START,
    SET_CAMERA_BIT_ONLY_GRAVITY,
    SET_CAMERA_BIT_NO_COLLI,
    SET_CAMERA_BIT_NO_LOOK_COLLI
};

/* Single camera set-data entry loaded from stgXXXX/stgXXXX_cam.dat (placeholder name; USA copy
 * constructor 0x801C80A4, destructor 0x801C7D58). The North American Xbox release still contains
 * the editor of these entries (0x165000 to 0x16F000), which prints a label for each member that it
 * changes: the members from 0x4 to 0x18 are named after MODE, LEVEL, ADJUST_ID, SETFLAG, COMMAND
 * and COMID. */
struct UnkSetCameraData_801C7D58 {
    ~UnkSetCameraData_801C7D58();

    /* The flags for a request of this camera.
     * Matching workaround: the function and its name are inferred. The GameCube, PS2 and Xbox
     * releases have only expanded copies: in the camera sources' GetFlags (USA (GUPE8P) 0x801C8CC4,
     * PS2 (SLUS-21261) 0x447648, North American Xbox 0x160840) and in the stage camera manager's
     * SetState (USA 0x801CA394, PS2 0x42FBBC, Xbox 0x16198F). With the tests written out in
     * SetState, the compiler assigns other registers there (r27 instead of r26 at USA 0x801CA1FC
     * and 0x801CA5C4). The original keeps the address of the flag word in a register (USA
     * 0x801C8CFC, PS2 0x44764C), so the function takes a reference to it: with m_setFlag itself in
     * the three tests, GetFlags differs in 30 of its 40 words. Revisit if a copy is found or
     * written-out tests give these registers. */
    u32 GetRequestFlags() const {
        using SonicteamUSA::System::Camera::CameraRequest;

        u32 flags = 0;
        const BitSet32 &bits = m_setFlag;

        if (bits.Test(SET_CAMERA_BIT_RESET_START)) {
            flags |= CameraRequest::FLAG_RESET_START;
        }
        if (bits.Test(SET_CAMERA_BIT_NO_COLLI)) {
            flags |= CameraRequest::FLAG_NO_COLLI;
        }
        if (bits.Test(SET_CAMERA_BIT_NO_LOOK_COLLI)) {
            flags |= CameraRequest::FLAG_NO_LOOK_COLLI;
        }
        return flags;
    }

    /* 0x00 */ u32 field_0x0;
    /* The id under which PJSCameraFactory registers the camera mode; 0 ("Command") stands for an
     * entry that has a command instead of a camera mode. Compared as signed: with 0 at 0x801C9BA8
     * and with a camera mode's id at 0x801CA6C8 and 0x801CA76C. */
    /* 0x04 */ int m_mode;
    /* The priority of the entry. Compared as signed: with an int argument at 0x801C9E30 and with -1
     * at 0x801CA984. */
    /* 0x08 */ int m_level;
    /* The id under which PJSCameraFactory registers the camera adjuster. */
    /* 0x0C */ u32 m_adjustId;
    /* 0x10 */ BitSet32 m_setFlag; /* UnkSetCameraBit_801C7D58 */
    /* The editor's names are Null for 0 and ResetDefault for 1 (table at 0x500E1C). Compared as
     * signed with an int argument at 0x801C9D78. */
    /* 0x14 */ int m_command;
    /* The communication id that SET_CAMERA_BIT_USE_COM_ID refers to. */
    /* 0x18 */ u32 m_comId;
    /* 0x1C */ UnkCameraShape_801C886C m_shape;
    /* 0x44 */ SonicteamUSA::System::Camera::CameraModeParam m_modeParams;
    /* 0xB0 */ SonicteamUSA::System::Camera::CameraAdjustParam m_cameraParams;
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
    SetCameraDataManager(int stageNumber);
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

    /* 0x00 */ int m_stageNumber;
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
