/* The scene's second actor table class (UnkSceneTableB_80170C58) and fn_801723E0 (USA (GUPE8P)
 * 0x80171FE0..0x80172560; original file name unknown). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). Function names are placeholders
 * unless stated. */
#include "Game/TPjsEventActionScene.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkObject_80051734.h"
#include "Game/TTextureChange.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/TGameDefaultParam.h"
#include "Game/PjsEventCt.h"
#include "Game/EffectElement.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkManager_80079808.h"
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
        if (field_0x0[i].field_0x0[0] != 0) {
            delete field_0x0[i].field_0x2C;
            field_0x0[i].field_0x2C = 0;
            field_0x0[i].field_0x0[0] = 0;
        }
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

UnkObject_801723E0 *fn_801723E0(void) {
    if (lbl_805EF294 == 0) {
        lbl_805EF294 = &lbl_80580208;
    }
    return lbl_805EF294;
}

bool UnkSceneTableB_80170C58::fn_80172248(UnkFile_8004CFB0 *archive, int index) {
    const char *name = fn_8004CA28(archive, index)->name;
    if (HasExtension(name, ".DFF")) {
        fn_801720D8(name)->field_0x2C->fn_80170730(archive, index);
    } else if (HasExtension(fn_8004CA28(archive, index)->name, ".MTN")) {
        UnkSceneActorB_80170C58 *record = fn_801720D8(name);
        record->field_0x2C->fn_80170540(archive, index, 0, fn_80329524(name));
    } else if (HasExtension(fn_8004CA28(archive, index)->name, ".BON")) {
        fn_801720D8(name)->field_0x2C->fn_801703EC(archive, index);
    } else {
        fn_80174250(fn_801723E0(), "[%s]...ヘンなデータがオブジェクトとして読まれてる可能性あり",
                    name);
        return false;
    }
    return true;
}

UnkSceneActorB_80170C58 *UnkSceneTableB_80170C58::fn_801720D8(const char *fileName) {
    int freeIndex = -1;
    const char *name =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            fileName);
    /* The actor name: the file name after its prefix, cut at the first '.' after the first
     * character and before "_CT". */
    char *actorName;
    if (name != NULL) {
        size_t length = strlen(name);
        actorName = static_cast<char *>(fn_80049B90(length + 1, 2));
        strcpy(actorName, name);
        for (int i = length - 1; i != 0; i--) {
            if (actorName[i] == '.') {
                actorName[i] = '\0';
            }
        }
    } else {
        actorName = NULL;
    }
    char *tag = strstr(actorName, lbl_805ED3D0);
    if (tag != NULL) {
        *tag = '\0';
    }
    for (int i = 0; i < 32; i++) {
        if (field_0x0[i].field_0x0[0] == 0) {
            if (freeIndex < 0) {
                freeIndex = i;
            }
        } else if (strcmp(field_0x0[i].field_0x0, actorName) == 0) {
            fn_80049B34(actorName);
            return &field_0x0[i];
        }
    }
    if (freeIndex < 0) {
        fn_80049B34(actorName);
        return NULL;
    }
    strcpy(field_0x0[freeIndex].field_0x0, actorName);
    fn_80049B34(actorName);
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
