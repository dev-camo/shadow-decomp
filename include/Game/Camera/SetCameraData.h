#ifndef GAME_CAMERA_SETCAMERADATA_H
#define GAME_CAMERA_SETCAMERADATA_H

#include "Game/System/BitSet.h"
#include "Game/Camera/CameraAdjustParam.h"
#include "Game/Camera/CameraModeParam.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Camera/SetCameraRange.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace PJSCamera {

/* A set camera, one entry of a stage's stgXXXX/stgXXXX_cam.dat: a camera mode with its parameters
 * and the range in which the player gets it, or a range with a command for the stage camera
 * manager. Addresses are USA (GUPE8P) ones unless another release is named.
 *
 * The names are inferred. The North American Xbox release still contains the editor of these
 * entries (0x166640 to 0x16DB80). Its classes are in the namespace PJSCamera, and it prints a label
 * for each value that it changes: the members from 0x4 to 0x1C are named after MODE, LEVEL,
 * ADJUST_ID, SETFLAG, COMMAND, COMID and RANGE. */
struct SetCameraData {
    /* The bits of m_setFlag, with the names of the editor's check boxes (0x16AC81 to 0x16B113). The
     * first two tell for which layout of the stage's objects an entry is meant: the stage camera
     * manager tests FLAG_HARD_SET when g_gameState.sequence.isHardMode is set, for which the
     * objects of stgXXXX_hrd.dat are loaded, and FLAG_NORMAL_SET otherwise, for stgXXXX_nrm.dat. An
     * enumeration: the PS2 release (SLUS-21261) narrows the chosen value to one byte (0x42F344),
     * the size of a small enumeration there. */
    enum Flag {
        FLAG_NORMAL_SET,
        FLAG_HARD_SET,
        FLAG_USE_COM_ID,   /* the range counts only while the switch m_comId is on */
        FLAG_NO_UTILITY,   /* no utility camera while this camera is used */
        FLAG_CANCEL_UTIL,  /* the start of this camera ends the utility camera */
        FLAG_RESET_START,  /* gives CameraRequest::FLAG_RESET_START */
        FLAG_ONLY_GRAVITY, /* the range counts only for the gravity in m_uint of m_modeParams */
        FLAG_NO_COLLI,     /* gives CameraRequest::FLAG_NO_COLLI */
        FLAG_NO_LOOK_COLLI /* gives CameraRequest::FLAG_NO_LOOK_COLLI */
    };

    /* The commands, with the editor's names (table at 0x500E1C). COMMAND_RESET_DEFAULT ends a
     * camera of level -1, which stays when the player leaves its range. */
    enum Command { COMMAND_NULL, COMMAND_RESET_DEFAULT };

    ~SetCameraData();

    /* The flags for a request of this camera.
     * Matching workaround: the function and its name are inferred. The GameCube, PS2 and Xbox
     * releases have only expanded copies: in StageBaseCamera::GetRequestFlags (USA (GUPE8P)
     * 0x801C8CC4, PS2 (SLUS-21261) 0x447648, North American Xbox 0x160840) and in the stage camera
     * manager's SetState (USA 0x801CA394, PS2 0x42FBBC, Xbox 0x16198F). With the tests written out
     * in SetState, the compiler assigns other registers there (r27 instead of r26 at USA 0x801CA1FC
     * and 0x801CA5C4). The original keeps the address of the flag word in a register (USA
     * 0x801C8CFC, PS2 0x44764C), so the function takes a reference to it: with m_setFlag itself in
     * the three tests, StageBaseCamera::GetRequestFlags differs in 30 of its 40 words. Revisit if a
     * copy is found or written-out tests give these registers. */
    u32 GetRequestFlags() const {
        using SonicteamUSA::System::Camera::CameraRequest;

        u32 flags = 0;
        const BitSet32 &bits = m_setFlag;

        if (bits.Test(FLAG_RESET_START)) {
            flags |= CameraRequest::FLAG_RESET_START;
        }
        if (bits.Test(FLAG_NO_COLLI)) {
            flags |= CameraRequest::FLAG_NO_COLLI;
        }
        if (bits.Test(FLAG_NO_LOOK_COLLI)) {
            flags |= CameraRequest::FLAG_NO_LOOK_COLLI;
        }
        return flags;
    }

    /* The number of the entry: no two entries of a file have the same. Nothing reads it. */
    /* 0x00 */ u32 m_id;
    /* PJSCamera::Mode::Id. An entry with Command has a command instead of a camera mode. Compared
     * as signed: with 0 at 0x801C9BA8 and with a camera mode's id at 0x801CA6C8 and 0x801CA76C. */
    /* 0x04 */ int m_mode;
    /* Where ranges overlap, the camera with the highest level is used. One of level -1 becomes the
     * base camera, which is used wherever no other range applies. Compared as signed: with an int
     * argument at 0x801C9E30 and with -1 at 0x801CA984. */
    /* 0x08 */ int m_level;
    /* PJSCamera::Adjust::Id. */
    /* 0x0C */ u32 m_adjustId;
    /* 0x10 */ BitSet32 m_setFlag; /* Flag */
    /* Command. Compared as signed with an int argument at 0x801C9D78. */
    /* 0x14 */ int m_command;
    /* The switch for FLAG_USE_COM_ID. */
    /* 0x18 */ u32 m_comId;
    /* 0x1C */ SetCameraRange m_range;
    /* 0x44 */ SonicteamUSA::System::Camera::CameraModeParam m_modeParams;
    /* 0xB0 */ SonicteamUSA::System::Camera::CameraAdjustParam m_adjustParams;
};
CHECK_SIZEOF(SetCameraData, 0xDC);
CHECK_OFFSETOF(SetCameraData, m_range, 0x1C);
CHECK_OFFSETOF(SetCameraData, m_modeParams, 0x44);
CHECK_OFFSETOF(SetCameraData, m_adjustParams, 0xB0);

} // namespace PJSCamera

#endif
