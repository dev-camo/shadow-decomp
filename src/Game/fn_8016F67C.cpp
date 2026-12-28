/* The event actor (UnkActor_80170A9C): its model, motions, morphs and clones (USA (GUPE8P)
 * 0x8016F67C..0x80170C58; original file name unknown). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). Function names are placeholders
 * unless stated. */
#include "Game/TPjsEventActionModelMotion.h"
#include "Game/PjsEventPlayerList.h"
#include "Game/TPjsEventActionScene.h"
/* Matching workaround: nothing in this file uses the next header. The first copy of its class's
 * instance pointer (UnkObject_801723E0, USA (GUPE8P) 0x805EF294) stands directly behind this file's
 * own pointers, and the .sbss of Game/TPjsEventActionScene.cpp follows at the next multiple of 8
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

UnkActor_80170A9C::UnkActor_80170A9C(const char *name, TPjsEventActionScene *owner) {
    m_worldIndex = WORLD_O;
    field_0xE24 = name;
    field_0xE28 = true;
    field_0xE2C = 0;
    field_0xE30 = 0.0f;
    field_0xE34 = owner;
    field_0xE38 = false;
    memset(&m_clump, 0, 8);
    memset(&m_dmorph, 0, sizeof(m_dmorph));
    memset(&field_0x20, 0, sizeof(field_0x20));
    memset(&field_0xA4, 0, 0x10);
    memset(m_clones, 0, sizeof(m_clones));
    field_0x20.field_0x80 = -1;
    for (int i = 0; i < 20; i++) {
        m_clones[i].field_0xA8 = -1;
    }
    memset(m_delayedCallbacks, 0, sizeof(m_delayedCallbacks));
}

UnkActor_80170A9C::~UnkActor_80170A9C() {
    fn_8016F7F4();
    fn_8017079C();
    ReleaseMotion();
    if (m_dmorph.animation != 0) {
        RpDMorphAnimationDestroy(m_dmorph.animation);
        m_dmorph.state = 0;
    }
    memset(&m_dmorph, 0, sizeof(m_dmorph));
    if (m_clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clumpState = 0;
    }
    memset(&m_clump, 0, 8);
    memset(&field_0xA4, 0, 0x10);
}

void UnkActor_80170A9C::fn_8017079C() {
    for (int i = 1; i < 20; i++) {
        if (m_clones[i].motionBinding != 0) {
            delete m_clones[i].motionBinding;
        }
        /* The control is released inside a 12-step loop; only the first step finds it set. */
        for (int j = 0; j < 12; j++) {
            if (m_clones[i].field_0x3C != 0) {
                stMtnDestroyPlayWork(m_clones[i].field_0x3C);
                m_clones[i].field_0x3C = 0;
            }
        }
        if (m_clones[i].field_0xA8 >= 0) {
            MotionResourceUnloadGroup(m_clones[i].field_0xA4);
            m_clones[i].field_0xA8 = -1;
        }
        for (int j = 0; j < 12; j++) {
            if (m_clones[i].field_0x74[j] == 2 && m_clones[i].field_0x44[j] != 0) {
                FreeMemory(m_clones[i].field_0x44[j]);
                m_clones[i].field_0x44[j] = 0;
            }
        }
        if (m_clones[i].field_0x8 != 0) {
            RpWorld *world = RpClumpGetWorld(m_clones[i].field_0x8);
            if (world != 0) {
                RpWorldRemoveClump(world, m_clones[i].field_0x8);
            }
            RpClumpDestroy(m_clones[i].field_0x8);
            m_clones[i].field_0xC = 0;
        }
    }
    memset(m_clones, 0, sizeof(m_clones));
}

void UnkActor_80170A9C::ReleaseMotion() {
    if (field_0x20.motionBinding != 0) {
        delete field_0x20.motionBinding;
    }
    if (field_0x20.field_0x8 == 2) {
        /* As in fn_8017079C, a 12-step loop where only the first step finds the control. */
        for (int i = 0; i < 12; i++) {
            if (field_0x20.field_0x0 != 0) {
                stMtnDestroyPlayWork(field_0x20.field_0x0);
                field_0x20.field_0x0 = 0;
            }
        }
    }
    if (field_0x20.field_0x80 >= 0) {
        MotionResourceUnloadGroup(field_0x20.field_0x7C);
        field_0x20.field_0x80 = -1;
    }
    for (int i = 0; i < 12; i++) {
        if (field_0x20.field_0x4C[i] == 2 && field_0x20.field_0x1C[i] != 0) {
            FreeMemory(field_0x20.field_0x1C[i]);
            field_0x20.field_0x1C[i] = 0;
        }
    }
    memset(&field_0x20, 0, sizeof(field_0x20));
}

