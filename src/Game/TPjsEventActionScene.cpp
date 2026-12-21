/* TPjsEventActionScene (class name from RTTI): one scene of an event, with its file loading (USA
 * (GUPE8P) 0x80170C58..0x80171B38). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). Function names are
 * placeholders unless stated. */
#include "Game/TPjsEventActionScene.h"
#include "Game/FrameEffectPool.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_80014534.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/TTextureChange.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/fn_8004E85C.h"
#include "Game/TGameDefaultParam.h"
#include "Game/EffectElement.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80170D8C.h"
#include <cstdio>
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The object fn_801723E0 returns and the pointer it caches. */
UnkObject_801723E0 lbl_80580208;

UnkObject_801723E0 *lbl_805EF294;

const char *TPjsEventActionScene::s_name = "TPjsEventActionScene";

TPjsEventActionScene::TPjsEventActionScene(Task *parent, int scene)
    : Task(parent), field_0x28(scene), field_0x2C(0.0f), field_0x30(0.0f), field_0x34(0.0f),
      field_0x38(0.0f), field_0x3C(-1.0f), field_0x60(1), field_0x64(0), field_0x69(false),
      field_0x6C(0), field_0x70(0), field_0x74(0), field_0x1C58(0) {
    m_name = s_name;
    field_0x68 = true;
    field_0x234.field_0xE08 = this;
    field_0x1040.field_0x608 = this;
    //! @bug The owner of the third actor table (field_0x164C.field_0x608) is never set, and the
    //! table's constructor leaves it unset. fn_80171378 loads "ASOBI" entries into that table,
    //! whose fn_801720D8 passes the owner to each new actor, and fn_8017066C reads
    //! owner->field_0x1C58 once the actor's model has loaded. Builds without SHADOW_MATCHING set
    //! it like the other two tables.
#ifndef SHADOW_MATCHING
    field_0x164C.field_0x608 = this;
#endif
}

TPjsEventActionScene::~TPjsEventActionScene() {
    field_0x180.fn_80171ECC();
    fn_8022890C(&field_0x1E0);
    field_0x234.fn_80172C98();
    field_0x1040.fn_80172468();
    field_0x164C.fn_80172468();
    fn_801716EC();
    fn_8005001C();
}

bool TPjsEventActionScene::fn_801717BC() {
    if (field_0x60 != 1) {
        return false;
    }
    char sceneLetter = field_0x28 + 'A';
    void *buffer = 0;
    char nextPath[0x40];
    sprintf(nextPath, "event\\event%04d_scene%c.one", lbl_805EF2A0, sceneLetter + 1);
    sprintf(field_0x40, "event\\event%04d_scene%c.one", lbl_805EF2A0, sceneLetter);
    UnkFileManager_800371D8 *files = fn_800371D8();
    if (files->m_exists(nextPath)) {
        /* Size the buffer for the larger of this archive and the next scene's. */
        if (field_0x6C == 0) {
            s32 size = fn_800371D8()->GetFileSize(field_0x40);
            s32 nextSize = fn_800371D8()->GetFileSize(nextPath);
            if (size > nextSize) {
                field_0x6C = size;
            } else {
                printf("[%s]次シーンのサイズで確保\n", field_0x40);
                field_0x6C = nextSize;
            }
            field_0x6C = fn_8004E85C(field_0x6C, 0x20);
        }
        fn_80049B14(0x40);
        buffer = fn_80049B90(field_0x6C, 2);
        fn_80049AF4();
        if (buffer == 0) {
            field_0x70++;
            if (field_0x70 < 30) {
                printf("[%s]わお、マロックできない\n", field_0x40);
                return false;
            }
            buffer = fn_80049B90(field_0x6C, 1);
            if (buffer == 0) {
                return false;
            }
            printf("[%s]でも、がんばった\n", field_0x40);
        }
    }
    field_0x64 = new UnkFile_8004CFB0(0, 0);
    fn_8004CC6C(field_0x64, field_0x40, fn_801716E0, this, buffer, field_0x6C);
    field_0x60 = 2;
    return true;
}

void TPjsEventActionScene::fn_801716EC() {
    fn_801712F4(this, false);
    UnkManagerNode_80013BC4 *node = field_0x1C58;
    if (node != 0) {
        fn_8004FE00(UnkManagerSingleton_80013BC4::Instance(), node);
        field_0x1C58 = 0;
    }
    if (field_0x74 != 0) {
        fn_802E0600(field_0x74);
    }
    if (field_0x64 != 0) {
        delete field_0x64;
        field_0x64 = 0;
    }
}

