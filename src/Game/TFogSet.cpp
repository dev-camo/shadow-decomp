/* Game/TFogSet.cpp: TFogSet (class name from RTTI) and the fog file it reads. The file name is
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/TFogSet.h"
#include "Game/Singleton.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_8003A52C.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_8003A840.h"
#include "rw/rwcore.h"
#include <cstdio>
#include <cstring>

using Sonicteam::System::CreateStatic;

/* The number of records in a fog file. */
#define FOG_RECORD_COUNT 24

/* The loader replaces a record's field_0x20 with its field_0x14 when field_0x20 is below the
 * first float; nothing reads the second (name inferred). The original's 8-byte object
 * {1.0f, 0.0f} comes first in the file's .sdata2 and the loader reads it from there, apart from
 * the pooled 1.0f literal at 0x805F4BA0, so it is a distinct const object. */
static const float s_field0x20Min[2] = {1.0f, 0.0f};

const char *TFogSet::s_name = "TFogSet";

TFogSet::TFogSet(Task *parent, int index) : Task(parent), field_0x2C(true) {
    m_name = s_name;
    fn_8016A4C8()->Load();
    field_0x28 = index;
    fn_80485550(fn_8000DCC0()->field_0x0, 1.0f);
    fn_8048560C(fn_8000DCC0()->field_0x0, 30000.0f);
    UnkManager_8003A840 *manager = fn_8003A840();
    manager->field_0x1809 = 0;
}

TFogSet::~TFogSet() {
    fn_8016A4C8()->Unload();
    fn_8016A35C();
}

void TFogSet::Update(float dt) {
    if (fn_8016A4C8()->m_state != 2) {
        return;
    }
    if (fn_8016A4C8()->field_0x8 != 0) {
        return;
    }

    u8 active[FOG_RECORD_COUNT];
    fn_8016A3A4(active);

    int fogCount = 0;
    int count = 0;
    float nearPlane = fn_8000DCC0()->field_0x0->nearPlane;
    float farPlane = fn_8000DCC0()->field_0x0->farPlane;
    float fogPlane = fn_8000DCC0()->field_0x0->fogPlane;
    RwRGBA color;
    RwRenderStateGet(rwRENDERSTATEFOGCOLOR, &color);
    if (field_0x2C) {
        nearPlane = 1.0f;
        farPlane = 30000.0f;
        fogPlane = 1.0f;
        field_0x2C = false;
    }

    float nearSum = nearPlane;
    float farSum = farPlane;
    float fogSum = fogPlane;
    int red = color.red;
    int green = color.green;
    int blue = color.blue;
    for (int i = 0; i < FOG_RECORD_COUNT; i++) {
        if (active[i]) {
            UnkFogRecord_8016A108 *record = &fn_8016A4C8()->m_data[i];
            nearSum += record->field_0x10;
            farSum += record->field_0x14;
            /* Type 1 records also contribute to the fog distance and colour. Every fog file on the
             * disc has records of type 0: of the 936 records in the 39 files, the same in the three
             * regions, 900 are type 0 (15 of them with selection bits set, most of the rest all
             * zero) and 36 are type 1. The original compares the type with 1 and then branches on
             * >= and unconditionally to the same target (0x8016A644-0x8016A650), the code of a
             * switch over 0 and 1. */
            switch (record->field_0x18) {
            case 0:
                break;
            case 1:
                fogCount++;
                fogSum += record->field_0x1C;
                red += record->red;
                green += record->green;
                blue += record->blue;
                break;
            }
            count++;
        }
    }

    if (count != 0) {
        nearSum /= count + 1;
        farSum /= count + 1;
        nearPlane = 0.98f * nearPlane + 0.02f * nearSum;
        farPlane = 0.98f * farPlane + 0.02f * farSum;
        if (nearPlane < 1.0f) {
            nearPlane = 1.0f;
        }
        fn_80485550(fn_8000DCC0()->field_0x0, nearPlane);
        fn_8048560C(fn_8000DCC0()->field_0x0, farPlane);
    }

    if (fogCount != 0) {
        red /= fogCount + 1;
        green /= fogCount + 1;
        blue /= fogCount + 1;
        fogSum /= fogCount + 1;
        fogPlane = 0.98f * fogPlane + 0.02f * fogSum;
        RwRGBA fogColor;
        fogColor.red = 0.98f * color.red + 0.02f * red;
        fogColor.green = 0.98f * color.green + 0.02f * green;
        fogColor.blue = 0.98f * color.blue + 0.02f * blue;
        fogColor.alpha = 0;
        RwCameraSetFogDistance(fn_8000DCC0()->field_0x0, fogPlane);
        /* The render state takes the colour's four bytes as one word. The GameCube driver's fog
         * colour setter (rw/fn_80497198.c) reads that word as alpha, red, green and blue from the
         * top byte down, so these red, green, blue and alpha bytes reach it as alpha, red, green
         * and blue (blue always 0), as in the original. */
        RwRenderStateSet(rwRENDERSTATEFOGCOLOR, (void *)*(RwUInt32 *)&fogColor);
        RwRenderStateSet(rwRENDERSTATEFOGTYPE, (void *)rwFOGTYPELINEAR);
        UnkManager_8003A840 *manager = fn_8003A840();
        manager->field_0x1809 = 1;
        /* Original bug: field_0x3 of the copy is never set, so the stored byte is undefined (the
         * original stores a register that the function never sets). */
        UnkColor_8057D6A0 globalColor;
        globalColor.blue = fogColor.blue;
        globalColor.green = fogColor.green;
        globalColor.red = fogColor.red;
        lbl_8057D6A0.field_0x0 = globalColor;
    } else {
        UnkManager_8003A840 *manager = fn_8003A840();
        manager->field_0x1809 = 0;
    }
}

