/* SetCameraDataManager (class and RequestFileLoad method name from the warning string at USA
 * 0x804CF0C0; file name inferred from the class): loads stgXXXX/stgXXXX_cam.dat, parses its
 * versioned array of 0xDC-byte camera entries, and provides the trigger-probe builder fn_801C8470.
 * Other method, member and helper struct names are inferred. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/SetCameraDataManager.h"
#include "Game/CharInfo.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkWorld_80021B08.h"
#include <cstdio>
#include <cstring>

using SonicteamUSA::System::CharaColli::CharaColliBase;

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

UnkCameraShape_801C886C::~UnkCameraShape_801C886C() {}

/* Builds a CharaColliBase probe for shape->m_type (0..4). Cases 0, 1 and 4 take the address of
 * shape->GetPos() directly because UnkWorld_80021B08.h currently declares fn_800C7EA8 and
 * fn_800C7D04 with const Fn8040Vector3 * for existing callers, whereas this unit passes the
 * rvalue temporary directly (as const Fn8040Vector3 &). */
boost::shared_ptr<CharaColliBase> fn_801C8470(const UnkCameraShape_801C886C *shape) {
    int type = shape->m_type;
    boost::shared_ptr<CharaColliBase> probe;
    switch (type) {
    case 0:
        probe = fn_800C7EA8(fn_80021B08(), &shape->GetPos(), 0, 0xE, 0, lbl_805EE698, &lbl_805E07A0,
                            shape->m_size.v[0]);
        break;
    case 1:
        probe = fn_800C7D04(
            fn_80021B08(), &shape->GetPos(),
            Fn8040Vector3(shape->m_size.v[0], shape->m_size.v[1], shape->m_size.v[2]),
            shape->GetRot(), 1, 0, 0xE, 0, lbl_805EE698, lbl_805E07A0, &lbl_805E07B8, 0);
        break;
    case 3:
        probe =
            fn_800C7B4C(fn_80021B08(), shape->GetPos(), shape->GetRot(), 1, 0, 0xE, 0, lbl_805EE698,
                        &lbl_805E07A0, &lbl_805E07B8, 0, shape->m_size.v[1], shape->m_size.v[0]);
        break;
    case 2:
        probe =
            fn_800C799C(fn_80021B08(), shape->GetPos(), shape->GetRot(), 1, 0, 0xE, 0, lbl_805EE698,
                        &lbl_805E07A0, &lbl_805E07B8, 0, shape->m_size.v[1], shape->m_size.v[0]);
        break;
    case 4:
        probe = fn_800C7D04(fn_80021B08(), &shape->GetPos(),
                            Fn8040Vector3(shape->m_size.v[0], shape->m_size.v[1], 0.0f),
                            shape->GetRot(), 1, 0, 0xE, 0, lbl_805EE698, lbl_805E07A0,
                            &lbl_805E07B8, 0);
        break;
    }
    return probe;
}

SetCameraDataManager::SetCameraDataManager(int stageId) : m_stageId(stageId), m_state(0) {
    m_data.clear();
    std::memset(m_path, 0, sizeof(m_path));
    std::sprintf(m_path, "stg%04d/stg%04d_cam.dat", m_stageId, m_stageId);
}

SetCameraDataManager::~SetCameraDataManager() {
    Clear();
}

void SetCameraDataManager::RequestFileLoad() {
    void *data = 0;
    UnkFileManager_800371D8 *manager = fn_800371D8();
    if (manager->field_0x4(m_path)) {
        u32 size;
        data = fn_8004509C(fn_800371D8(), m_path, &size);
        fn_80043D0C(data, size);
    } else {
        std::printf(
            "SetCameraDataManager::RequestFileLoad() %s File not exist, Camera Set Data is empty.\n",
            m_path);
    }
    ParseData(data);
    if (data != 0) {
        fn_80049B34(data);
    }
    m_state = 2;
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

/* Out-of-line copy of the flags' copy constructor (USA 0x801C7E80); this unit's .text covers it. */
UnkBitFlags_80014E04::UnkBitFlags_80014E04(const UnkBitFlags_80014E04 &other)
    : m_bits(other.m_bits) {}

UnkSetCameraData_801C7D58::~UnkSetCameraData_801C7D58() {}
