/* TPjsEventActionModelMotion (class name from the PS2 release, see the header): the actors of the
 * event scenes (USA (GUPE8P) 0x8016F67C..0x80170C58). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/TPjsEventActionModelMotion.h"
#include "Game/PjsEventPlayerList.h"
#include "Game/TPjsEventActionScene.h"
/* Matching workaround: nothing in this file uses the next header. The first copy of its class's
 * instance pointer (EventControl, USA (GUPE8P) 0x805EF294) stands directly behind this file's own
 * pointers, and the .sbss of Game/TPjsEventActionScene.cpp follows at the next multiple of 8
 * (0x805EF298), so this file includes the class (see Game/Singleton.h). Revisit if something shows
 * what it uses the class for. */
#include "Game/EventControl.h"
#include "Game/FrameEffectPool.h"
#include "Game/SetClumpWorld.h"
#include "Game/MotionSystem.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkObject_80051734.h"
#include "Game/TTextureChange.h"
#include "Game/TTextureChangeManager.h"
#include "Game/TOneFile.h"
#include "Game/TGameDefaultParam.h"
#include "Game/LandManager.h"
#include "Game/MotionUtility.h"
#include "Game/MotionBinding.h"
#include "Game/ClumpUtility.h"
#include "rw/rpworld.h"
#include "Game/EffectElement.h"
#include "Game/RpAtomicMCC.h"
#include "Game/AllocateMemory.h"
#include "Game/StageStatus.h"
#include "rw/rpdmorph.h"
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

TPjsEventActionModelMotion::TPjsEventActionModelMotion(const char *name,
                                                       TPjsEventActionScene *scene) {
    m_worldIndex = WORLD_O;
    m_name = name;
    m_isFirstUpdate = true;
    field_0xE2C = 0;
    m_opacity = 0.0f;
    m_scene = scene;
    m_isVisible = false;
    memset(&m_model, 0, sizeof(m_model));
    memset(&m_dmorph, 0, sizeof(m_dmorph));
    memset(&m_motion, 0, sizeof(m_motion));
    memset(&m_attachment, 0, sizeof(m_attachment));
    memset(m_clones, 0, sizeof(m_clones));
    m_motion.currentCut = -1;
    for (int i = 0; i < CLONE_MAX; i++) {
        m_clones[i].currentCut = -1;
    }
    memset(m_delayedCallbacks, 0, sizeof(m_delayedCallbacks));
}

TPjsEventActionModelMotion::~TPjsEventActionModelMotion() {
    Hide();
    ReleaseClones();
    ReleaseMotion();
    ReleaseDMorph();
    ReleaseClump();
    memset(&m_attachment, 0, sizeof(m_attachment));
}

void TPjsEventActionModelMotion::ReleaseClones() {
    for (int i = 1; i < CLONE_MAX; i++) {
        if (m_clones[i].motionBinding != 0) {
            delete m_clones[i].motionBinding;
        }
        /* The play work is destroyed in a loop over the cuts, but only the first step finds it. */
        for (int j = 0; j < CUT_MAX; j++) {
            if (m_clones[i].playWork != 0) {
                stMtnDestroyPlayWork(m_clones[i].playWork);
                m_clones[i].playWork = 0;
            }
        }
        if (m_clones[i].currentCut >= 0) {
            MotionResourceUnloadGroup(m_clones[i].motionId);
            m_clones[i].currentCut = -1;
        }
        for (int j = 0; j < CUT_MAX; j++) {
            if (m_clones[i].motionStates[j] == LOAD_STATE_LOADED &&
                m_clones[i].motionData[j] != 0) {
                FreeMemory(m_clones[i].motionData[j]);
                m_clones[i].motionData[j] = 0;
            }
        }
        if (m_clones[i].clump != 0) {
            RpWorld *world = RpClumpGetWorld(m_clones[i].clump);
            if (world != 0) {
                RpWorldRemoveClump(world, m_clones[i].clump);
            }
            RpClumpDestroy(m_clones[i].clump);
            m_clones[i].state = LOAD_STATE_NONE;
        }
    }
    memset(m_clones, 0, sizeof(m_clones));
}

