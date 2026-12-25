/* The functions that search the data of a gadget (see Game/GadgetData.h), and those for its crash
 * infos that are no members of CrashInfoCtrl. They are a file of their own: the PS2 release
 * (SLUS-21261) has them at 0x4C0BE0 to 0x4C0F6C and the members of the class at 0x4D2B50. File name
 * inferred from the data. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/CrashInfoCtrl.h"
#include "Game/GadgetData.h"
#include "boost/shared_ptr.hpp"
#include <cstring>

namespace GadgetBuilder {

bool HasCrashInfo(GadgetData *gadgetData, int id) {
    if (gadgetData != 0) {
        const CrashInfo *crashInfos = gadgetData->crashInfos;
        for (int i = 0; i < gadgetData->crashInfoCount; i++) {
            if (id == crashInfos[i].id) {
                return true;
            }
        }
    }
    return false;
}

boost::shared_ptr<CrashInfoCtrl> CreateCrashInfoCtrl(GadgetData *gadgetData, int id) {
    boost::shared_ptr<CrashInfoCtrl> ctrl =
        boost::shared_ptr<CrashInfoCtrl>(new CrashInfoCtrl(gadgetData, id));
    return ctrl;
}

ModelInfo *FindModelInfo(GadgetData *gadgetData, const char *name) {
    if (gadgetData != 0) {
        for (int i = 0; i < gadgetData->modelCount; i++) {
            if (strcmp(gadgetData->models[i].name, name) == 0) {
                return &gadgetData->models[i];
            }
        }
    }
    return 0;
}

SoundInfo *FindSoundInfo(GadgetData *gadgetData, const char *name) {
    if (gadgetData != 0) {
        for (int i = 0; i < gadgetData->soundCount; i++) {
            if (strcmp(gadgetData->sounds[i].name, name) == 0) {
                return &gadgetData->sounds[i];
            }
        }
    }
    return 0;
}

SoundInfo *FindSoundInfo(GadgetData *gadgetData, int id) {
    if (gadgetData != 0) {
        SoundInfo *sounds = gadgetData->sounds;
        for (int i = 0; i < gadgetData->soundCount; i++) {
            if (id == sounds[i].id) {
                return &sounds[i];
            }
        }
    }
    return 0;
}

} // namespace GadgetBuilder
