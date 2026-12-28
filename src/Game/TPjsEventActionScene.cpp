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

/* What the loader looks for in a file name: the tag of the files for m_asobi and the extensions of
 * the texture dictionary and the texture change data (names inferred). They are constants of the
 * file, like the extensions of the camera's, the centers' and the light's files in theirs, and not
 * literals in the functions: the original has them ahead of the type name "Task" and of the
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

TPjsEventActionScene::TPjsEventActionScene(Task *parent, int sceneId)
    : Task(parent), m_sceneId(sceneId), m_startFrame(0.0f), m_endFrame(0.0f), m_subFrame(0.0f),
      m_previousSubFrame(0.0f), m_asobiStartFrame(-1.0f), m_loadState(LOAD_STATE_START),
      m_archive(0), m_isVisible(false), m_bufferSize(0), m_allocationFailures(0), m_txd(0),
      m_textureChange(0) {
    m_name = s_name;
    m_isPaused = true;
    m_player.m_scene = this;
    m_object.m_scene = this;
    //! @bug m_asobi.m_scene is never set, and the list's constructor leaves it unset.
    //! LoadSceneEntries loads the "ASOBI" files into that list, whose FindOrCreateEntry passes
    //! m_scene to each new actor, and OnClumpLoaded reads the scene's m_textureChange once the
    //! actor's model has loaded. Builds without SHADOW_MATCHING set it as for the other two lists.
#ifndef SHADOW_MATCHING
    m_asobi.m_scene = this;
#endif
}

TPjsEventActionScene::~TPjsEventActionScene() {
    m_camera.Release();
    m_light.Release();
    m_player.Release();
    m_object.Release();
    m_asobi.Release();
    UnloadResources();
    fn_8005001C();
}

bool TPjsEventActionScene::StartLoadArchive() {
    if (m_loadState != LOAD_STATE_START) {
        return false;
    }
    char sceneLetter = m_sceneId + 'A';
    void *buffer = 0;
    char nextPath[0x40];
    sprintf(nextPath, "event\\event%04d_scene%c.one", s_eventId, sceneLetter + 1);
    sprintf(m_archivePath, "event\\event%04d_scene%c.one", s_eventId, sceneLetter);
    FileManager *files = FileManager::Instance();
    if (files->m_exists(nextPath)) {
        /* Size the buffer for the larger of this archive and the next scene's. */
        if (m_bufferSize == 0) {
            s32 size = FileManager::Instance()->GetFileSize(m_archivePath);
            s32 nextSize = FileManager::Instance()->GetFileSize(nextPath);
            if (size > nextSize) {
                m_bufferSize = size;
            } else {
                printf("[%s]次シーンのサイズで確保\n", m_archivePath);
                m_bufferSize = nextSize;
            }
            m_bufferSize = fn_8004E85C(m_bufferSize, 0x20);
        }
        SetMemoryAlignment(0x40);
        buffer = AllocateMemory(m_bufferSize, HEAP_ETC);
        ResetMemoryAlignment();
        if (buffer == 0) {
            m_allocationFailures++;
            if (m_allocationFailures < 30) {
                printf("[%s]わお、マロックできない\n", m_archivePath);
                return false;
            }
            buffer = AllocateMemory(m_bufferSize, HEAP_EVENT);
            if (buffer == 0) {
                return false;
            }
            printf("[%s]でも、がんばった\n", m_archivePath);
        }
    }
    m_archive = new TOneFile(0, 0);
    m_archive->LoadOneFileAsync(m_archivePath, OnArchiveLoaded, this, buffer, m_bufferSize);
    m_loadState = LOAD_STATE_LOADING_ONE;
    return true;
}

void TPjsEventActionScene::UnloadResources() {
    SetVisible(false);
    UnkManagerNode_80013BC4 *node = m_textureChange;
    if (node != 0) {
        TTextureChangeManagerSingleton::Instance()->ReleaseAdsFile(node);
        m_textureChange = 0;
    }
    if (m_txd != 0) {
        RasterCacheDestroyTexDictionary(m_txd);
    }
    if (m_archive != 0) {
        delete m_archive;
        m_archive = 0;
    }
}

