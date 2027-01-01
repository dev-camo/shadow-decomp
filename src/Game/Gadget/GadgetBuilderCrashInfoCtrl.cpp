/* GadgetBuilder::CrashInfoCtrl (class name from RTTI). The file name is inferred from the class and
 * its namespace: the North American Xbox release links most files of this folder in alphabetical
 * order, and this one (0x174510) stands between Gadget.cpp and GadgetCharCollision.cpp there.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/GadgetBuilderCrashInfoCtrl.h"
#include "Game/Gadget/GadgetBuilder.h"
#include <cstring>

namespace GadgetBuilder {

CrashInfoCtrl::CrashInfoCtrl(GadgetData *gadgetData, int id)
    : m_gadgetData(gadgetData), m_crashInfo(0) {
    if (m_gadgetData) {
        for (int i = 0; i < m_gadgetData->crashInfoCount; i++) {
            CrashInfo *info = &m_gadgetData->crashInfos[i];
            if (id == info->id) {
                m_crashInfo = info;
            }
        }
    }
}

const char *CrashInfoCtrl::GetModelName() const {
    if (m_crashInfo) {
        return m_crashInfo->modelName;
    }
    return 0;
}

const char *CrashInfoCtrl::GetCollisionName() const {
    if (m_crashInfo) {
        return m_crashInfo->collisionName;
    }
    return 0;
}

const char *CrashInfoCtrl::GetWreckModelName() const {
    if (m_crashInfo) {
        return m_crashInfo->wreckModelName;
    }
    return 0;
}

const char *CrashInfoCtrl::GetWreckCollisionName() const {
    if (m_crashInfo) {
        return m_crashInfo->wreckCollisionName;
    }
    return 0;
}

const char *CrashInfoCtrl::GetCrashSoundName() const {
    if (m_crashInfo) {
        return m_crashInfo->crashSoundName;
    }
    return 0;
}

const ModelPartInfo *CrashInfoCtrl::GetCrashPart() {
    if (!m_gadgetData) {
        return 0;
    }
    if (m_crashInfo && m_crashInfo->crashPartName) {
        for (int i = 0; i < m_gadgetData->partCount; i++) {
            if (strcmp(m_gadgetData->parts[i].name, m_crashInfo->crashPartName) == 0) {
                return &m_gadgetData->parts[i];
            }
        }
    }
    return 0;
}

const SoundInfo *CrashInfoCtrl::GetCrashSound() {
    if (!m_gadgetData) {
        return 0;
    }
    if (m_crashInfo && m_crashInfo->crashSoundName) {
        for (int i = 0; i < m_gadgetData->soundCount; i++) {
            if (strcmp(m_gadgetData->sounds[i].name, m_crashInfo->crashSoundName) == 0) {
                return &m_gadgetData->sounds[i];
            }
        }
    }
    return 0;
}

float CrashInfoCtrl::GetHealth() const {
    if (m_crashInfo) {
        return m_crashInfo->health;
    }
    return 1.0f;
}

} // namespace GadgetBuilder
