/* The reader of an event's .CEN file: a list of timed positions that offsets the event's base
 * position (behaviour in the header). The original file and class names are unknown: the file
 * name is inferred from the extension and from TPjsEventActionScene, the RTTI name of the task
 * that holds the reader (evidence in the header). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/PjsEventCen.h"
#include <cstring>
#include "Game/DebugMissionClearCollision.h"
#include "Game/FileName.h"
#include "Game/TOneFile.h"
#include "Game/AllocateMemory.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80074470.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TPjsEventActionData.h"
#include "Game/UnkManager_80170D8C.h"

const char kCenExtension[] = ".CEN";

UnkCenFile_80329514::UnkCenFile_80329514() {
    m_state = 0;
    m_keyCount = 0;
}

UnkCenFile_80329514::~UnkCenFile_80329514() {}

bool UnkCenFile_80329514::Load(TOneFile *archive, int index) {
    if (nFileName::CheckFileExt(archive->GetEntry(index)->name, kCenExtension)) {
        strcpy(m_name, archive->GetEntry(index)->name);
        archive->OneFileLoadData(index, Parse, this);
        m_state = 1;
        return true;
    }
    return false;
}

bool UnkCenFile_80329514::Update(float time) {
    bool found = false;
    int previous = TPjsEventActionData::s_keyIndex;

    if (m_keyCount == 0) {
        memset(&TPjsEventActionData::s_keyPosition, 0, sizeof(TPjsEventActionData::s_keyPosition));
        found = true;
        TPjsEventActionData::s_keyIndex = 0;
    } else {
        for (TPjsEventActionData::s_keyIndex = 0; TPjsEventActionData::s_keyIndex < m_keyCount - 1;
             TPjsEventActionData::s_keyIndex++) {
            if (time >= m_keys[TPjsEventActionData::s_keyIndex].time &&
                time < m_keys[TPjsEventActionData::s_keyIndex + 1].time) {
                found = true;
                break;
            }
        }
        if (!found) {
            TPjsEventActionData::s_keyIndex = previous;
            return false;
        }
        TPjsEventActionData::s_keyPosition = m_keys[TPjsEventActionData::s_keyIndex].position;
    }

    UnkPoints_80170D8C *points = UnkManagerSingleton_80170D8C::Instance()->field_0x8;
    switch (TPjsEventActionData::s_eventId) {
    case 950:
    case 970:
    case 972:
    case 974:
    case 976:
    case 978:
        TPjsEventActionData::s_basePosition = TGameDefaultParam::Instance()
                                                  ->field_0x10[g_gameState.currentStage.stageIndex]
                                                  .field_0xB4;
        break;
    default:
        if (UnkManager_80074470::Instance()->field_0x8 == StageAction::Goal ||
            UnkManager_80074470::Instance()->field_0x8 == StageAction::Result2P) {
            if (g_gameState.sequence.isHardMode) {
                TPjsEventActionData::s_basePosition =
                    TGameDefaultParam::Instance()
                        ->field_0x10[g_gameState.currentStage.stageIndex]
                        .field_0xA8;
            } else if (g_gameState.currentStage.isTwoPlayer) {
                TPjsEventActionData::s_basePosition =
                    TGameDefaultParam::Instance()
                        ->field_0x10[g_gameState.currentStage.stageIndex]
                        .field_0x50[MISSION_NORMAL]
                        .position;
            } else {
                MissionType point = g_gameState.currentStage.isBoss
                                        ? MISSION_NORMAL
                                        : g_gameState.currentStage.clearedMission;
                TPjsEventActionData::s_basePosition =
                    TGameDefaultParam::Instance()
                        ->field_0x10[g_gameState.currentStage.stageIndex]
                        .field_0x50[point]
                        .position;
            }
        } else if (points != NULL) {
            if (TPjsEventActionData::s_sceneId < 0) {
                TPjsEventActionData::s_basePosition = points->field_0x8[0];
            } else {
                TPjsEventActionData::s_basePosition =
                    points->field_0x8[TPjsEventActionData::s_sceneId];
            }
        }
        /* Otherwise TPjsEventActionData::s_basePosition keeps its value. */
        break;
    }

    TPjsEventActionData::s_position.x =
        TPjsEventActionData::s_basePosition.x + TPjsEventActionData::s_keyPosition.x;
    TPjsEventActionData::s_position.y =
        TPjsEventActionData::s_basePosition.y + TPjsEventActionData::s_keyPosition.y;
    TPjsEventActionData::s_position.z =
        TPjsEventActionData::s_basePosition.z + TPjsEventActionData::s_keyPosition.z;
    return found;
}

void UnkCenFile_80329514::Parse(void *data, void *user) {
    UnkCenFile_80329514 *file = static_cast<UnkCenFile_80329514 *>(user);
    const char *text;
    bool negative = false;
    bool hasDigit = false;
    int field = 0;
    int value = 0;

    file->m_keyCount = 0;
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
                file->m_keys[file->m_keyCount].time = value;
                field++;
                break;
            case 1:
                file->m_keys[file->m_keyCount].position.x = value;
                field++;
                break;
            case 2:
                file->m_keys[file->m_keyCount].position.y = value;
                field++;
                break;
            case 3:
                file->m_keys[file->m_keyCount].position.z = value;
                field = 0;
                file->m_keyCount++;
                break;
            }
            negative = false;
            value = 0;
            hasDigit = false;
        }
    }

    FreeMemory(data);
    file->m_state = 2;
}
