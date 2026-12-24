/* TPjsEventActionScene (class name from RTTI): one scene of an event, with its file loading (USA
 * (GUPE8P) 0x80170C58..0x80171B38). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). Function names are
 * placeholders unless stated.
 *
 * Matching workaround: FrameRotationAxes.h comes first, for its axes alone: .rodata starts with
 * them, in front of the texts. Not matching, only in fn_801717BC: the original also has 0x1C zero
 * bytes in front of the axes and 0xC behind them (USA 0x804C3668 and 0x804C36A8), which no code
 * reads and whose source is unknown. Without them the texts stand 0x28 bytes lower, which changes
 * the five instructions that address one. Revisit when the source of the zero bytes is known. */
#include "Game/FrameRotationAxes.h"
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
#include "Game/EffectLauncher.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80170D8C.h"
#include <cstdio>
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* What the loader looks for in a file name: the tag of the third actor table's files and the
 * extensions of the texture dictionary and the effect data (names inferred). They are constants of
 * the file, like the extensions of the camera track, the .SNN file and the .CEN file in theirs, and
 * not literals in the functions: the original has them ahead of the type name "Task" and of the
 * functions' floats (USA (GUPE8P) 0x805F4C28 to 0x805F4C38), and the PS2 release (SLUS-21261) ahead
 * of the class's name (0x7EE740 to 0x7EE750), in the same order. */
static const char s_asobiTag[] = "ASOBI";
static const char s_txdExtension[] = ".TXD";
static const char s_adbExtension[] = ".ADB";

const char *TPjsEventActionScene::s_loadStateNames[LOAD_STATE_ERROR + 1] = {
    "None",          "Loading One",       "Load One Finish",       "Loading Txd", "Load Txd Finish",
    "Loading Scene", "Load Scene Finish", "Error(File not found)",
};

const char *TPjsEventActionScene::s_name = "TPjsEventActionScene";