void TPjsEventActionScene::OnArchiveLoaded(void *user) {
    static_cast<TPjsEventActionScene *>(user)->m_loadState = LOAD_STATE_LOAD_ONE_FINISH;
}

bool TPjsEventActionScene::LoadTextures() {
    if (m_loadState != LOAD_STATE_LOAD_ONE_FINISH || !m_archive->Exist()) {
        m_loadState = LOAD_STATE_ERROR;
        return false;
    }
    int i;
    bool hasTextures = false;
    int entryCount = m_archive->GetHeader()->entryCount;
    for (i = 2; i < entryCount + 2; i++) {
        if (IsTxdFile(m_archive->GetEntry(i)->name)) {
            m_archive->OneFileLoadTextureDictionay(i, OnTexturesLoaded, this);
            hasTextures = true;
        } else if (IsAdbFile(m_archive->GetEntry(i)->name)) {
            m_archive->OneFileLoadData(i, OnTextureChangeLoaded, this);
        }
    }
    if (!hasTextures) {
        m_loadState = LOAD_STATE_LOAD_TXD_FINISH;
        return true;
    }
    m_loadState = LOAD_STATE_LOADING_TXD;
    return true;
}

void TPjsEventActionScene::OnTexturesLoaded(void *data, void *user) {
    RwTexDictionary *dictionary = static_cast<RwTexDictionary *>(data);
    TPjsEventActionScene *scene = static_cast<TPjsEventActionScene *>(user);
    scene->m_txd = dictionary;
    scene->m_loadState = LOAD_STATE_LOAD_TXD_FINISH;
    if (dictionary != 0) {
        fn_80039618(Singleton<UnkObject_80014534, CreateStatic<UnkObject_80014534> >::Instance(),
                    dictionary, 6);
    }
}

void TPjsEventActionScene::OnTextureChangeLoaded(void *data, void *user) {
    static_cast<TPjsEventActionScene *>(user)->m_textureChange =
        TTextureChangeManagerSingleton::Instance()->EntryAdsFile(data);
}

bool TPjsEventActionScene::LoadSceneEntries() {
    if (m_loadState != LOAD_STATE_LOAD_TXD_FINISH || !m_archive->Exist()) {
        m_loadState = LOAD_STATE_ERROR;
        return false;
    }
    int i;
    int entryCount = m_archive->GetHeader()->entryCount;
    if (m_txd != 0) {
        RwTexDictionarySetCurrent(m_txd);
    }
    for (i = 2; i < entryCount + 2; i++) {
        if (IsTxdFile(m_archive->GetEntry(i)->name)) {
            continue;
        }
        if (IsSnbFile(m_archive->GetEntry(i)->name)) {
            m_camera.Load(m_archive, i);
        } else if (IsCenFile(m_archive->GetEntry(i)->name)) {
            m_center.Load(m_archive, i);
        } else if (IsSnnFile(m_archive->GetEntry(i)->name)) {
            m_light.Load(m_archive, i);
        } else if (IsEventPlayer(m_archive->GetEntry(i)->name)) {
            m_player.Load(m_archive, i);
        } else if (IsAsobiFile(m_archive->GetEntry(i)->name)) {
            m_asobi.Load(m_archive, i);
        } else {
            m_object.Load(m_archive, i);
        }
    }
    m_player.AttachFaceParts();
    m_loadState = LOAD_STATE_LOADING_SCENE;
    return true;
}

void TPjsEventActionScene::SetVisible(bool visible) {
    if (visible != m_isVisible) {
        m_object.SetVisible(visible);
        m_player.SetVisible(visible);
        if (m_asobiStartFrame >= 0.0f) {
            m_asobi.SetVisible(visible);
        } else {
            m_asobi.SetVisible(false);
        }
        m_isVisible = visible;
    }
}