int UnkActor_80170A9C::fn_80170730(TOneFile *archive, int index) {
    archive->OneFileLoadClump(index, reinterpret_cast<OneFileCallback>(fn_8017066C), this);
    m_clumpState = 1;
    GetEventWorldIndex(&m_worldIndex, archive->GetEntry(index)->name);
    return 1;
}

void fn_8017066C(RpClump *clump, UnkActor_80170A9C *actor) {
    actor->m_clump = clump;
    actor->m_clumpState = 2;
    actor->fn_8017000C();
    TPjsEventActionScene *owner = actor->field_0xE34;
    if (owner->field_0x1C58 != 0) {
        TTextureChangeManagerSingleton::Instance()->fn_8004F9E8(clump, owner->field_0x1C58, "Event",
                                                                false, owner);
    }
    /* The world WORLD_AL draws the clump with the actor's opacity (0 to 1) as its alpha. */
    switch (actor->m_worldIndex) {
    case WORLD_AL:
        RwRGBA color;
        color.alpha = 255.0f * actor->field_0xE30;
        color.red = 255;
        color.green = 255;
        color.blue = 255;
        SetClumpRenderColor(clump, &color);
        break;
    }
    ReduceClumpEnvMapCoefficients(clump);
}

int UnkActor_80170A9C::fn_8017061C(TOneFile *archive, int index) {
    archive->OneFileLoadDeltaMorph(index, reinterpret_cast<OneFileCallback>(fn_801705EC), this);
    m_dmorph.state = 1;
    return 1;
}

void fn_801705EC(RpDMorphAnimation *animation, UnkActor_80170A9C *actor) {
    actor->m_dmorph.animation = animation;
    actor->m_dmorph.state = 2;
    actor->fn_8017000C();
}

int UnkActor_80170A9C::fn_80170540(TOneFile *archive, int index, int clone, int cut) {
    UnkCloneLoad_80170540 *request = static_cast<UnkCloneLoad_80170540 *>(
        AllocateMemory(sizeof(UnkCloneLoad_80170540), HEAP_ETC));
    request->field_0x0 = &m_clones[clone];
    request->field_0x4 = cut;
    m_clones[clone].field_0x0 = this;
    m_clones[clone].field_0x4 = clone;
    archive->OneFileLoadData(index, fn_80170440, request);
    m_clones[clone].field_0xC = 1;
    m_clones[clone].field_0x74[cut] = 1;
    strcpy(m_clones[clone].field_0x10, archive->GetEntry(index)->name);
    return 1;
}

void fn_80170440(void *data, void *user) {
    UnkCloneLoad_80170540 *request = static_cast<UnkCloneLoad_80170540 *>(user);
    UnkActorClone_80170A9C *clone = request->field_0x0;
    UnkActor_80170A9C *actor = clone->field_0x0;
    /* While the actor's motion is still loading, the call is also queued to run again from
     * fn_8016FAAC; the data is stored now as well (the original does not return here). */
    if (actor->field_0x20.field_0x18 != 2) {
        for (int i = 0; i < 32; i++) {
            if (actor->m_delayedCallbacks[i].field_0x0 == 0) {
                actor->m_delayedCallbacks[i].field_0x0 = data;
                actor->m_delayedCallbacks[i].field_0x4 = user;
                actor->m_delayedCallbacks[i].field_0x8 = fn_80170440;
                break;
            }
        }
    }
    if (clone->field_0x4 == 0) {
        actor->field_0x20.field_0x1C[request->field_0x4] = data;
        actor->field_0x20.field_0x4C[request->field_0x4] = 2;
        actor->m_clones[0].field_0xC = 0;
        actor->m_clones[0].field_0x74[0] = 2;
    } else {
        actor->m_clones[clone->field_0x4].field_0x44[request->field_0x4] = data;
        actor->m_clones[clone->field_0x4].field_0x74[request->field_0x4] = 2;
    }
    //! @bug When the call was queued above, the queued entry still points to request, which is
    //! freed here, so the later replay from fn_8016FAAC reads freed memory.
    FreeMemory(request);
    actor->fn_8017014C();
}

int UnkActor_80170A9C::fn_801703EC(TOneFile *archive, int index) {
    archive->OneFileLoadData(index, reinterpret_cast<OneFileCallback>(fn_80170298), this);
    field_0x20.field_0x8 = 1;
    field_0x20.field_0x18 = 1;
    return 1;
}

