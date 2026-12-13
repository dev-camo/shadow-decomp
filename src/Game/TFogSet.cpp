/* TFogSet blends the active fog records for the stage. File name inferred
 * from the class name in RTTI. */
#include "Game/TFogSet.h"
#include "Game/Singleton.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/TBlockManage.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_8003A840.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <cstring>

using Sonicteam::System::CreateStatic;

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

void TFogSet::Update(float) {
    if (fn_8016A4C8()->m_state != 2) {
        return;
    }
    if (fn_8016A4C8()->field_0x8 != 0) {
        return;
    }

    u8 active[kFogRecordCount];
    fn_8016A3A4(active);

    int fogCount = 0;
    int count = 0;
    float nearPlane = fn_8000DCC0()->field_0x0->nearPlane;
    float farPlane = fn_8000DCC0()->field_0x0->farPlane;
    float fogPlane = fn_8000DCC0()->field_0x0->fogPlane;
    /* Matching workaround: MWCC passes the four bytes as a native word. Explicit packing
     * and unpacking avoid aliasing in portable builds. On their own these operations shorten
     * Update by 16 bytes. Revisit if one typed form reproduces both word accesses. */
    RwRGBA color;
#ifdef SHADOW_MATCHING
    RwRenderStateGet(rwRENDERSTATEFOGCOLOR, &color);
#else
    /* The driver returns a word. Read its bytes in GameCube order on every host. */
    RwUInt32 packed;
    RwRenderStateGet(rwRENDERSTATEFOGCOLOR, &packed);
    color.red = packed >> 24;
    color.green = (packed >> 16) & 0xFF;
    color.blue = (packed >> 8) & 0xFF;
    color.alpha = packed & 0xFF;
#endif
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
    for (int i = 0; i < kFogRecordCount; i++) {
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
         * and blue (blue always 0), as in the original. See the workaround at RwRenderStateGet
         * above for the native word access. */
#ifdef SHADOW_MATCHING
        RwUInt32 encoded = *reinterpret_cast<const RwUInt32 *>(&fogColor);
#else
        RwUInt32 encoded = (RwUInt32(fogColor.red) << 24) | (RwUInt32(fogColor.green) << 16) |
                           (RwUInt32(fogColor.blue) << 8) | fogColor.alpha;
#endif
        RwRenderStateSet(rwRENDERSTATEFOGCOLOR, reinterpret_cast<void *>(std::uintptr_t(encoded)));
        RwRenderStateSet(rwRENDERSTATEFOGTYPE,
                         reinterpret_cast<void *>(std::uintptr_t(rwFOGTYPELINEAR)));
        UnkManager_8003A840 *manager = fn_8003A840();
        manager->field_0x1809 = 1;
        //! @bug Update and fn_8016A35C both copy the incoming low byte of r31.
        /* Matching workaround: the original never sets field_0x3. Clear it in portable
         * builds at both stores. Revisit if the original colour type is recovered. */
        UnkColor_8057D6A0 globalColor;
        globalColor.blue = fogColor.blue;
        globalColor.green = fogColor.green;
        globalColor.red = fogColor.red;
#ifndef SHADOW_MATCHING
        globalColor.field_0x3 = 0;
#endif
        lbl_8057D6A0.field_0x0 = globalColor;
    } else {
        UnkManager_8003A840 *manager = fn_8003A840();
        manager->field_0x1809 = 0;
    }
}

/* The loader defines the cached pointer. The inlined Create call here supplies the object
 * and guard. In USA (GUPE8P) the pointer starts at 0x805EF250 and the guard at 0x805EF258. */
UnkFogData_8016A4C8 *fn_8016A4C8() {
    if (UnkFogData_8016A4C8::s_instance == 0) {
        UnkFogData_8016A4C8::s_instance = CreateStatic<UnkFogData_8016A4C8>::Create();
    }

    return UnkFogData_8016A4C8::s_instance;
}

void TFogSet::fn_8016A3A4(u8 *active) {
    TBlockManage *object = lbl_8051CE88[field_0x28];
    if (object == 0) {
        //! @bug The original returns without filling the buffer that Update reads.
        /* Matching workaround: the original branches straight to the epilogue. Treat all
         * records as inactive in portable builds. Revisit if the caller initialises active. */
#ifndef SHADOW_MATCHING
        memset(active, 0, kFogRecordCount);
#endif
        return;
    }

    //! @bug The original clears four words but can write six. Only the first four are tested.
    /* Matching workaround: the original passes 16 to memset and uses two more stack words
     * for indices 0x80 to 0xA7. Allow all 168 indices in portable builds. Revisit if the
     * original mask declaration is found. */
#ifdef SHADOW_MATCHING
    u32 mask[4];
#else
    u32 mask[(0xA8 + 31) / 32];
#endif
    memset(mask, 0, sizeof(mask));
    for (int i = 0; i < 0xA8; i++) {
        if (object->fn_8003AA30(i, 1)) {
            mask[i / 32] |= 1u << (i % 32);
        }
    }

    int word;
    int record;
    memset(active, 0, kFogRecordCount);
    for (record = 0; record < kFogRecordCount; record++) {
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
    //! @bug As in Update, the original leaves the fourth byte unset.
    UnkColor_8057D6A0 globalColor;
    globalColor.blue = 0;
    globalColor.green = 0;
    globalColor.red = 0;
#ifndef SHADOW_MATCHING
    globalColor.field_0x3 = 0;
#endif
    lbl_8057D6A0.field_0x0 = globalColor;
}