TPjsEventActionScene::TPjsEventActionScene(Task *parent, int scene)
    : Task(parent), field_0x28(scene), field_0x2C(0.0f), field_0x30(0.0f), field_0x34(0.0f),
      field_0x38(0.0f), field_0x3C(-1.0f), m_loadState(LOAD_STATE_START), field_0x64(0),
      field_0x69(false), field_0x6C(0), field_0x70(0), field_0x74(0), field_0x1C58(0) {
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
    if (m_loadState != LOAD_STATE_START) {
        return false;
    }
    char sceneLetter = field_0x28 + 'A';
    void *buffer = 0;
    char nextPath[0x40];
    sprintf(nextPath, "event\\event%04d_scene%c.one", s_eventId, sceneLetter + 1);
    sprintf(field_0x40, "event\\event%04d_scene%c.one", s_eventId, sceneLetter);
    UnkFileManager_800371D8 *files = UnkFileManager_800371D8::Instance();
    if (files->m_exists(nextPath)) {
        /* Size the buffer for the larger of this archive and the next scene's. */
        if (field_0x6C == 0) {
            s32 size = UnkFileManager_800371D8::Instance()->GetFileSize(field_0x40);
            s32 nextSize = UnkFileManager_800371D8::Instance()->GetFileSize(nextPath);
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
    m_loadState = LOAD_STATE_LOADING_ONE;
    return true;
}

void TPjsEventActionScene::fn_801716EC() {
    fn_801712F4(false);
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
    static_cast<TPjsEventActionScene *>(user)->m_loadState =
        TPjsEventActionScene::LOAD_STATE_LOAD_ONE_FINISH;
}

bool TPjsEventActionScene::fn_801715C8() {
    if (m_loadState != LOAD_STATE_LOAD_ONE_FINISH || !fn_8004CAF8(field_0x64)) {
        m_loadState = LOAD_STATE_ERROR;
        return false;
    }
    int i;
    bool hasTextures = false;
    int entryCount = field_0x64->GetHeader()->m_entryCount;
    for (i = 2; i < entryCount + 2; i++) {
        if (fn_80170F94(fn_8004CA28(field_0x64, i)->name)) {
            fn_8004BF40(field_0x64, i, fn_80171580, this);
            hasTextures = true;
        } else if (fn_80170DF8(fn_8004CA28(field_0x64, i)->name)) {
            fn_8004C358(field_0x64, i, fn_80171544, this);
        }
    }
    if (!hasTextures) {
        m_loadState = LOAD_STATE_LOAD_TXD_FINISH;
        return true;
    }
    m_loadState = LOAD_STATE_LOADING_TXD;
    return true;
}

void fn_80171580(void *data, void *user) {
    RwTexDictionary *dictionary = static_cast<RwTexDictionary *>(data);
    TPjsEventActionScene *scene = static_cast<TPjsEventActionScene *>(user);
    scene->field_0x74 = dictionary;
    scene->m_loadState = TPjsEventActionScene::LOAD_STATE_LOAD_TXD_FINISH;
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
    if (m_loadState != LOAD_STATE_LOAD_TXD_FINISH || !fn_8004CAF8(field_0x64)) {
        m_loadState = LOAD_STATE_ERROR;
        return false;
    }
    int i;
    int entryCount = field_0x64->GetHeader()->m_entryCount;
    if (field_0x74 != 0) {
        RwTexDictionarySetCurrent(field_0x74);
    }
    for (i = 2; i < entryCount + 2; i++) {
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
            bool asobi = strstr(fn_8004CA28(field_0x64, i)->name, s_asobiTag) != 0;
            if (asobi) {
                field_0x164C.fn_80172248(field_0x64, i);
            } else {
                field_0x1040.fn_80172248(field_0x64, i);
            }
        }
    }
    field_0x234.fn_80172930();
    m_loadState = LOAD_STATE_LOADING_SCENE;
    return true;
}

void TPjsEventActionScene::fn_801712F4(bool visible) {
    if (visible != field_0x69) {
        field_0x1040.fn_80172064(visible);
        field_0x234.fn_8017262C(visible);
        if (field_0x3C >= 0.0f) {
            field_0x164C.fn_80172064(visible);
        } else {
            field_0x164C.fn_80172064(false);
        }
        field_0x69 = visible;
    }
}

void TPjsEventActionScene::Update(float dt) {
    if (m_loadState == LOAD_STATE_LOAD_SCENE_FINISH) {
        if (field_0x68) {
            return;
        }
        float previous = s_frame;
        if (s_isHalfRate) {
            s_frame = 30.0f * dt + previous;
        } else {
            s_frame = 60.0f * dt + previous;
        }
        /* Hold the frame before the end of the scene's camera motion. */
        if (s_holdsLastFrame && s_frame >= field_0x180.fn_80171B38()) {
            s_frame = field_0x180.fn_80171B38() - 1.0f;
        }
        field_0x34 = s_frame - field_0x2C;
        if (field_0x34 < 0.0f) {
            field_0x34 = 0.0f;
        } else if ((Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                        ->GetElement(0)
                        .field_0x8 &
                    1) == 1) {
            field_0x3C = field_0x34;
        }
        SetTextureChangeTime(s_frame);
        field_0x180.fn_80171DB8(s_frame + dt);
        if (field_0x78.Update(s_frame)) {
            fn_80228844(&field_0x1E0, s_frame);
            field_0x234.fn_80172560(s_frame);
            field_0x1040.fn_80171FE0(s_frame);
            field_0x164C.fn_80171FE0(field_0x34 - field_0x3C);
            UnkManagerSingleton_80170D8C::Instance()->fn_80173CD4(field_0x28, s_frame, previous);
            Singleton<UnkFrameEffectPool_803284B4,
                      CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
                ->UpdateMatrices();
            field_0x38 = field_0x34;
        }
    } else {
        fn_80170FF8();
    }
}

bool TPjsEventActionScene::fn_80171124() {
    if (m_loadState == LOAD_STATE_LOAD_SCENE_FINISH) {
        if (field_0x68) {
            return false;
        }
        if (field_0x180.field_0xC) {
            return true;
        }
    }
    return false;
}

void TPjsEventActionScene::fn_80170FF8() {
    switch (m_loadState) {
    case LOAD_STATE_START:
        if (!s_isLoading && fn_801717BC()) {
            s_isLoading = true;
        }
        break;
    case LOAD_STATE_LOAD_ONE_FINISH:
        fn_801715C8();
        break;
    case LOAD_STATE_LOAD_TXD_FINISH:
        fn_80171378();
        break;
    case LOAD_STATE_LOADING_SCENE:
        /* Wait until the .CEN file, both part tables, the track, the .SNN file, the actor table
         * and the script have loaded. */
        if (field_0x78.m_state == 1 || field_0x1040.fn_80172400() || field_0x180.fn_80171DDC() ||
            fn_80228874(&field_0x1E0) || field_0x234.fn_80172C30() ||
            UnkManagerSingleton_80170D8C::Instance()->m_state ==
                UnkManager_80170D8C::STATE_LOADING ||
            field_0x164C.fn_80172400()) {
            break;
        }
        if (field_0x64 != 0) {
            if (field_0x64->field_0x54 != 0) {
                break;
            }
            delete field_0x64;
            field_0x64 = 0;
            s_isLoading = false;
        }
        m_loadState = LOAD_STATE_LOAD_SCENE_FINISH;
        field_0x30 = field_0x180.fn_80171B38();
        break;
    case LOAD_STATE_NONE:
    case LOAD_STATE_LOADING_ONE:
    case LOAD_STATE_LOADING_TXD:
    case LOAD_STATE_LOAD_SCENE_FINISH:
        break;
    }
}

bool TPjsEventActionScene::fn_80170F94(const char *name) {
    if (HasExtension(name, s_txdExtension)) {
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
    if (HasExtension(name, s_adbExtension)) {
        return true;
    }
    return false;
}

/* Matching workaround: stands in for a function that the linker removed. The copy of
 * UnkManagerSingleton_80170D8C::Instance (USA (GUPE8P) 0x80170D8C) stands behind fn_80170C58, which
 * does not call it, and ahead of its first remaining caller, fn_80170FF8. The compiler puts an
 * inline function's copy behind the first function that calls it, and it generates a file's last
 * function first, so there was a function here that called it. The PS2 release (SLUS-21261), which
 * expands Instance, has the copy of the function that creates the object (CreateStatic::Create) at
 * the same place (0x2FEC70). What else the function did is not known. Revisit if a build that keeps
 * it turns up. */
UnkManager_80170D8C *UnkDeadStripped_80170D8C() {
    return UnkManagerSingleton_80170D8C::Instance();
}

void TPjsEventActionScene::fn_80170C58(int frameId, bool start, u32 effectId) {
    for (u32 i = 0; i < 64; i++) {
        if (field_0x234.field_0x0[i].field_0x34 != 0) {
            UnkFrameRef_8016F67C found = field_0x234.field_0x0[i].field_0x34->fn_8016F67C(frameId);
            if (found.frame != 0 && start) {
                Matrix34 matrix(fn_800635A4(&found.frame->modelling));
                fn_801D2B74(0, &matrix, effectId, 0);
            }
        }
    }
    for (u32 i = 0; i < 32; i++) {
        if (field_0x1040.field_0x0[i].field_0x2C != 0) {
            UnkFrameRef_8016F67C found = field_0x1040.field_0x0[i].field_0x2C->fn_8016F67C(frameId);
            if (found.frame != 0 && start) {
                Matrix34 matrix(fn_800635A4(&found.frame->modelling));
                fn_801D2B74(0, &matrix, effectId, 0);
            }
        }
    }
}