UnkPackList_801702E4::~UnkPackList_801702E4() {}

void fn_80170298(PackEntry *motions, UnkActor_80170A9C *actor) {
    actor->field_0x20.field_0x10 = motions;
    actor->field_0x20.field_0x18 = 2;
    actor->field_0x20.field_0x14 =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->Add(
            actor->field_0x20.field_0x10);
    actor->fn_8017014C();
}

void UnkActor_80170A9C::fn_8017014C() {
    if (field_0x20.field_0x18 == 2) {
        MotionSystem::Instance()->SetMemoryHeap(HEAP_EVENT);
        if (field_0x20.field_0x0 == 0 && field_0x20.field_0x18 == 2) {
            field_0x20.field_0x0 = stMtnCreatePlayWork(field_0x20.field_0x14, 1);
            stMtnControlWorkFlag(field_0x20.field_0x0, 0, 15, ST_MTN_FLAG_CTRL_SET);
        }
        for (int i = 1; i < 20; i++) {
            if (m_clones[i].field_0x3C == 0 && m_clones[i].field_0x74[0] == 2) {
                m_clones[i].field_0x3C = stMtnCreatePlayWork(field_0x20.field_0x14, 1);
                stMtnControlWorkFlag(m_clones[i].field_0x3C, 0, 15, ST_MTN_FLAG_CTRL_SET);
            }
        }
        MotionSystem::Instance()->SetMemoryHeap(HEAP_ETC);
    }
    fn_8017000C();
}

/* Starts animation on each atomic of clump when both are non-null.
 * Matching workaround: inferred inline helper (name and form inferred). At both uses the original
 * loads the animation before it tests the clump, as an inline call evaluates its arguments first;
 * revisit when the original name or another caller is found. */
inline void StartMorph(RpClump *clump, RpDMorphAnimation *animation) {
    if (clump != 0 && animation != 0) {
        RpClumpForAllAtomics(clump, fn_8016F70C, animation);
    }
}

void UnkActor_80170A9C::fn_8017000C() {
    if (field_0x20.motionBinding == 0 && m_clumpState == 2 && field_0x20.field_0x0 != 0) {
        field_0x20.motionBinding = new MotionBinding(m_clump, field_0x20.field_0x0);
    }
    if (!m_dmorph.field_0xC && m_clumpState == 2 && m_dmorph.state == 2) {
        m_dmorph.field_0x8 = objRpClumpGetAtomic(m_clump, 0);
        StartMorph(m_clump, m_dmorph.animation);
        m_dmorph.field_0xC = true;
    }
    if (m_clumpState == 2) {
        for (int i = 1; i < 20; i++) {
            if (m_clones[i].field_0x3C != 0 && m_clones[i].motionBinding == 0) {
                m_clones[i].field_0x8 = RpClumpClone(m_clump);
                m_clones[i].motionBinding =
                    new MotionBinding(m_clones[i].field_0x8, m_clones[i].field_0x3C);
            }
        }
    }
}

bool UnkActor_80170A9C::fn_8016FEC4() {
    bool loading = false;
    bool busy;
    for (int i = 0; i < 12; i++) {
        /* The second test is redundant; the original makes both comparisons. */
        if (field_0x20.field_0x4C[i] == 1 && field_0x20.field_0x4C[i] != 0) {
            loading = true;
        }
    }
    if (!loading) {
        field_0x20.field_0x8 = 2;
    }
    for (int i = 1; i < 20; i++) {
        int empty = 0;
        busy = false;
        for (int j = 0; j < 12; j++) {
            if (m_clones[i].field_0x74[j] == 0) {
                empty++;
            } else if (m_clones[i].field_0x74[j] == 1) {
                field_0x20.field_0x8 = 1;
                busy = true;
            }
        }
        if (m_clones[i].field_0x3C != 0 &&
            (m_clones[i].motionBinding == 0 || m_clones[i].field_0x8 == 0)) {
            busy = true;
        }
        if (empty != 12 && !busy) {
            m_clones[i].field_0xC = 2;
        }
    }
    if (m_clumpState == 1 || m_dmorph.state == 1 || field_0x20.field_0x8 == 1) {
        return true;
    }
    for (int i = 0; i < 20; i++) {
        if (m_clones[i].field_0xC == 1) {
            return true;
        }
    }
    return false;
}

