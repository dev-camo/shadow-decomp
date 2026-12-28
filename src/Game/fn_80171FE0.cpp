/* The scene's second actor table class, UnkSceneTableB_80170C58 (USA (GUPE8P) 0x80171FE0 to
 * 0x80172560; original file name unknown). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). Function names are placeholders unless stated. */
#include "Game/PjsEventObjectList.h"
#include "Game/EventControl.h"
#include "Game/TPjsEventActionScene.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkObject_80051734.h"
#include "Game/TTextureChange.h"
#include "Game/FileName.h"
#include "Game/TOneFile.h"
#include "Game/TGameDefaultParam.h"
#include "Game/PjsEventCt.h"
#include "Game/EffectElement.h"
#include "Game/AllocateMemory.h"
#include "Game/StageStatus.h"
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

UnkSceneTableB_80170C58::UnkSceneTableB_80170C58() {
    memset(field_0x0, 0, sizeof(field_0x0));
    field_0x600 = 0.0f;
    field_0x604 = 0.0f;
}

UnkSceneTableB_80170C58::~UnkSceneTableB_80170C58() {
    fn_80172468();
}

void UnkSceneTableB_80170C58::fn_80172468() {
    for (int i = 0; i < 32; i++) {
        ReleaseActor(i);
    }
}

bool UnkSceneTableB_80170C58::fn_80172400() {
    for (int i = 0; i < 32; i++) {
        if (field_0x0[i].field_0x2C != 0 && field_0x0[i].field_0x2C->fn_8016FEC4()) {
            return true;
        }
    }
    return false;
}

bool UnkSceneTableB_80170C58::fn_80172248(TOneFile *archive, int index) {
    const char *name = archive->GetEntry(index)->name;
    if (nFileName::CheckFileExt(name, ".DFF")) {
        fn_801720D8(name)->field_0x2C->fn_80170730(archive, index);
    } else if (nFileName::CheckFileExt(archive->GetEntry(index)->name, ".MTN")) {
        UnkSceneActorB_80170C58 *record = fn_801720D8(name);
        record->field_0x2C->fn_80170540(archive, index, 0, ParseEventCutNumber(name));
    } else if (nFileName::CheckFileExt(archive->GetEntry(index)->name, ".BON")) {
        fn_801720D8(name)->field_0x2C->fn_801703EC(archive, index);
    } else {
        UnkObject_801723E0::Instance()->LogMessage(
            "[%s]...ヘンなデータがオブジェクトとして読まれてる可能性あり", name);
        return false;
    }
    return true;
}

UnkSceneActorB_80170C58 *UnkSceneTableB_80170C58::fn_801720D8(const char *fileName) {
    int i;
    int freeIndex = -1;
    const char *name =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            fileName);
    /* The actor name: the file name after its prefix, cut at the first '.' after the first
     * character and before "_CT". */
    char *actorName = CopyNameWithoutExtension(name);
    char *tag = strstr(actorName, g_eventCutTag);
    if (tag != NULL) {
        *tag = '\0';
    }
    for (i = 0; i < 32; i++) {
        if (field_0x0[i].field_0x0[0] == 0) {
            if (freeIndex < 0) {
                freeIndex = i;
            }
        } else if (strcmp(field_0x0[i].field_0x0, actorName) == 0) {
            FreeMemory(actorName);
            return &field_0x0[i];
        }
    }
    if (freeIndex < 0) {
        FreeMemory(actorName);
        return NULL;
    }
    strcpy(field_0x0[freeIndex].field_0x0, actorName);
    FreeMemory(actorName);
    field_0x0[freeIndex].field_0x2C =
        new UnkActor_80170A9C(field_0x0[freeIndex].field_0x0, field_0x608);
    return &field_0x0[freeIndex];
}

void UnkSceneTableB_80170C58::fn_80172064(bool visible) {
    for (int i = 0; i < 32; i++) {
        if (field_0x0[i].field_0x0[0] != 0 && field_0x0[i].field_0x2C != 0) {
            if (visible) {
                field_0x0[i].field_0x2C->fn_8016F88C();
            } else {
                field_0x0[i].field_0x2C->fn_8016F7F4();
            }
        }
    }
}

void UnkSceneTableB_80170C58::fn_80171FE0(float time) {
    if (time < 0.0f) {
        time = 0.0f;
    }
    field_0x600 = field_0x604;
    field_0x604 = time;
    for (int i = 0; i < 32; i++) {
        if (field_0x0[i].field_0x0[0] != 0 && field_0x0[i].field_0x2C != 0) {
            field_0x0[i].field_0x2C->fn_8016FAAC(field_0x600, field_0x604);
        }
    }
}