void fn_801716E0(void *user) {
    static_cast<TPjsEventActionScene *>(user)->field_0x60 = 3;
}

bool TPjsEventActionScene::fn_801715C8() {
    if (field_0x60 != 3 || !fn_8004CAF8(field_0x64)) {
        field_0x60 = 8;
        return false;
    }
    bool hasTextures = false;
    int end = field_0x64->m_header->m_entryCount + 2;
    for (int i = 2; i < end; i++) {
        if (fn_80170F94(fn_8004CA28(field_0x64, i)->name)) {
            fn_8004BF40(field_0x64, i, fn_80171580, this);
            hasTextures = true;
        } else if (fn_80170DF8(fn_8004CA28(field_0x64, i)->name)) {
            fn_8004C358(field_0x64, i, fn_80171544, this);
        }
    }
    if (!hasTextures) {
        field_0x60 = 5;
        return true;
    }
    field_0x60 = 4;
    return true;
}

void fn_80171580(void *data, void *user) {
    RwTexDictionary *dictionary = static_cast<RwTexDictionary *>(data);
    TPjsEventActionScene *scene = static_cast<TPjsEventActionScene *>(user);
    scene->field_0x74 = dictionary;
    scene->field_0x60 = 5;
    if (dictionary != 0) {
        fn_80039618(Singleton<UnkObject_80014534, CreateStatic<UnkObject_80014534> >::Instance(),
                    dictionary, 6);
    }
}

void fn_80171544(void *data, void *user) {
    static_cast<TPjsEventActionScene *>(user)->field_0x1C58 =
        fn_8004FE88(UnkManagerSingleton_80013BC4::Instance(), data);
}

bool TPjsEventActionScene::fn_80171378() {
    if (field_0x60 != 5 || !fn_8004CAF8(field_0x64)) {
        field_0x60 = 8;
        return false;
    }
    int entryCount = field_0x64->m_header->m_entryCount;
    if (field_0x74 != 0) {
        fn_8048D0C4(field_0x74);
    }
    for (int i = 2; i < entryCount + 2; i++) {
        if (fn_80170F94(fn_8004CA28(field_0x64, i)->name)) {
            continue;
        }
        if (fn_80170F2C(fn_8004CA28(field_0x64, i)->name)) {
            field_0x180.fn_80171DEC(field_0x64, i);
        } else if (fn_80170E5C(fn_8004CA28(field_0x64, i)->name)) {
            field_0x78.Load(field_0x64, i);
        } else if (fn_80170EC4(fn_8004CA28(field_0x64, i)->name)) {
            fn_8022887C(&field_0x1E0, field_0x64, i);
        } else if (fn_80172EB8(fn_8004CA28(field_0x64, i)->name)) {
            field_0x234.fn_801729F0(field_0x64, i);
        } else {
            bool asobi = strstr(fn_8004CA28(field_0x64, i)->name, "ASOBI") != 0;
            if (asobi) {
                field_0x164C.fn_80172248(field_0x64, i);
            } else {
                field_0x1040.fn_80172248(field_0x64, i);
            }
        }
    }
    field_0x234.fn_80172930();
    field_0x60 = 6;
    return true;
}

/* Matching workaround: fn_801716EC expands this function inline while it also has its
 * out-of-line copy; auto_inline lets the compiler inline it (as for fn_8016F7F4). */
#pragma auto_inline on
void fn_801712F4(TPjsEventActionScene *scene, bool visible) {
    if (visible != scene->field_0x69) {
        scene->field_0x1040.fn_80172064(visible);
        scene->field_0x234.fn_8017262C(visible);
        if (scene->field_0x3C >= 0.0f) {
            scene->field_0x164C.fn_80172064(visible);
        } else {
            scene->field_0x164C.fn_80172064(false);
        }
        scene->field_0x69 = visible;
    }
}
#pragma auto_inline reset

