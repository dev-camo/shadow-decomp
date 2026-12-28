/* TPjsEventActionScene (class name from RTTI): one scene of an event, with its file loading (USA
 * (GUPE8P) 0x80170C58..0x80171B38). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). Method names are inferred
 * from the implementations and callers.
 *
 * Matching workaround: ToRwV3d.h and FrameRotationAxes.h come first, for data that no code here
 * reads: .rodata starts with the zero templates of the one and the axes of the other (USA
 * 0x804C3668 and 0x804C3684), in front of the zero template of EffectLauncher.h (0x804C36A8) and
 * the texts. Revisit when the source of this data is known. */
#include "Game/ToRwV3d.h"
#include "Game/FrameRotationAxes.h"
#include "Game/TPjsEventActionScene.h"
#include "Game/FrameEffectPool.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_80014534.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/TTextureChange.h"
#include "Game/TTextureChangeManager.h"
#include "Game/FileName.h"
#include "Game/TOneFile.h"
#include "Game/fn_8004E85C.h"
#include "Game/TGameDefaultParam.h"
#include "Game/EffectLauncher.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/StageStatus.h"
#include "Game/UnkManager_80170D8C.h"
#include <cstdio>
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* What the loader looks for in a file name: the tag of the third actor table's files and the
 * extensions of the texture dictionary and the texture animation data (names inferred). They are
 * constants of the file, like the extensions of the camera track, the .SNN file and the .CEN file
 * in theirs, and not literals in the functions: the original has them ahead of the type name
 * "Task" and of the functions' floats (USA (GUPE8P) 0x805F4C28 to 0x805F4C38), and the PS2 release
 * (SLUS-21261) ahead of the class's name (0x7EE740 to 0x7EE750), in the same order. */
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
    m_player.field_0xE08 = this;
    m_object.field_0x608 = this;
    //! @bug The owner of the third actor table (m_asobi.field_0x608) is never set, and the
    //! table's constructor leaves it unset. LoadSceneEntries loads "ASOBI" entries into that table,
    //! whose fn_801720D8 passes the owner to each new actor, and OnClumpLoaded reads
    //! owner->field_0x1C58 once the actor's model has loaded. Builds without SHADOW_MATCHING set
    //! it like the other two tables.
#ifndef SHADOW_MATCHING
    m_asobi.field_0x608 = this;
#endif
}

TPjsEventActionScene::~TPjsEventActionScene() {
    m_camera.fn_80171ECC();
    m_light.Unload();
    m_player.fn_80172C98();
    m_object.fn_80172468();
    m_asobi.fn_80172468();
    UnloadResources();
    fn_8005001C();
}

bool TPjsEventActionScene::StartLoadArchive() {
    if (m_loadState != LOAD_STATE_START) {
        return false;
    }
    char sceneLetter = field_0x28 + 'A';
    void *buffer = 0;
    char nextPath[0x40];
    sprintf(nextPath, "event\\event%04d_scene%c.one", s_eventId, sceneLetter + 1);
    sprintf(field_0x40, "event\\event%04d_scene%c.one", s_eventId, sceneLetter);
    FileManager *files = FileManager::Instance();
    if (files->m_exists(nextPath)) {
        /* Size the buffer for the larger of this archive and the next scene's. */
        if (field_0x6C == 0) {
            s32 size = FileManager::Instance()->GetFileSize(field_0x40);
            s32 nextSize = FileManager::Instance()->GetFileSize(nextPath);
            if (size > nextSize) {
                field_0x6C = size;
            } else {
                printf("[%s]次シーンのサイズで確保\n", field_0x40);
                field_0x6C = nextSize;
            }
            field_0x6C = fn_8004E85C(field_0x6C, 0x20);
        }
        SetMemoryAlignment(0x40);
        buffer = AllocateMemory(field_0x6C, HEAP_ETC);
        ResetMemoryAlignment();
        if (buffer == 0) {
            field_0x70++;
            if (field_0x70 < 30) {
                printf("[%s]わお、マロックできない\n", field_0x40);
                return false;
            }
            buffer = AllocateMemory(field_0x6C, HEAP_EVENT);
            if (buffer == 0) {
                return false;
            }
            printf("[%s]でも、がんばった\n", field_0x40);
        }
    }
    field_0x64 = new TOneFile(0, 0);
    field_0x64->LoadOneFileAsync(field_0x40, fn_801716E0, this, buffer, field_0x6C);
    m_loadState = LOAD_STATE_LOADING_ONE;
    return true;
}

