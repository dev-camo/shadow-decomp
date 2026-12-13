/* The fog file loader. Class and file names are unknown. The file boundary is inferred
 * from the separate 1.0f literals and the alignment of the cached pointer and guard. */
#include "Game/TFogSet.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_80043C58.h"
#include <cstdio>

UnkFogData_8016A4C8 *UnkFogData_8016A4C8::s_instance;

UnkFogData_8016A4C8::UnkFogData_8016A4C8() {
    m_state = 0;
}

static void fn_8016A108(UnkFileRequest_80045044 *request);

bool UnkFogData_8016A4C8::Load() {
    if (m_state == 1) {
        return false;
    }

    field_0x8 = 0;
    m_state = 0;
    if (m_data != 0) {
        fn_80049B34(m_data);
        m_data = 0;
    }
    FormatPath();

    UnkFileRequest_80045044 request;
    request.path = m_path;
    request.data = 0;
    request.field_0x8 = 0;
    request.userData = this;
    request.callback = fn_8016A108;
    //! @bug The queue reads the unset sixth word (USA (GUPE8P) 0x800455A0).
    /* Matching workaround: setting that word adds a store to Load. Initialise it only in
     * portable builds. Revisit if an earlier writer is found. */
#ifndef SHADOW_MATCHING
    request.field_0x14 = 0;
#endif
    if (fn_80045044(fn_800371D8(), &request, 1)) {
        m_state = 1;
    } else {
        m_state = 0;
    }
    return m_state == 1;
}

void UnkFogData_8016A4C8::Unload() {
    m_state = 0;
    if (m_data != 0) {
        fn_80049B34(m_data);
        m_data = 0;
    }
}

void UnkFogData_8016A4C8::FormatPath() {
    const int stage = static_cast<int>(lbl_8057D6A0.field_0xA8.field_0x0);
    sprintf(m_path, "stg%04d/stg%04d.fog", stage, stage);
}

/* The load callback: sets m_state to 2, stores the file's data, reverses the byte order of the
 * records' words and replaces each field_0x20 below 1.0f with the record's
 * field_0x14. */
static void fn_8016A108(UnkFileRequest_80045044 *request) {
    UnkFogData_8016A4C8 *fogData = static_cast<UnkFogData_8016A4C8 *>(request->userData);

    fogData->m_state = 2;
    fogData->m_data = static_cast<UnkFogRecord_8016A108 *>(request->data);
    for (int i = 0; i < kFogRecordCount; i++) {
        fn_80043D0C(fogData->m_data[i].field_0x0, sizeof(fogData->m_data[i].field_0x0));
        fn_80043D0C(&fogData->m_data[i].field_0x10, 4);
        fn_80043D0C(&fogData->m_data[i].field_0x14, 4);
        fn_80043D0C(&fogData->m_data[i].field_0x18, 4);
        fn_80043D0C(&fogData->m_data[i].field_0x1C, 4);
        fn_80043D0C(&fogData->m_data[i].field_0x20, 4);
    }
    for (int i = 0; i < kFogRecordCount; i++) {
        if (fogData->m_data[i].field_0x20 < 1.0f) {
            fogData->m_data[i].field_0x20 = fogData->m_data[i].field_0x14;
        }
    }
}