void TPjsEventActionModelMotion::ReleaseMotion() {
    if (m_motion.motionBinding != 0) {
        delete m_motion.motionBinding;
    }
    if (m_motion.state == LOAD_STATE_LOADED) {
        /* A loop over the cuts as in ReleaseClones, where only the first step finds it. */
        for (int i = 0; i < CUT_MAX; i++) {
            if (m_motion.playWork != 0) {
                stMtnDestroyPlayWork(m_motion.playWork);
                m_motion.playWork = 0;
            }
        }
    }
    if (m_motion.currentCut >= 0) {
        MotionResourceUnloadGroup(m_motion.motionId);
        m_motion.currentCut = -1;
    }
    for (int i = 0; i < CUT_MAX; i++) {
        if (m_motion.motionStates[i] == LOAD_STATE_LOADED && m_motion.motionData[i] != 0) {
            FreeMemory(m_motion.motionData[i]);
            m_motion.motionData[i] = 0;
        }
    }
    memset(&m_motion, 0, sizeof(m_motion));
}

void TPjsEventActionModelMotion::ReleaseDMorph() {
    if (m_dmorph.animation != 0) {
        RpDMorphAnimationDestroy(m_dmorph.animation);
        m_dmorph.state = LOAD_STATE_NONE;
    }
    memset(&m_dmorph, 0, sizeof(m_dmorph));
}

void TPjsEventActionModelMotion::ReleaseClump() {
    if (m_model.clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_model.clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_model.clump);
        }
        RpClumpDestroy(m_model.clump);
        m_model.state = LOAD_STATE_NONE;
    }
    memset(&m_model, 0, sizeof(m_model));
}

bool TPjsEventActionModelMotion::LoadClump(TOneFile *archive, int index) {
    archive->OneFileLoadClump(index, OnClumpLoaded, this);
    m_model.state = LOAD_STATE_LOADING;
    SetWorldIndex(archive->GetEntry(index)->name);
    return true;
}

void TPjsEventActionModelMotion::OnClumpLoaded(void *data, void *user) {
    TPjsEventActionScene *scene;
    TPjsEventActionModelMotion *actor = static_cast<TPjsEventActionModelMotion *>(user);
    RpClump *clump = static_cast<RpClump *>(data);
    actor->m_model.clump = clump;
    actor->m_model.state = LOAD_STATE_LOADED;
    Relate(actor);
    scene = actor->m_scene;
    if (scene->m_textureChange != 0) {
        TTextureChangeManagerSingleton::Instance()->fn_8004F9E8(clump, scene->m_textureChange,
                                                                "Event", false, scene);
    }
    /* The world WORLD_AL draws the clump with the actor's opacity (0 to 1) as its alpha. */
    switch (actor->m_worldIndex) {
    case WORLD_AL:
        RwRGBA color;
        color.alpha = 255.0f * actor->m_opacity;
        color.red = 255;
        color.green = 255;
        color.blue = 255;
        SetClumpRenderColor(clump, &color);
        break;
    }
    ReduceClumpEnvMapCoefficients(clump);
}

bool TPjsEventActionModelMotion::LoadDMorph(TOneFile *archive, int index) {
    archive->OneFileLoadDeltaMorph(index, OnDMorphLoaded, this);
    m_dmorph.state = LOAD_STATE_LOADING;
    return true;
}

void TPjsEventActionModelMotion::OnDMorphLoaded(void *data, void *user) {
    TPjsEventActionModelMotion *actor = static_cast<TPjsEventActionModelMotion *>(user);
    actor->m_dmorph.animation = static_cast<RpDMorphAnimation *>(data);
    actor->m_dmorph.state = LOAD_STATE_LOADED;
    Relate(actor);
}

bool TPjsEventActionModelMotion::LoadMotion(TOneFile *archive, int index, int clone, int cut) {
    MotionRequest *request =
        static_cast<MotionRequest *>(AllocateMemory(sizeof(MotionRequest), HEAP_ETC));
    request->clone = &m_clones[clone];
    request->cut = cut;
    m_clones[clone].actor = this;
    m_clones[clone].number = clone;
    archive->OneFileLoadData(index, OnMotionLoaded, request);
    m_clones[clone].state = LOAD_STATE_LOADING;
    m_clones[clone].motionStates[cut] = LOAD_STATE_LOADING;
    strcpy(m_clones[clone].motionName, archive->GetEntry(index)->name);
    return true;
}

