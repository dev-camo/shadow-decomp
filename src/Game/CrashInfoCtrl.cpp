/* GadgetBuilder::CrashInfoCtrl (file name inferred from the class name in RTTI). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/CrashInfoCtrl.h"
#include "Game/GadgetData.h"
#include <cstring>

namespace GadgetBuilder {

CrashInfoCtrl::CrashInfoCtrl(GadgetData *gadgetData, int id)
    : m_gadgetData(gadgetData), m_crashInfo(0) {
    if (m_gadgetData != 0) {
        for (int i = 0; i < m_gadgetData->crashInfoCount; i++) {
            if (id == m_gadgetData->crashInfos[i].id) {
                m_crashInfo = &m_gadgetData->crashInfos[i];
            }
        }
    }
}

const char *CrashInfoCtrl::GetModelName() const {
    if (m_crashInfo != 0) {
        return m_crashInfo->modelName;
    }
    return 0;
}

const char *CrashInfoCtrl::GetCollisionName() const {
    if (m_crashInfo != 0) {
        return m_crashInfo->collisionName;
    }
    return 0;
}

const char *CrashInfoCtrl::GetWreckModelName() const {
    if (m_crashInfo != 0) {
        return m_crashInfo->wreckModelName;
    }
    return 0;
}

const char *CrashInfoCtrl::GetWreckCollisionName() const {
    if (m_crashInfo != 0) {
        return m_crashInfo->wreckCollisionName;
    }
    return 0;
}

const char *CrashInfoCtrl::GetCrashSoundName() const {
    if (m_crashInfo != 0) {
        return m_crashInfo->crashSoundName;
    }
    return 0;
}

const ModelPartInfo *CrashInfoCtrl::GetCrashPart() {
    if (m_gadgetData == 0) {
        return 0;
    }
    if (m_crashInfo != 0 && m_crashInfo->crashPartName != 0) {
        for (int i = 0; i < m_gadgetData->partCount; i++) {
            if (strcmp(m_gadgetData->parts[i].name, m_crashInfo->crashPartName) == 0) {
                return &m_gadgetData->parts[i];
            }
        }
    }
    return 0;
}

const SoundInfo *CrashInfoCtrl::GetCrashSound() {
    if (m_gadgetData == 0) {
        return 0;
    }
    if (m_crashInfo != 0 && m_crashInfo->crashSoundName != 0) {
        for (int i = 0; i < m_gadgetData->soundCount; i++) {
            if (strcmp(m_gadgetData->sounds[i].name, m_crashInfo->crashSoundName) == 0) {
                return &m_gadgetData->sounds[i];
            }
        }
    }
    return 0;
}

float CrashInfoCtrl::GetHealth() const {
    if (m_crashInfo != 0) {
        return m_crashInfo->health;
    }
    return 1.0f;
}

} // namespace GadgetBuilder