void TPjsEventActionScene::Update(float dt) {
    if (m_loadState == LOAD_STATE_LOAD_SCENE_FINISH) {
        if (m_isPaused) {
            return;
        }
        float previous = s_totalFrame;
        if (s_isHalfRate) {
            s_totalFrame = 30.0f * dt + previous;
        } else {
            s_totalFrame = 60.0f * dt + previous;
        }
        /* Hold the frame before the end of the scene's camera motion. */
        if (s_holdsLastFrame && s_totalFrame >= m_camera.GetEndFrame()) {
            s_totalFrame = m_camera.GetEndFrame() - 1.0f;
        }
        m_subFrame = s_totalFrame - m_startFrame;
        if (m_subFrame < 0.0f) {
            m_subFrame = 0.0f;
        } else if ((Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                        ->GetElement(0)
                        .pressed &
                    1) == 1) {
            m_asobiStartFrame = m_subFrame;
        }
        SetTextureChangeTime(s_totalFrame);
        m_camera.SetFrame(s_totalFrame + dt);
        if (m_center.Update(s_totalFrame)) {
            m_light.SetFrame(s_totalFrame);
            m_player.Update(s_totalFrame);
            m_object.Update(s_totalFrame);
            m_asobi.Update(m_subFrame - m_asobiStartFrame);
            UnkManagerSingleton_80170D8C::Instance()->fn_80173CD4(m_sceneId, s_totalFrame,
                                                                  previous);
            Singleton<UnkFrameEffectPool_803284B4,
                      CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
                ->UpdateMatrices();
            m_previousSubFrame = m_subFrame;
        }
    } else {
        UpdateLoad();
    }
}

bool TPjsEventActionScene::IsFinished() {
    if (m_loadState == LOAD_STATE_LOAD_SCENE_FINISH) {
        if (m_isPaused) {
            return false;
        }
        if (m_camera.m_isFinished) {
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
        /* Wait until all parts of the scene and the event's script have loaded. */
        if (m_center.m_loadState == PjsEventCenter::LOAD_STATE_LOADING || m_object.IsLoading() ||
            m_camera.IsLoading() || m_light.IsLoading() || m_player.IsLoading() ||
            UnkManagerSingleton_80170D8C::Instance()->m_state ==
                UnkManager_80170D8C::STATE_LOADING ||
            m_asobi.IsLoading()) {
            break;
        }
        if (m_archive != 0) {
            if (m_archive->m_loadCount != 0) {
                break;
            }
            delete m_archive;
            m_archive = 0;
            s_isLoading = false;
        }
        m_loadState = LOAD_STATE_LOAD_SCENE_FINISH;
        m_endFrame = m_camera.GetEndFrame();
        break;
    case LOAD_STATE_NONE:
    case LOAD_STATE_LOADING_ONE:
    case LOAD_STATE_LOADING_TXD:
    case LOAD_STATE_LOAD_SCENE_FINISH:
        break;
    }
}

bool TPjsEventActionScene::IsAsobiFile(const char *name) {
    if (strstr(name, s_asobiTag) != 0) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::IsTxdFile(const char *name) {
    if (nFileName::CheckFileExt(name, s_txdExtension)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::IsSnbFile(const char *name) {
    if (nFileName::CheckFileExt(name, g_snbExtension)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::IsSnnFile(const char *name) {
    if (nFileName::CheckFileExt(name, g_snnExtension)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::IsCenFile(const char *name) {
    if (nFileName::CheckFileExt(name, g_cenExtension)) {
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
    for (u32 i = 0; i < PjsEventPlayerList::ENTRY_MAX; i++) {
        if (m_player.m_entries[i].actor != 0) {
            TPjsEventActionModelMotion::FrameRef found =
                m_player.m_entries[i].actor->FindFrame(frameId);
            if (found.frame != 0 && start) {
                Matrix34 matrix(ToMatrix34(&found.frame->modelling));
                LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, &matrix, effectId, 0);
            }
        }
    }
    for (u32 i = 0; i < PjsEventObjectList::ENTRY_MAX; i++) {
        if (m_object.m_entries[i].actor != 0) {
            TPjsEventActionModelMotion::FrameRef found =
                m_object.m_entries[i].actor->FindFrame(frameId);
            if (found.frame != 0 && start) {
                Matrix34 matrix(ToMatrix34(&found.frame->modelling));
                LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, &matrix, effectId, 0);
            }
        }
    }
}