void TPjsEventActionModelMotion::AddDelayedCallback(TPjsEventActionModelMotion *actor, void *data,
                                                    void *user,
                                                    void (*function)(void *data, void *user)) {
    for (int i = 0; i < DELAYED_CALLBACK_MAX; i++) {
        if (actor->m_delayedCallbacks[i].data == 0) {
            actor->m_delayedCallbacks[i].data = data;
            actor->m_delayedCallbacks[i].user = user;
            actor->m_delayedCallbacks[i].function = function;
            return;
        }
    }
}

void TPjsEventActionModelMotion::OnMotionLoaded(void *data, void *user) {
    MotionRequest *request = static_cast<MotionRequest *>(user);
    Clone *clone = request->clone;
    TPjsEventActionModelMotion *actor = clone->actor;
    /* The motion is stored now as well: the original does not return here. */
    if (actor->m_motion.boneState != LOAD_STATE_LOADED) {
        AddDelayedCallback(actor, data, user, OnMotionLoaded);
    }
    if (clone->number == 0) {
        actor->m_motion.motionData[request->cut] = data;
        actor->m_motion.motionStates[request->cut] = LOAD_STATE_LOADED;
        actor->m_clones[0].state = LOAD_STATE_NONE;
        actor->m_clones[0].motionStates[0] = LOAD_STATE_LOADED;
    } else {
        actor->m_clones[clone->number].motionData[request->cut] = data;
        actor->m_clones[clone->number].motionStates[request->cut] = LOAD_STATE_LOADED;
    }
    //! @bug The request is freed here although the call that AddDelayedCallback stores still points
    //! to it, so the repeated call reads freed memory and frees it a second time.
    FreeMemory(request);
    CreateMotionWorks(actor);
}

bool TPjsEventActionModelMotion::LoadBone(TOneFile *archive, int index) {
    archive->OneFileLoadData(index, OnBoneLoaded, this);
    m_motion.state = LOAD_STATE_LOADING;
    m_motion.boneState = LOAD_STATE_LOADING;
    return true;
}

UnkPackList_801702E4::~UnkPackList_801702E4() {}

void TPjsEventActionModelMotion::OnBoneLoaded(void *data, void *user) {
    TPjsEventActionModelMotion *actor = static_cast<TPjsEventActionModelMotion *>(user);
    actor->m_motion.boneData = static_cast<PackEntry *>(data);
    actor->m_motion.boneState = LOAD_STATE_LOADED;
    actor->m_motion.boneId =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->Add(
            actor->m_motion.boneData);
    CreateMotionWorks(actor);
}

void TPjsEventActionModelMotion::CreateMotionWorks(TPjsEventActionModelMotion *actor) {
    if (actor->m_motion.boneState == LOAD_STATE_LOADED) {
        MotionSystem::Instance()->SetMemoryHeap(HEAP_EVENT);
        if (actor->m_motion.playWork == 0 && actor->m_motion.boneState == LOAD_STATE_LOADED) {
            actor->m_motion.playWork = stMtnCreatePlayWork(actor->m_motion.boneId, 1);
            stMtnControlWorkFlag(actor->m_motion.playWork, 0, 15, ST_MTN_FLAG_CTRL_SET);
        }
        for (int i = 1; i < CLONE_MAX; i++) {
            if (actor->m_clones[i].playWork == 0 &&
                actor->m_clones[i].motionStates[0] == LOAD_STATE_LOADED) {
                actor->m_clones[i].playWork = stMtnCreatePlayWork(actor->m_motion.boneId, 1);
                stMtnControlWorkFlag(actor->m_clones[i].playWork, 0, 15, ST_MTN_FLAG_CTRL_SET);
            }
        }
        MotionSystem::Instance()->SetMemoryHeap(HEAP_ETC);
    }
    Relate(actor);
}