void UnkActor_80170A9C::SwitchMotions() {
    if (field_0x20.field_0x0 != 0 && field_0x20.field_0x80 != TPjsEventActionData::s_keyIndex) {
        if (field_0x20.field_0x1C[TPjsEventActionData::s_keyIndex] != 0) {
            s32 motionId = MotionResourceLoadItem(
                field_0x20.field_0x1C[TPjsEventActionData::s_keyIndex], field_0xE24, FreeMemory, 0);
            if (field_0x20.field_0x80 >= 0) {
                MotionResourceUnloadGroup(field_0x20.field_0x7C);
                field_0x20.field_0x80 = -1;
            }
            field_0x20.field_0x7C = motionId;
        }
        field_0x20.field_0x1C[TPjsEventActionData::s_keyIndex] = 0;
        field_0x20.field_0x80 = TPjsEventActionData::s_keyIndex;
        stMtnSetPositionAndRotation(field_0x20.field_0x0, &TPjsEventActionData::s_position, 0, 0);
        stMtnRequestSingleMotion(field_0x20.field_0x0, field_0x20.field_0x7C);
    }
    for (int i = 1; i < 20; i++) {
        if (m_clones[i].field_0x8 != 0 && m_clones[i].field_0x3C != 0 &&
            m_clones[i].field_0xA8 != TPjsEventActionData::s_keyIndex) {
            if (m_clones[i].field_0xA4 >= 0) {
                MotionResourceUnloadGroup(m_clones[i].field_0xA4);
                m_clones[i].field_0xA4 = -1;
            }
            m_clones[i].field_0xA4 =
                MotionResourceLoadItem(m_clones[i].field_0x44[TPjsEventActionData::s_keyIndex],
                                       m_clones[i].field_0x10, FreeMemory, 0);
            m_clones[i].field_0x44[TPjsEventActionData::s_keyIndex] = 0;
            m_clones[i].field_0xA8 = TPjsEventActionData::s_keyIndex;
            stMtnSetPositionAndRotation(m_clones[i].field_0x3C, &TPjsEventActionData::s_position, 0,
                                        0);
            stMtnRequestSingleMotion(m_clones[i].field_0x3C, m_clones[i].field_0xA4);
        }
    }
}

void UnkActor_80170A9C::fn_8016FAAC(float from, float to) {
    if (fn_8016FEC4()) {
        for (int i = 0; i < 32; i++) {
            if (m_delayedCallbacks[i].field_0x0 != 0) {
                m_delayedCallbacks[i].field_0x8(m_delayedCallbacks[i].field_0x0,
                                                m_delayedCallbacks[i].field_0x4);
                m_delayedCallbacks[i].field_0x0 = 0;
                return;
            }
        }
        return;
    }

    SwitchMotions();
    if (m_dmorph.animation != 0) {
        /* The first update starts the morph; later ones advance it by the elapsed frames. */
        if (!field_0xE28) {
            float frames = (to - from) / 30.0f;
            if (m_clump != 0) {
                RpClumpForAllAtomics(m_clump, fn_8016F6D8, &frames);
            }
        } else {
            StartMorph(m_clump, m_dmorph.animation);
        }
        if (fn_80172EB8(field_0xE24)) {
            if (field_0x20.field_0x0 != 0) {
                MotionTransform *transform = GetAttachTransform();
                if (transform != 0) {
                    stMtnSetMatrix(field_0x20.field_0x0, &transform->matrix);
                }
            } else {
                RwMatrix matrix;
                if (fn_8016F73C(&matrix)) {
                    RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);
                    RwMatrixTransform(&frame->modelling, &matrix, rwCOMBINEREPLACE);
                    RwFrameUpdateObjects(static_cast<RwFrame *>(m_clump->object.parent));
                }
            }
        } else {
            RwFrameTranslate(static_cast<RwFrame *>(m_clump->object.parent),
                             &TPjsEventActionData::s_basePosition, rwCOMBINEREPLACE);
        }
    }

    if (field_0x20.field_0x0 != 0) {
        stMtnRequestCurrentFrame(field_0x20.field_0x0, 0, to);
        stMtnUpdatePlayWork(field_0x20.field_0x0);
        if (field_0x20.motionBinding != 0) {
            field_0x20.motionBinding->Update();
        }
    }
    if (field_0x20.field_0x0 == 0 && m_dmorph.animation == 0) {
        RwFrameTranslate(static_cast<RwFrame *>(m_clump->object.parent),
                         &TPjsEventActionData::s_basePosition, rwCOMBINEREPLACE);
    }
    for (int i = 1; i < 20; i++) {
        if (m_clones[i].field_0x8 != 0 && m_clones[i].field_0x3C != 0) {
            stMtnRequestCurrentFrame(m_clones[i].field_0x3C, 0, to);
            stMtnUpdatePlayWork(m_clones[i].field_0x3C);
            m_clones[i].motionBinding->Update();
        }
    }
    field_0xE28 = false;
}

