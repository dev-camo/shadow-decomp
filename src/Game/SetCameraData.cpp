/* The destructor of a camera set-data entry, USA (GUPE8P) 0x801C7D3C-0x801C7E8C. File name
 * inferred: the North American Xbox release links the files of a folder in alphabetical order, and
 * this one (0x165770) stands in front of SetCameraDataManager.cpp there. It is a file of its own:
 * SetCameraDataManager::Clear calls ~UnkSetCameraData_801C7D58 (0x801C7EB8), which the game's
 * automatic inlining would have expanded within one file, and BitSet32's copy constructor
 * (0x801C7E80) stands where the compiler puts the copy of such a template member, at the end of an
 * object. The PS2 release (SLUS-21261) has the destructor at 0x433020, away from the manager's
 * functions (from 0x436B80). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/SetCameraData.h"

using SonicteamUSA::System::Camera::CameraModeParam;

/* Matching workaround: this function and the one at the end of the file stand in for functions that
 * the linker stripped from the game (inferred; their bodies are not the original's). The link keeps
 * three copies that nothing left in this file calls: the shape's GetPos (0x801C7D3C) in front of
 * the destructor, and the copy constructors of the parameter block (0x801C7DC0) and of BitSet32
 * behind it. The compiler emits such a copy only behind a function that uses it, so the user of
 * GetPos may also have been the last function of the file in front of this one. Revisit when the
 * stripped functions are known. */
static void UnkSetCameraData_StrippedCopy(const UnkSetCameraData_801C7D58 *data) {
    BitSet32 flags(data->m_setFlag);
    CameraModeParam modeParams(data->m_modeParams);
}

UnkSetCameraData_801C7D58::~UnkSetCameraData_801C7D58() {}

static Vector3 UnkSetCameraData_StrippedGetPos(const UnkSetCameraData_801C7D58 *data) {
    return data->m_shape.GetPos();
}