/* Starts animation on each atomic of clump when both are non-null.
 * Matching workaround: inferred inline helper (name and form inferred). At both uses the original
 * loads the animation before it tests the clump, as an inline call evaluates its arguments first;
 * revisit when the original name or another caller is found. */
inline void StartMorph(RpClump *clump, RpDMorphAnimation *animation) {
    if (clump != 0 && animation != 0) {
        RpClumpForAllAtomics(clump, TPjsEventActionModelMotion::SetAtomicMorphAnimation, animation);
    }
}

void TPjsEventActionModelMotion::Relate(TPjsEventActionModelMotion *actor) {
    if (actor->m_motion.motionBinding == 0 && actor->m_model.state == LOAD_STATE_LOADED &&
        actor->m_motion.playWork != 0) {
        actor->m_motion.motionBinding =
            new MotionBinding(actor->m_model.clump, actor->m_motion.playWork);
    }
    if (!actor->m_dmorph.isStarted && actor->m_model.state == LOAD_STATE_LOADED &&
        actor->m_dmorph.state == LOAD_STATE_LOADED) {
        actor->m_dmorph.atomic = objRpClumpGetAtomic(actor->m_model.clump, 0);
        StartMorph(actor->m_model.clump, actor->m_dmorph.animation);
        actor->m_dmorph.isStarted = true;
    }
    if (actor->m_model.state == LOAD_STATE_LOADED) {
        for (int i = 1; i < CLONE_MAX; i++) {
            if (actor->m_clones[i].playWork != 0 && actor->m_clones[i].motionBinding == 0) {
                actor->m_clones[i].clump = RpClumpClone(actor->m_model.clump);
                actor->m_clones[i].motionBinding =
                    new MotionBinding(actor->m_clones[i].clump, actor->m_clones[i].playWork);
            }
        }
    }
}

bool TPjsEventActionModelMotion::IsLoading() {
    bool loading = false;
    bool busy;
    for (int i = 0; i < CUT_MAX; i++) {
        /* The second test is redundant; the original makes both comparisons. */
        if (m_motion.motionStates[i] == LOAD_STATE_LOADING &&
            m_motion.motionStates[i] != LOAD_STATE_NONE) {
            loading = true;
        }
    }
    if (!loading) {
        m_motion.state = LOAD_STATE_LOADED;
    }
    for (int i = 1; i < CLONE_MAX; i++) {
        int empty = 0;
        busy = false;
        for (int j = 0; j < CUT_MAX; j++) {
            if (m_clones[i].motionStates[j] == LOAD_STATE_NONE) {
                empty++;
            } else if (m_clones[i].motionStates[j] == LOAD_STATE_LOADING) {
                m_motion.state = LOAD_STATE_LOADING;
                busy = true;
            }
        }
        if (m_clones[i].playWork != 0 &&
            (m_clones[i].motionBinding == 0 || m_clones[i].clump == 0)) {
            busy = true;
        }
        if (empty != CUT_MAX && !busy) {
            m_clones[i].state = LOAD_STATE_LOADED;
        }
    }
    if (m_model.state == LOAD_STATE_LOADING || m_dmorph.state == LOAD_STATE_LOADING ||
        m_motion.state == LOAD_STATE_LOADING) {
        return true;
    }
    for (int i = 0; i < CLONE_MAX; i++) {
        if (m_clones[i].state == LOAD_STATE_LOADING) {
            return true;
        }
    }
    return false;
}