void TPjsEventActionScene::UnloadResources() {
    SetVisible(false);
    UnkManagerNode_80013BC4 *node = field_0x1C58;
    if (node != 0) {
        TTextureChangeManagerSingleton::Instance()->ReleaseAdsFile(node);
        field_0x1C58 = 0;
    }
    if (field_0x74 != 0) {
        RasterCacheDestroyTexDictionary(field_0x74);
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

bool TPjsEventActionScene::LoadTextures() {
    if (m_loadState != LOAD_STATE_LOAD_ONE_FINISH || !field_0x64->Exist()) {
        m_loadState = LOAD_STATE_ERROR;
        return false;
    }
    int i;
    bool hasTextures = false;
    int entryCount = field_0x64->GetHeader()->entryCount;
    for (i = 2; i < entryCount + 2; i++) {
        if (IsTxdFile(field_0x64->GetEntry(i)->name)) {
            field_0x64->OneFileLoadTextureDictionay(i, fn_80171580, this);
            hasTextures = true;
        } else if (IsAdbFile(field_0x64->GetEntry(i)->name)) {
            field_0x64->OneFileLoadData(i, fn_80171544, this);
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
        TTextureChangeManagerSingleton::Instance()->EntryAdsFile(data);
}

bool TPjsEventActionScene::LoadSceneEntries() {
    if (m_loadState != LOAD_STATE_LOAD_TXD_FINISH || !field_0x64->Exist()) {
        m_loadState = LOAD_STATE_ERROR;
        return false;
    }
    int i;
    int entryCount = field_0x64->GetHeader()->entryCount;
    if (field_0x74 != 0) {
        RwTexDictionarySetCurrent(field_0x74);
    }
    for (i = 2; i < entryCount + 2; i++) {
        if (IsTxdFile(field_0x64->GetEntry(i)->name)) {
            continue;
        }
        if (IsSnbFile(field_0x64->GetEntry(i)->name)) {
            m_camera.fn_80171DEC(field_0x64, i);
        } else if (IsCenFile(field_0x64->GetEntry(i)->name)) {
            m_center.Load(field_0x64, i);
        } else if (IsSnnFile(field_0x64->GetEntry(i)->name)) {
            m_light.Load(field_0x64, i);
        } else if (fn_80172EB8(field_0x64->GetEntry(i)->name)) {
            m_player.fn_801729F0(field_0x64, i);
        } else {
            bool asobi = strstr(field_0x64->GetEntry(i)->name, s_asobiTag) != 0;
            if (asobi) {
                m_asobi.fn_80172248(field_0x64, i);
            } else {
                m_object.fn_80172248(field_0x64, i);
            }
        }
    }
    m_player.fn_80172930();
    m_loadState = LOAD_STATE_LOADING_SCENE;
    return true;
}

void TPjsEventActionScene::SetVisible(bool visible) {
    if (visible != field_0x69) {
        m_object.fn_80172064(visible);
        m_player.fn_8017262C(visible);
        if (field_0x3C >= 0.0f) {
            m_asobi.fn_80172064(visible);
        } else {
            m_asobi.fn_80172064(false);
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
        if (s_holdsLastFrame && s_frame >= m_camera.fn_80171B38()) {
            s_frame = m_camera.fn_80171B38() - 1.0f;
        }
        field_0x34 = s_frame - field_0x2C;
        if (field_0x34 < 0.0f) {
            field_0x34 = 0.0f;
        } else if ((Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                        ->GetElement(0)
                        .pressed &
                    1) == 1) {
            field_0x3C = field_0x34;
        }
        SetTextureChangeTime(s_frame);
        m_camera.fn_80171DB8(s_frame + dt);
        if (m_center.Update(s_frame)) {
            m_light.SetFrame(s_frame);
            m_player.fn_80172560(s_frame);
            m_object.fn_80171FE0(s_frame);
            m_asobi.fn_80171FE0(field_0x34 - field_0x3C);
            UnkManagerSingleton_80170D8C::Instance()->fn_80173CD4(field_0x28, s_frame, previous);
            Singleton<UnkFrameEffectPool_803284B4,
                      CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
                ->UpdateMatrices();
            field_0x38 = field_0x34;
        }
    } else {
        UpdateLoad();
    }
}

bool TPjsEventActionScene::IsFinished() {
    if (m_loadState == LOAD_STATE_LOAD_SCENE_FINISH) {
        if (field_0x68) {
            return false;
        }
        if (m_camera.field_0xC) {
            return true;
        }
    }
    return false;
}

void TPjsEventActionScene::UpdateLoad() {
    switch (m_loadState) {
    case LOAD_STATE_START:
        if (!s_isLoading && StartLoadArchive()) {
            s_isLoading = true;
        }
        break;
    case LOAD_STATE_LOAD_ONE_FINISH:
        LoadTextures();
        break;
    case LOAD_STATE_LOAD_TXD_FINISH:
        LoadSceneEntries();
        break;
    case LOAD_STATE_LOADING_SCENE:
        /* Wait until the .CEN file, both part tables, the track, the .SNN file, the actor table
         * and the script have loaded. */
        if (m_center.m_state == 1 || m_object.fn_80172400() || m_camera.fn_80171DDC() ||
            m_light.IsLoading() || m_player.fn_80172C30() ||
            UnkManagerSingleton_80170D8C::Instance()->m_state ==
                UnkManager_80170D8C::STATE_LOADING ||
            m_asobi.fn_80172400()) {
            break;
        }
        if (field_0x64 != 0) {
            if (field_0x64->m_loadCount != 0) {
                break;
            }
            delete field_0x64;
            field_0x64 = 0;
            s_isLoading = false;
        }
        m_loadState = LOAD_STATE_LOAD_SCENE_FINISH;
        field_0x30 = m_camera.fn_80171B38();
        break;
    case LOAD_STATE_NONE:
    case LOAD_STATE_LOADING_ONE:
    case LOAD_STATE_LOADING_TXD:
    case LOAD_STATE_LOAD_SCENE_FINISH:
        break;
    }
}

bool TPjsEventActionScene::IsTxdFile(const char *name) {
    if (nFileName::CheckFileExt(name, s_txdExtension)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::IsSnbFile(const char *name) {
    if (nFileName::CheckFileExt(name, lbl_805F4C60)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::IsSnnFile(const char *name) {
    if (nFileName::CheckFileExt(name, kSnnExtension)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::IsCenFile(const char *name) {
    if (nFileName::CheckFileExt(name, kCenExtension)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::IsAdbFile(const char *name) {
    if (nFileName::CheckFileExt(name, s_adbExtension)) {
        return true;
    }
    return false;
}

/* Matching workaround: stands in for a function that the linker removed. The copy of
 * UnkManagerSingleton_80170D8C::Instance (USA (GUPE8P) 0x80170D8C) stands behind SpawnFrameEffect,
 * which does not call it, and ahead of its first remaining caller, UpdateLoad. The compiler puts an
 * inline function's copy behind the first function that calls it, and it generates a file's last
 * function first, so there was a function here that called it. The PS2 release (SLUS-21261), which
 * expands Instance, has the copy of the function that creates the object (CreateStatic::Create) at
 * the same place (0x2FEC70). What else the function did is not known. Revisit if a build that keeps
 * it turns up. */
UnkManager_80170D8C *UnkDeadStripped_80170D8C() {
    return UnkManagerSingleton_80170D8C::Instance();
}

void TPjsEventActionScene::SpawnFrameEffect(int frameId, bool start, u32 effectId) {
    for (u32 i = 0; i < 64; i++) {
        if (m_player.field_0x0[i].field_0x34 != 0) {
            TPjsEventActionModelMotion::FrameRef found =
                m_player.field_0x0[i].field_0x34->FindFrame(frameId);
            if (found.frame != 0 && start) {
                Matrix34 matrix(ToMatrix34(&found.frame->modelling));
                LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, &matrix, effectId, 0);
            }
        }
    }
    for (u32 i = 0; i < 32; i++) {
        if (m_object.field_0x0[i].field_0x2C != 0) {
            TPjsEventActionModelMotion::FrameRef found =
                m_object.field_0x0[i].field_0x2C->FindFrame(frameId);
            if (found.frame != 0 && start) {
                Matrix34 matrix(ToMatrix34(&found.frame->modelling));
                LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, &matrix, effectId, 0);
            }
        }
    }
}
