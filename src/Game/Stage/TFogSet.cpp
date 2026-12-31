/* TFogSet, which applies the stage's fog records to the camera. The file name is inferred from the
 * class name in RTTI. */
#include "Game/Stage/TFogSet.h"
#include "Game/Stage/FogData.h"
#include "Game/GameState/GameState.h"
#include "Game/System/TBlockManage.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/System/LandManager.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <cstring>

using SonicteamUSA::System::Camera::CameraScreenManager;

const char *TFogSet::s_name = "TFogSet";

TFogSet::TFogSet(Task *parent, int blockManageIndex) : Task(parent), m_isFirstUpdate(true) {
    m_name = s_name;
    FogData::Instance()->Load();
    m_blockManageIndex = blockManageIndex;
    CameraScreenManager::Instance()->SetNearPlane(1.0f);
    CameraScreenManager::Instance()->SetFarPlane(30000.0f);
    LandManager *manager = LandManager::Instance();
    manager->m_fogEnabled = false;
}

TFogSet::~TFogSet() {
    FogData::Instance()->Unload();
    ClearFog();
}

void TFogSet::Update(float) {
    if (FogData::Instance()->m_state != FogData::STATE_LOADED) {
        return;
    }
    if (FogData::Instance()->m_isSuspended) {
        return;
    }

    u8 active[FogData::RECORD_MAX];
    GetActiveRecords(active);

    int fogCount = 0;
    int count = 0;
    float nearPlane = CameraScreenManager::Instance()->m_camera->nearPlane;
    float farPlane = CameraScreenManager::Instance()->m_camera->farPlane;
    float fogPlane = CameraScreenManager::Instance()->m_camera->fogPlane;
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
    if (m_isFirstUpdate) {
        nearPlane = 1.0f;
        farPlane = 30000.0f;
        fogPlane = 1.0f;
        m_isFirstUpdate = false;
    }

    float nearSum = nearPlane;
    float farSum = farPlane;
    float fogSum = fogPlane;
    int red = color.red;
    int green = color.green;
    int blue = color.blue;
    for (int i = 0; i < FogData::RECORD_MAX; i++) {
        if (active[i]) {
            FogRecord *record = &FogData::Instance()->m_data[i];
            nearSum += record->nearPlane;
            farSum += record->farPlane;
            /* Of the 936 records in the 39 fog files on the disc, the same in the three regions,
             * 900 have no fog and 36 have linear fog. 15 of those without fog apply to some block
             * and only set the planes. The original compares the type with 1 and then branches on
             * >= and unconditionally to the same target (USA (GUPE8P) 0x8016A644-0x8016A650), which
             * is the code of a switch over both types. */
            switch (record->fogType) {
            case rwFOGTYPELINEAR:
                fogCount++;
                fogSum += record->fogPlane;
                red += record->red;
                green += record->green;
                blue += record->blue;
                break;
            case rwFOGTYPENAFOGTYPE:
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
        CameraScreenManager::Instance()->SetNearPlane(nearPlane);
        CameraScreenManager::Instance()->SetFarPlane(farPlane);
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
        RwCameraSetFogDistance(CameraScreenManager::Instance()->m_camera, fogPlane);
        /* The render state takes the colour's four bytes as one word. The GameCube driver's fog
         * colour setter (rw/driver/gcn/dlrendst.c) reads that word as alpha, red, green and blue
         * from the top byte down, so these red, green, blue and alpha bytes reach it as alpha, red,
         * green and blue (blue always 0), as in the original. See the workaround at
         * RwRenderStateGet above for the native word access. */
#ifdef SHADOW_MATCHING
        RwUInt32 encoded = *reinterpret_cast<const RwUInt32 *>(&fogColor);
#else
        RwUInt32 encoded = (RwUInt32(fogColor.red) << 24) | (RwUInt32(fogColor.green) << 16) |
                           (RwUInt32(fogColor.blue) << 8) | fogColor.alpha;
#endif
        RwRenderStateSet(rwRENDERSTATEFOGCOLOR, reinterpret_cast<void *>(std::uintptr_t(encoded)));
        RwRenderStateSet(rwRENDERSTATEFOGTYPE,
                         reinterpret_cast<void *>(std::uintptr_t(rwFOGTYPELINEAR)));
        LandManager *manager = LandManager::Instance();
        manager->m_fogEnabled = true;
        //! @bug Update and ClearFog both copy the incoming low byte of r31.
        /* Matching workaround: the original never sets alpha. Clear it in portable builds at both
         * stores. Revisit if the original colour type is recovered. */
        BackgroundColor globalColor;
        globalColor.blue = fogColor.blue;
        globalColor.green = fogColor.green;
        globalColor.red = fogColor.red;
#ifndef SHADOW_MATCHING
        globalColor.alpha = 0;
#endif
        g_gameState.backgroundColor = globalColor;
    } else {
        LandManager *manager = LandManager::Instance();
        manager->m_fogEnabled = false;
    }
}

void TFogSet::GetActiveRecords(u8 *active) {
    TBlockManage *blockManager = TBlockManage::s_instances[m_blockManageIndex];
    if (!blockManager) {
        //! @bug The original returns without filling the buffer that Update reads.
        /* Matching workaround: the original branches straight to the epilogue. Treat all
         * records as inactive in portable builds. Revisit if the caller initialises active. */
#ifndef SHADOW_MATCHING
        memset(active, 0, FogData::RECORD_MAX);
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
    u32 mask[(TBlockManage::BLOCK_MAX + 31) / 32];
#endif
    memset(mask, 0, sizeof(mask));
    for (int i = 0; i < TBlockManage::BLOCK_MAX; i++) {
        if (blockManager->IsInside(i, TBlockManage::INSIDE_CURRENT_ROW)) {
            mask[i / 32] |= 1u << (i % 32);
        }
    }

    int word;
    int record;
    memset(active, 0, FogData::RECORD_MAX);
    for (record = 0; record < FogData::RECORD_MAX; record++) {
        for (word = 0; word < 4; word++) {
            if (mask[word] & FogData::Instance()->m_data[record].blockMask[word]) {
                active[record] = 1;
                break;
            }
        }
    }
}

void TFogSet::ClearFog() {
    LandManager *manager = LandManager::Instance();
    manager->m_fogEnabled = false;
    //! @bug As in Update, the original leaves the fourth byte unset.
    BackgroundColor globalColor;
    globalColor.blue = 0;
    globalColor.green = 0;
    globalColor.red = 0;
#ifndef SHADOW_MATCHING
    globalColor.alpha = 0;
#endif
    g_gameState.backgroundColor = globalColor;
}
