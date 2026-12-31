/* FogData, the loader of the stage's fog file. The file name is inferred from the class, whose name
 * is inferred too. The file ends before TFogSet's functions: each of the two files has a 1.0f
 * literal of its own, and the cached pointer and the guard start at an eight-byte boundary. */
#include "Game/Stage/FogData.h"
#include "Game/System/AllocateMemory.h"
#include "Game/System/FileManager.h"
#include "Game/GameState/GameState.h"
#include "Game/System/ByteOrder.h"
#include <cstdio>

FogData::FogData() {
    m_state = STATE_NONE;
}

static void FogDataCallback(FileRequest *request);

bool FogData::Load() {
    if (m_state == STATE_LOADING) {
        return false;
    }

    m_isSuspended = false;
    Unload();
    FormatPath();

    FileRequest request;
    request.path = m_path;
    request.data = 0;
    request.size = 0;
    request.userData = this;
    request.callback = FogDataCallback;
    //! @bug The queue reads the unset sixth word (USA (GUPE8P) 0x800455A0).
    /* Matching workaround: setting that word adds a store to Load. Initialise it only in portable
     * builds. Revisit if an earlier writer is found. */
#ifndef SHADOW_MATCHING
    request.field_0x14 = 0;
#endif
    if (FileManager::Instance()->LoadAsync(&request, READ_PRIORITY_NORMAL)) {
        m_state = STATE_LOADING;
    } else {
        m_state = STATE_NONE;
    }
    return m_state == STATE_LOADING;
}

void FogData::Unload() {
    m_state = STATE_NONE;
    if (m_data) {
        FreeMemory(m_data);
        m_data = 0;
    }
}

void FogData::FormatPath() {
    sprintf(m_path, "stg%04d/stg%04d.fog", g_gameState.currentStage.GetStageNumber(),
            g_gameState.currentStage.GetStageNumber());
}

/* The callback of the request for the fog file (name inferred): keeps the file's data, swaps the
 * words of the records to the CPU's byte order and makes the fog complete at the far plane where
 * the file has a fogFarPlane below 1. */
static void FogDataCallback(FileRequest *request) {
    FogData *fogData = static_cast<FogData *>(request->userData);

    fogData->m_state = FogData::STATE_LOADED;
    fogData->m_data = static_cast<FogRecord *>(request->data);
    for (int i = 0; i < FogData::RECORD_MAX; i++) {
        SwapWords(fogData->m_data[i].blockMask, sizeof(fogData->m_data[i].blockMask));
        SwapWords(&fogData->m_data[i].nearPlane, 4);
        SwapWords(&fogData->m_data[i].farPlane, 4);
        SwapWords(&fogData->m_data[i].fogType, 4);
        SwapWords(&fogData->m_data[i].fogPlane, 4);
        SwapWords(&fogData->m_data[i].fogFarPlane, 4);
    }
    for (int i = 0; i < FogData::RECORD_MAX; i++) {
        if (fogData->m_data[i].fogFarPlane < 1.0f) {
            fogData->m_data[i].fogFarPlane = fogData->m_data[i].farPlane;
        }
    }
}