void TPjsEventActionModelMotion::SwitchMotions() {
    if (m_motion.playWork != 0 && m_motion.currentCut != TPjsEventActionData::s_cut) {
        if (m_motion.motionData[TPjsEventActionData::s_cut] != 0) {
            s32 motionId = MotionResourceLoadItem(m_motion.motionData[TPjsEventActionData::s_cut],
                                                  m_name, FreeMemory, 0);
            if (m_motion.currentCut >= 0) {
                MotionResourceUnloadGroup(m_motion.motionId);
                m_motion.currentCut = -1;
            }
            m_motion.motionId = motionId;
        }
        m_motion.motionData[TPjsEventActionData::s_cut] = 0;
        m_motion.currentCut = TPjsEventActionData::s_cut;
        stMtnSetPositionAndRotation(m_motion.playWork, &TPjsEventActionData::s_totalCenter, 0, 0);
        stMtnRequestSingleMotion(m_motion.playWork, m_motion.motionId);
    }
    for (int i = 1; i < CLONE_MAX; i++) {
        if (m_clones[i].clump != 0 && m_clones[i].playWork != 0 &&
            m_clones[i].currentCut != TPjsEventActionData::s_cut) {
            if (m_clones[i].motionId >= 0) {
                MotionResourceUnloadGroup(m_clones[i].motionId);
                m_clones[i].motionId = -1;
            }
            m_clones[i].motionId =
                MotionResourceLoadItem(m_clones[i].motionData[TPjsEventActionData::s_cut],
                                       m_clones[i].motionName, FreeMemory, 0);
            m_clones[i].motionData[TPjsEventActionData::s_cut] = 0;
            m_clones[i].currentCut = TPjsEventActionData::s_cut;
            stMtnSetPositionAndRotation(m_clones[i].playWork, &TPjsEventActionData::s_totalCenter,
                                        0, 0);
            stMtnRequestSingleMotion(m_clones[i].playWork, m_clones[i].motionId);
        }
    }
}

void TPjsEventActionModelMotion::RunDelayedCallback() {
    for (int i = 0; i < DELAYED_CALLBACK_MAX; i++) {
        if (m_delayedCallbacks[i].data != 0) {
            m_delayedCallbacks[i].function(m_delayedCallbacks[i].data, m_delayedCallbacks[i].user);
            m_delayedCallbacks[i].data = 0;
            return;
        }
    }
}

void TPjsEventActionModelMotion::Update(float from, float to) {
    if (IsLoading()) {
        RunDelayedCallback();
        return;
    }

    SwitchMotions();
    if (m_dmorph.animation != 0) {
        /* The first update starts the morph; later ones advance it by the elapsed frames. */
        if (!m_isFirstUpdate) {
            float seconds = (to - from) / 30.0f;
            if (m_model.clump != 0) {
                RpClumpForAllAtomics(m_model.clump, AddAtomicMorphTime, &seconds);
            }
        } else {
            StartMorph(m_model.clump, m_dmorph.animation);
        }
        if (IsEventPlayer(m_name)) {
            if (m_motion.playWork != 0) {
                MotionTransform *transform = GetAttachTransform();
                if (transform != 0) {
                    stMtnSetMatrix(m_motion.playWork, &transform->matrix);
                }
            } else {
                RwMatrix matrix;
                if (GetAttachMatrix(&matrix)) {
                    RwFrame *frame = static_cast<RwFrame *>(m_model.clump->object.parent);
                    RwMatrixTransform(&frame->modelling, &matrix, rwCOMBINEREPLACE);
                    RwFrameUpdateObjects(static_cast<RwFrame *>(m_model.clump->object.parent));
                }
            }
        } else {
            RwFrameTranslate(static_cast<RwFrame *>(m_model.clump->object.parent),
                             &TPjsEventActionData::s_basePosition, rwCOMBINEREPLACE);
        }
    }

    if (m_motion.playWork != 0) {
        stMtnRequestCurrentFrame(m_motion.playWork, 0, to);
        stMtnUpdatePlayWork(m_motion.playWork);
        if (m_motion.motionBinding != 0) {
            m_motion.motionBinding->Update();
        }
    }
    if (m_motion.playWork == 0 && m_dmorph.animation == 0) {
        RwFrameTranslate(static_cast<RwFrame *>(m_model.clump->object.parent),
                         &TPjsEventActionData::s_basePosition, rwCOMBINEREPLACE);
    }
    for (int i = 1; i < CLONE_MAX; i++) {
        if (m_clones[i].clump != 0 && m_clones[i].playWork != 0) {
            stMtnRequestCurrentFrame(m_clones[i].playWork, 0, to);
            stMtnUpdatePlayWork(m_clones[i].playWork);
            m_clones[i].motionBinding->Update();
        }
    }
    m_isFirstUpdate = false;
}