void TPjsEventActionScene::Update(float dt) {
    if (field_0x60 == 7) {
        if (field_0x68) {
            return;
        }
        float previous = lbl_805EF2A8;
        if (lbl_805EF2B5) {
            lbl_805EF2A8 = 30.0f * dt + previous;
        } else {
            lbl_805EF2A8 = 60.0f * dt + previous;
        }
        /* Looping scenes go back one frame before the track's end. */
        if (lbl_805EF2BC && lbl_805EF2A8 >= field_0x180.fn_80171B38()) {
            lbl_805EF2A8 = field_0x180.fn_80171B38() - 1.0f;
        }
        field_0x34 = lbl_805EF2A8 - field_0x2C;
        if (field_0x34 < 0.0f) {
            field_0x34 = 0.0f;
        } else if ((Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                        ->GetElement(0)
                        .field_0x8 &
                    1) == 1) {
            field_0x3C = field_0x34;
        }
        SetTextureChangeTime(lbl_805EF2A8);
        field_0x180.fn_80171DB8(lbl_805EF2A8 + dt);
        if (field_0x78.Update(lbl_805EF2A8)) {
            fn_80228844(&field_0x1E0, lbl_805EF2A8);
            field_0x234.fn_80172560(lbl_805EF2A8);
            field_0x1040.fn_80171FE0(lbl_805EF2A8);
            field_0x164C.fn_80171FE0(field_0x34 - field_0x3C);
            UnkManagerSingleton_80170D8C::Instance()->fn_80173CD4(field_0x28, lbl_805EF2A8,
                                                                  previous);
            Singleton<UnkFrameEffectPool_803284B4,
                      CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
                ->UpdateMatrices();
            field_0x38 = field_0x34;
        }
    } else {
        fn_80170FF8();
    }
}

bool fn_80171124(TPjsEventActionScene *scene) {
    if (scene->field_0x60 == 7) {
        if (scene->field_0x68) {
            return false;
        }
        if (scene->field_0x180.field_0xC) {
            return true;
        }
    }
    return false;
}

void TPjsEventActionScene::fn_80170FF8() {
    switch (field_0x60) {
    case 1:
        if (!lbl_805EF2B4 && fn_801717BC()) {
            lbl_805EF2B4 = 1;
        }
        break;
    case 3:
        fn_801715C8();
        break;
    case 5:
        fn_80171378();
        break;
    case 6:
        /* Wait until the .CEN file, both part tables, the track, the .SNN file, the actor table
         * and the script have loaded. */
        if (field_0x78.m_state == 1 || field_0x1040.fn_80172400() || field_0x180.fn_80171DDC() ||
            fn_80228874(&field_0x1E0) || field_0x234.fn_80172C30() ||
            UnkManagerSingleton_80170D8C::Instance()->field_0x4 == 1 ||
            field_0x164C.fn_80172400()) {
            break;
        }
        if (field_0x64 != 0) {
            if (field_0x64->field_0x54 != 0) {
                break;
            }
            delete field_0x64;
            field_0x64 = 0;
            lbl_805EF2B4 = 0;
        }
        field_0x60 = 7;
        field_0x30 = field_0x180.fn_80171B38();
        break;
    case 0:
    case 2:
    case 4:
    case 7:
        break;
    }
}

bool TPjsEventActionScene::fn_80170F94(const char *name) {
    if (HasExtension(name, ".TXD")) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::fn_80170F2C(const char *name) {
    if (HasExtension(name, lbl_805F4C60)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::fn_80170EC4(const char *name) {
    if (HasExtension(name, UnkSnnExtension_805F6F80)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::fn_80170E5C(const char *name) {
    if (HasExtension(name, lbl_805F9CA8)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::fn_80170DF8(const char *name) {
    if (HasExtension(name, ".ADB")) {
        return true;
    }
    return false;
}

void fn_80170C58(TPjsEventActionScene *scene, int frameId, bool start, int effectId) {
    for (u32 i = 0; i < 64; i++) {
        if (scene->field_0x234.field_0x0[i].field_0x34 != 0) {
            UnkFrameRef_8016F67C found =
                scene->field_0x234.field_0x0[i].field_0x34->fn_8016F67C(frameId);
            if (found.frame != 0 && start) {
                const Fn8040Matrix34 &frameMatrix = fn_800635A4(&found.frame->modelling);
                Fn8040Matrix34 matrix;
                fn_8040C148(&matrix, &frameMatrix);
                fn_801D2B74(0, &matrix, effectId, 0);
            }
        }
    }
    for (u32 i = 0; i < 32; i++) {
        if (scene->field_0x1040.field_0x0[i].field_0x2C != 0) {
            UnkFrameRef_8016F67C found =
                scene->field_0x1040.field_0x0[i].field_0x2C->fn_8016F67C(frameId);
            if (found.frame != 0 && start) {
                const Fn8040Matrix34 &frameMatrix = fn_800635A4(&found.frame->modelling);
                Fn8040Matrix34 matrix;
                fn_8040C148(&matrix, &frameMatrix);
                fn_801D2B74(0, &matrix, effectId, 0);
            }
        }
    }
}
