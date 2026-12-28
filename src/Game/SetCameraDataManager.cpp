/* SetCameraDataManager (class and RequestFileLoad method name from the warning string at USA
 * 0x804CF0C0; file name inferred from the class), USA (GUPE8P) 0x801C7E8C-0x801C8470: loads
 * stgXXXX/stgXXXX_cam.dat and parses its versioned array of 0xDC-byte camera entries. Other method,
 * member and helper struct names are inferred. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/SetCameraDataManager.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/ByteOrder.h"
#include "Game/SetCameraData.h"
#include <cstdio>
#include <cstring>

namespace {

/* Header at the start of a stgXXXX_cam.dat file (layout from ParseData at USA 0x801C7FA0). */
struct SetCameraFileHeader {
    /* 0x00 */ u32 version;
    /* 0x04 */ u32 release;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u32 field_0xC;
    /* 0x10 */ u32 field_0x10;
    /* 0x14 */ u32 count;
};
CHECK_SIZEOF(SetCameraFileHeader, 0x18);

} // namespace

SetCameraDataManager::SetCameraDataManager(int stageNumber)
    : m_stageNumber(stageNumber), m_state(0) {
    m_data.clear();
    std::memset(m_path, 0, sizeof(m_path));
    std::sprintf(m_path, "stg%04d/stg%04d_cam.dat", m_stageNumber, m_stageNumber);
}

SetCameraDataManager::~SetCameraDataManager() {
    Clear();
}

void SetCameraDataManager::RequestFileLoad() {
    void *data = 0;
    FileManager *manager = FileManager::Instance();
    if (manager->m_exists(m_path)) {
        u32 size;
        data = FileManager::Instance()->Load(m_path, &size);
        SwapWords(data, size);
    } else {
        std::printf(
            "SetCameraDataManager::RequestFileLoad() %s File not exist, Camera Set Data is empty.\n",
            m_path);
    }
    ParseData(data);
    if (data != 0) {
        FreeMemory(data);
    }
    m_state = 2;
}

/* Matching workaround: stand-in for a function that the linker stripped from the game (inferred;
 * its body is not the original's). The link keeps this file's copies of the list's size (0x801C81E4
 * and 0x801C8204), in front of RequestFileLoad, and nothing left in the file calls it. The compiler
 * emits such a copy only behind a function that uses it. Revisit when the stripped function is
 * known. */
static size_t SetCameraDataManager_StrippedCount(const SetCameraDataManager *manager) {
    return manager->m_data.size();
}

/* Original preconditions: when data is non-null, it must hold a full 0x18-byte SetCameraFileHeader
 * followed by header->count complete 0xDC-byte UnkSetCameraData_801C7D58 entries (the version
 * check warns on mismatch and still parses, and no buffer size is passed). Callers must also
 * ensure m_data is empty or cleared via Clear() before re-parsing, because the initial
 * m_data.clear() drops stored pointers without deleting their pointees. Native behavior is
 * preserved. */
bool SetCameraDataManager::ParseData(const void *data) {
    m_data.clear();
    if (data != 0) {
        const SetCameraFileHeader *header = static_cast<const SetCameraFileHeader *>(data);
        if (header->version != 3) {
            std::printf(
                "WORNING: SetDataVersion is invalid. DataVersion:%d-Release:%d, CurrentVersion:%d-Release:%d\n",
                header->version, header->release, 3, 20041107);
        }
        u32 count = header->count;
        m_data.reserve(count);
        const UnkSetCameraData_801C7D58 *entry =
            reinterpret_cast<const UnkSetCameraData_801C7D58 *>(header + 1);
        for (u32 i = 0; i < count; ++i) {
            m_data.push_back(new UnkSetCameraData_801C7D58(*entry));
            ++entry;
        }
    }
    return true;
}

void SetCameraDataManager::Clear() {
    for (std::vector<UnkSetCameraData_801C7D58 *>::iterator it = m_data.begin(); it != m_data.end();
         ++it) {
        delete *it;
    }
    m_data.clear();
    m_state = 0;
}