void TPjsEventActionModelMotion::SetWorldIndex(const char *name) {
    if (IsEventPlayer(name)) {
        m_worldIndex = WORLD_OL;
        return;
    }
    for (int i = 0; i < WORLD_COUNT; i++) {
        char tag[0x10];
        strcpy(tag, LandManager::Instance()->s_worldTable[i].tag);
        for (int j = 0; j < 8; j++) {
            if (tag[j] == '_') {
                tag[j] = '!';
            }
        }
        if (strstr(name, tag) != 0) {
            m_worldIndex = static_cast<WorldIndex>(i);
            return;
        }
    }
    m_worldIndex = WORLD_O;
}

bool TPjsEventActionModelMotion::Show() {
    bool shown = false;
    m_isVisible = true;
    if (m_model.clump != 0) {
        SetClumpWorld(LandManager::Instance()->GetWorld(m_worldIndex), m_model.clump);
        shown = true;
        Singleton<UnkFrameEffectPool_803284B4,
                  CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
            ->AttachEffects(m_model.clump);
    }
    for (int i = 1; i < CLONE_MAX; i++) {
        if (m_clones[i].clump != 0) {
            SetClumpWorld(LandManager::Instance()->GetWorld(m_worldIndex), m_clones[i].clump);
            shown = true;
            Singleton<UnkFrameEffectPool_803284B4,
                      CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
                ->AttachEffects(m_clones[i].clump);
        }
    }
    return shown;
}

bool TPjsEventActionModelMotion::Hide() {
    m_isVisible = false;
    if (m_motion.clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_motion.clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_motion.clump);
        }
    }
    /* Set again after each clone is removed, so the result is always true. */
    bool removed = true;
    for (int i = 1; i < CLONE_MAX; i++) {
        if (m_clones[i].clump != 0) {
            RpWorld *world = RpClumpGetWorld(m_clones[i].clump);
            if (world != 0) {
                RpWorldRemoveClump(world, m_clones[i].clump);
                removed = true;
            }
        }
    }
    return removed;
}

void TPjsEventActionModelMotion::AttachTo(TPjsEventActionModelMotion *target, u32 nodeId) {
    if (target != 0) {
        m_attachment.target = target;
        m_attachment.nodeId = nodeId;
        m_attachment.field_0x8 = 0;
        m_attachment.isAttached = true;
    }
}

bool TPjsEventActionModelMotion::GetAttachMatrix(RwMatrix *matrix) {
    MotionTransform *transform = GetAttachTransform();
    if (transform != 0) {
        MotionMatrixToRwMatrix(matrix, &transform->matrix);
        return true;
    }
    return false;
}

RpAtomic *TPjsEventActionModelMotion::SetAtomicMorphAnimation(RpAtomic *atomic, void *data) {
    RpDMorphAtomicSetAnimation(atomic, static_cast<RpDMorphAnimation *>(data));
    return atomic;
}

RpAtomic *TPjsEventActionModelMotion::AddAtomicMorphTime(RpAtomic *atomic, void *data) {
    RpDMorphAtomicAddTime(atomic, *static_cast<float *>(data));
    return atomic;
}

TPjsEventActionModelMotion::FrameRef TPjsEventActionModelMotion::FindFrame(int id) {
    FrameRef result;
    memset(&result, 0, sizeof(result));
    if (m_model.clump != 0) {
        result.frame = nRenderWare::SearchFrameFromFrameID(
            static_cast<RwFrame *>(m_model.clump->object.parent), id);
    }
    return result;
}

/* Matching workaround: stands in for a function that the linker removed. The literal 0.0f (USA
 * (GUPE8P) 0x805F4C10) is the first of this file's constants, ahead of Update's 30.0f, but only the
 * constructor uses it. The compiler collects the constants while it generates the functions, a
 * file's last function first, so a function behind Update used 0.0f before the constructor did. The
 * PS2 release (SLUS-21261) has one more function there, the one that draws the model (0x2FC870, see
 * the header), but that one has no 0.0f. What the removed function did with the value is not known.
 * Revisit if a build that keeps it turns up. */
void UnkDeadStripped_8016F67C(TPjsEventActionModelMotion *actor) {
    actor->m_opacity = 0.0f;
}