/* The pointer (name inferred) comes before the guard of CreateStatic<UnkFogData_8016A4C8>::Create
 * in .sbss (USA (GUPE8P) 0x805EF250, guard at 0x805EF258), so it is not Singleton's static data
 * member, which would come after the guard (Game/Singleton.h). A static pointer of the accessor
 * gives that order; that it is function-local is inferred (a file-scope one gives the same
 * layout). */
UnkFogData_8016A4C8 *fn_8016A4C8() {
    static UnkFogData_8016A4C8 *s_instance;

    if (s_instance == 0) {
        s_instance = CreateStatic<UnkFogData_8016A4C8>::Create();
    }

    return s_instance;
}

void TFogSet::fn_8016A3A4(u8 *active) {
    UnkObject_8003A52C *object = lbl_8051CE88[field_0x28];
    /* Original behaviour: with no object this returns before writing active, and Update then reads
     * its uninitialised buffer. */
    if (object == 0) {
        return;
    }

    /* Original bug: indices 0x80 to 0xA7 set bits past the end of mask, in two words of the stack
     * frame that nothing else uses; only the four words of mask are compared. */
    u32 mask[4];
    memset(mask, 0, sizeof(mask));
    for (int i = 0; i < 0xA8; i++) {
        if (fn_8003AA30(object, i, 1)) {
            mask[i / 32] |= 1 << (i % 32);
        }
    }

    int word;
    int record;
    memset(active, 0, FOG_RECORD_COUNT);
    for (record = 0; record < FOG_RECORD_COUNT; record++) {
        for (word = 0; word < 4; word++) {
            if (mask[word] & fn_8016A4C8()->m_data[record].field_0x0[word]) {
                active[record] = 1;
                break;
            }
        }
    }
}

void TFogSet::fn_8016A35C() {
    UnkManager_8003A840 *manager = fn_8003A840();
    manager->field_0x1809 = 0;
    /* Original bug: as in Update, field_0x3 of the copy is never set. */
    UnkColor_8057D6A0 globalColor;
    globalColor.blue = 0;
    globalColor.green = 0;
    globalColor.red = 0;
    lbl_8057D6A0.field_0x0 = globalColor;
}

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
    /* Original behaviour: request.field_0x14 is left unset, and fn_800454F8 copies it into the
     * queue entry with the other five words. */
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
    sprintf(m_path, "stg%04d/stg%04d.fog", lbl_8057D6A0.field_0xA8.field_0x0,
            lbl_8057D6A0.field_0xA8.field_0x0);
}

/* The load callback: sets m_state to 2, stores the file's data, reverses the byte order of the
 * records' words and replaces each field_0x20 below s_field0x20Min[0] with the record's
 * field_0x14. */
static void fn_8016A108(UnkFileRequest_80045044 *request) {
    UnkFogData_8016A4C8 *fogData = static_cast<UnkFogData_8016A4C8 *>(request->userData);

    fogData->m_state = 2;
    fogData->m_data = static_cast<UnkFogRecord_8016A108 *>(request->data);
    for (int i = 0; i < FOG_RECORD_COUNT; i++) {
        fn_80043D0C(fogData->m_data[i].field_0x0, sizeof(fogData->m_data[i].field_0x0));
        fn_80043D0C(&fogData->m_data[i].field_0x10, 4);
        fn_80043D0C(&fogData->m_data[i].field_0x14, 4);
        fn_80043D0C(&fogData->m_data[i].field_0x18, 4);
        fn_80043D0C(&fogData->m_data[i].field_0x1C, 4);
        fn_80043D0C(&fogData->m_data[i].field_0x20, 4);
    }
    for (int i = 0; i < FOG_RECORD_COUNT; i++) {
        if (fogData->m_data[i].field_0x20 < s_field0x20Min[0]) {
            fogData->m_data[i].field_0x20 = fogData->m_data[i].field_0x14;
        }
    }
}
