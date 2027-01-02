/* PJSCamera::SetCameraDataManager, which loads the set cameras of a stage, USA (GUPE8P)
 * 0x801C7E8C-0x801C8470. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/SetCameraDataManager.h"
#include "Game/System/Memory.h"
#include "Game/System/FileManager.h"
#include "Game/System/Endian.h"
#include "Game/Camera/SetCameraData.h"
#include <cstdio>
#include <cstring>

namespace PJSCamera {

namespace {

/* The version of the files that this code reads, with the words of ParseData's warning. */
enum { CURRENT_VERSION = 3, CURRENT_RELEASE = 20041107 };

/* The start of a stgXXXX_cam.dat file (names inferred). No function reads the stage number, which
 * is the one in the file's name, or the word at 0xC, which is 1 in all files. */
struct SetCameraFileHeader {
    /* 0x0 */ u32 version;
    /* 0x4 */ u32 release;
    /* 0x8 */ u32 stageNumber;
    /* 0xC */ u32 field_0xC;
};
CHECK_SIZEOF(SetCameraFileHeader, 0x10);

/* What follows it, in front of the entries (names inferred). A record of its own: the PS2 release
 * (SLUS-21261) takes its address (0x436C88) and finds the entries behind it (0x436C9C). The first
 * word is 0 in all files, and no function reads it. */
struct SetCameraListHeader {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ u32 count;
};
CHECK_SIZEOF(SetCameraListHeader, 0x8);

} // namespace

SetCameraDataManager::SetCameraDataManager(int stageNumber)
    : m_stageNumber(stageNumber), m_state(STATE_EMPTY) {
    m_data.clear();
    std::memset(m_path, 0, sizeof(m_path));
    std::sprintf(m_path, "stg%04d/stg%04d_cam.dat", m_stageNumber, m_stageNumber);
}

SetCameraDataManager::~SetCameraDataManager() {
    Clear();
}

void SetCameraDataManager::RequestFileLoad() {
    void *data = 0;
    if (FileManager::Instance()->HasFile(m_path)) {
        u32 size;
        data = FileManager::Instance()->Load(m_path, &size);
        SwapWords(data, size);
    } else {
        std::printf(
            "SetCameraDataManager::RequestFileLoad() %s File not exist, Camera Set Data is empty.\n",
            m_path);
    }
    ParseData(data);
    if (data) {
        FreeMemory(data);
    }
    m_state = STATE_LOADED;
}

/* Matching workaround: stand-in for a function that the linker stripped from the game (inferred;
 * its body is not the original's). The link keeps this file's copies of the list's size (0x801C81E4
 * and 0x801C8204), in front of RequestFileLoad, and nothing left in the file calls it. The compiler
 * emits such a copy only behind a function that uses it. Revisit when the stripped function is
 * known. */
static size_t SetCameraDataManager_StrippedCount(const SetCameraDataManager *manager) {
    return manager->m_data.size();
}

/* Copies the entries of a file. A file of another version gives a warning and is read all the same,
 * and the size of the file is not checked. Entries from an earlier call are not deleted here: Clear
 * has to come first. */
bool SetCameraDataManager::ParseData(const void *data) {
    m_data.clear();
    if (data) {
        const SetCameraFileHeader *header = static_cast<const SetCameraFileHeader *>(data);
        if (header->version != CURRENT_VERSION) {
            std::printf(
                "WORNING: SetDataVersion is invalid. DataVersion:%d-Release:%d, CurrentVersion:%d-Release:%d\n",
                header->version, header->release, CURRENT_VERSION, CURRENT_RELEASE);
        }
        const SetCameraListHeader *list = reinterpret_cast<const SetCameraListHeader *>(header + 1);
        u32 count = list->count;
        m_data.reserve(count);
        const SetCameraData *entry = reinterpret_cast<const SetCameraData *>(list + 1);
        for (u32 i = 0; i < count; ++i) {
            m_data.push_back(new SetCameraData(*entry));
            ++entry;
        }
    }
    return true;
}

void SetCameraDataManager::Clear() {
    for (std::vector<SetCameraData *>::iterator it = m_data.begin(); it != m_data.end(); it++) {
        delete *it;
    }
    m_data.clear();
    m_state = STATE_EMPTY;
}

} // namespace PJSCamera
