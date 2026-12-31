/* The centers of the event scenes' cuts: PjsEventCenter (USA (GUPE8P) 0x80328F30..0x80329524). File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Event/PjsEventCenter.h"
#include <cstring>
#include "Game/Gadget/Common/DebugMissionClearCollision.h"
#include "Game/System/FileName.h"
#include "Game/System/TOneFile.h"
#include "Game/System/AllocateMemory.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Common/TGameDefaultParam.h"
#include "Game/Event/TPjsEventActionData.h"
#include "Game/Event/PjsEventScript.h"

const char g_cenExtension[] = ".CEN";

PjsEventCenter::PjsEventCenter() {
    m_loadState = LOAD_STATE_NONE;
    m_keyCount = 0;
}

PjsEventCenter::~PjsEventCenter() {}

bool PjsEventCenter::Load(TOneFile *archive, int index) {
    if (nFileName::CheckFileExt(archive->GetEntry(index)->name, g_cenExtension)) {
        strcpy(m_fileName, archive->GetEntry(index)->name);
        archive->OneFileLoadData(index, OnLoaded, this);
        m_loadState = LOAD_STATE_LOADING;
        return true;
    }
    return false;
}

bool PjsEventCenter::Update(float frame) {
    bool found = false;
    int previousCut = TPjsEventActionData::s_cut;

    if (m_keyCount == 0) {
        memset(&TPjsEventActionData::s_cutCenter, 0, sizeof(TPjsEventActionData::s_cutCenter));
        found = true;
        TPjsEventActionData::s_cut = 0;
    } else {
        for (TPjsEventActionData::s_cut = 0; TPjsEventActionData::s_cut < m_keyCount - 1;
             TPjsEventActionData::s_cut++) {
            if (frame >= m_keys[TPjsEventActionData::s_cut].frame &&
                frame < m_keys[TPjsEventActionData::s_cut + 1].frame) {
                found = true;
                break;
            }
        }
        if (!found) {
            TPjsEventActionData::s_cut = previousCut;
            return false;
        }
        TPjsEventActionData::s_cutCenter = m_keys[TPjsEventActionData::s_cut].position;
    }

    PjsEventScriptData *script = PjsEventScriptSingleton::Instance()->m_script;
    switch (TPjsEventActionData::s_eventId) {
    case 950:
    case 970:
    case 972:
    case 974:
    case 976:
    case 978:
        TPjsEventActionData::s_basePosition =
            TGameDefaultParam::Instance()->m_stages[g_gameState.currentStage.stage].start2PPosition;
        break;
    default:
        if (StageActionManager::Instance()->m_actionId == StageAction::Goal ||
            StageActionManager::Instance()->m_actionId == StageAction::Result2P) {
            if (g_gameState.sequence.isHardMode) {
                TPjsEventActionData::s_basePosition = TGameDefaultParam::Instance()
                                                          ->m_stages[g_gameState.currentStage.stage]
                                                          .hardGoalEventPosition;
            } else if (g_gameState.currentStage.isTwoPlayer) {
                TPjsEventActionData::s_basePosition = TGameDefaultParam::Instance()
                                                          ->m_stages[g_gameState.currentStage.stage]
                                                          .missions[Mission::Type::Normal]
                                                          .goalEventPosition;
            } else {
                Mission::Type::Id point = g_gameState.currentStage.isBoss
                                              ? Mission::Type::Normal
                                              : g_gameState.currentStage.clearedMission;
                TPjsEventActionData::s_basePosition = TGameDefaultParam::Instance()
                                                          ->m_stages[g_gameState.currentStage.stage]
                                                          .missions[point]
                                                          .goalEventPosition;
            }
        } else if (script) {
            if (TPjsEventActionData::s_sceneId < 0) {
                TPjsEventActionData::s_basePosition = script->positions[0];
            } else {
                TPjsEventActionData::s_basePosition =
                    script->positions[TPjsEventActionData::s_sceneId];
            }
        }
        break;
    }

    TPjsEventActionData::s_totalCenter.x =
        TPjsEventActionData::s_basePosition.x + TPjsEventActionData::s_cutCenter.x;
    TPjsEventActionData::s_totalCenter.y =
        TPjsEventActionData::s_basePosition.y + TPjsEventActionData::s_cutCenter.y;
    TPjsEventActionData::s_totalCenter.z =
        TPjsEventActionData::s_basePosition.z + TPjsEventActionData::s_cutCenter.z;
    return found;
}

void PjsEventCenter::OnLoaded(void *data, void *user) {
    PjsEventCenter *center = static_cast<PjsEventCenter *>(user);
    const char *text;
    bool negative = false;
    bool hasDigit = false;
    int field = 0;
    int value = 0;

    center->m_keyCount = 0;
    for (text = static_cast<const char *>(data); *text != 'E'; text++) {
        char c = *text;
        if (c == '-') {
            negative = true;
        } else if (c >= '0' && c <= '9') {
            hasDigit = true;
            value = value * 10 + c - '0';
        } else if (hasDigit) {
            /* Any other character ends a number. */
            if (negative) {
                value *= -1;
            }
            switch (field) {
            case 0:
                center->m_keys[center->m_keyCount].frame = value;
                field++;
                break;
            case 1:
                center->m_keys[center->m_keyCount].position.x = value;
                field++;
                break;
            case 2:
                center->m_keys[center->m_keyCount].position.y = value;
                field++;
                break;
            case 3:
                center->m_keys[center->m_keyCount].position.z = value;
                field = 0;
                center->m_keyCount++;
                break;
            }
            negative = false;
            value = 0;
            hasDigit = false;
        }
    }

    FreeMemory(data);
    center->m_loadState = LOAD_STATE_LOADED;
}