/* Stores in *world the entry of the world table whose tag (with '!' for '_') name contains:
 * WORLD_OL when fn_80172EB8 accepts the name, WORLD_O when no tag matches. */
void GetEventWorldIndex(WorldIndex *world, const char *name) {
    if (fn_80172EB8(name)) {
        *world = WORLD_OL;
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
            *world = static_cast<WorldIndex>(i);
            return;
        }
    }
    *world = WORLD_O;
}

bool UnkActor_80170A9C::fn_8016F88C() {
    bool attached = false;
    field_0xE38 = true;
    if (m_clump != 0) {
        SetClumpWorld(LandManager::Instance()->GetWorld(m_worldIndex), m_clump);
        attached = true;
        Singleton<UnkFrameEffectPool_803284B4,
                  CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
            ->AttachEffects(m_clump);
    }
    for (int i = 1; i < 20; i++) {
        if (m_clones[i].field_0x8 != 0) {
            SetClumpWorld(LandManager::Instance()->GetWorld(m_worldIndex), m_clones[i].field_0x8);
            attached = true;
            Singleton<UnkFrameEffectPool_803284B4,
                      CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
                ->AttachEffects(m_clones[i].field_0x8);
        }
    }
    return attached;
}

bool UnkActor_80170A9C::fn_8016F7F4() {
    field_0xE38 = false;
    if (field_0x20.field_0xC != 0) {
        RpWorld *world = RpClumpGetWorld(field_0x20.field_0xC);
        if (world != 0) {
            RpWorldRemoveClump(world, field_0x20.field_0xC);
        }
    }
    /* Set again after each clone is removed, so the result is always true. */
    bool removed = true;
    for (int i = 1; i < 20; i++) {
        if (m_clones[i].field_0x8 != 0) {
            RpWorld *world = RpClumpGetWorld(m_clones[i].field_0x8);
            if (world != 0) {
                RpWorldRemoveClump(world, m_clones[i].field_0x8);
                removed = true;
            }
        }
    }
    return removed;
}

void UnkActor_80170A9C::fn_8016F7D0(UnkActor_80170A9C *target, u32 nodeId) {
    if (target != 0) {
        field_0xA4 = target;
        field_0xA8 = nodeId;
        field_0xAC = 0;
        field_0xB0 = true;
    }
}

bool UnkActor_80170A9C::fn_8016F73C(RwMatrix *matrix) {
    MotionTransform *transform = GetAttachTransform();
    if (transform != 0) {
        MotionMatrixToRwMatrix(matrix, &transform->matrix);
        return true;
    }
    return false;
}

/* RpClumpForAllAtomics callbacks over a clump's atomics: start the morph animation passed as data
 * (fn_8016F70C) or advance it by the frame time that data points to (fn_8016F6D8). */
RpAtomic *fn_8016F70C(RpAtomic *atomic, void *data) {
    RpDMorphAtomicSetAnimation(atomic, static_cast<RpDMorphAnimation *>(data));
    return atomic;
}

RpAtomic *fn_8016F6D8(RpAtomic *atomic, void *data) {
    RpDMorphAtomicAddTime(atomic, *static_cast<float *>(data));
    return atomic;
}

UnkFrameRef_8016F67C UnkActor_80170A9C::fn_8016F67C(int id) {
    UnkFrameRef_8016F67C result;
    memset(&result, 0, sizeof(result));
    if (m_clump != 0) {
        result.frame =
            nRenderWare::SearchFrameFromFrameID(static_cast<RwFrame *>(m_clump->object.parent), id);
    }
    return result;
}

/* Matching workaround: stands in for a function that the linker removed. The literal 0.0f (USA
 * (GUPE8P) 0x805F4C10) is the first of this file's constants, ahead of fn_8016FAAC's 30.0f, but
 * only the constructor uses it. The compiler collects the constants while it generates the
 * functions, a file's last function first, so a function behind fn_8016FAAC used 0.0f before the
 * constructor did. The PS2 release (SLUS-21261) keeps an uncalled function of the actor here,
 * behind fn_8016F67C (0x2FC870: it draws the clump); that one has no 0.0f. What the removed
 * function did with the value is not known. Revisit if a build that keeps it turns up. */
void UnkDeadStripped_8016F67C(UnkActor_80170A9C *actor) {
    actor->field_0xE30 = 0.0f;
}
