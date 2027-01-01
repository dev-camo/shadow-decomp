/* Player::Npc::EggMonitor::MotionImpl (class name from RTTI): the motion of the egg monitor, which
 * has five models. The names of the file (see NpcBehaviorFirstMeet.cpp), the functions and the
 * tables are inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/Npc/NpcEggMonitorMotion.h"
#include "Game/Common/CharacterFile.h"

#include "Game/Player/Npc/NpcMotion.h"
#include "Game/Player/Npc/NpcMotionId.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/UpdateClumpUVAnim.h"
#include "Game/Motion/MotionControl.h"

namespace Player {
namespace Npc {
namespace EggMonitor {

class MotionImpl : public NpcMotion {
  public:
    typedef void (MotionImpl::*StateFunction)();

    MotionImpl(Task *parent, const boost::shared_ptr<Npc> &owner) : NpcMotion(parent, owner) {
        m_mode = MODE_SETUP;
        for (int i = 0; i < 5; i++) {
            m_models[i] = 0;
        }
        m_preUpdateFn = 0;
        m_postUpdateFn = 0;
    }

    /* Releases the five models and the motion control (name inferred). The North American Xbox
     * release has this function at 0xB19B0, where only the destructor calls it. The destructor
     * expands it here (USA (GUPE8P) 0x801FDE7C to 0x801FDEC8): this DOL has no copy. */
    void Release() {
        for (int i = 0; i < 5; i++) {
            NpcMotion::DestroyModel(m_models[i]);
            m_models[i] = 0;
        }
        if (m_playWork) {
            stMtnDestroyPlayWork(m_playWork);
        }
        m_playWork = 0;
    }

    virtual ~MotionImpl();
    virtual void Update(float dt);
    virtual void SetMotion(State state, float blendFrames);
    virtual void CollectClumps(std::vector<void *> &objects);
    virtual void Show();
    virtual void Hide();
    virtual void Setup();

    /* UpdateMotion steps the motion and places the models. The PreUpdate and PostUpdate functions
     * belong to the states and run before and after a step. */
    void UpdateMotion(float dt);
    void PreUpdateDefault();
    void PostUpdateDefault();

    /* 0x460 */ Mode m_mode;
    /* 0x464 */ StateFunction m_preUpdateFn;
    /* 0x470 */ StateFunction m_postUpdateFn;
    /* 0x47C */ MotionBinding *m_models[5];
};
CHECK_SIZEOF_GC(MotionImpl, 0x490);
CHECK_SIZEOF_PS2(MotionImpl, 0x700);

struct StateFunctions {
    /* 0x00 */ MotionImpl::StateFunction preUpdate;
    /* 0x0C */ MotionImpl::StateFunction postUpdate;
};
CHECK_SIZEOF(StateFunctions, 0x18);

/* What belongs to a state. The motions are those of EggMonitorMotionId, and -1 stands for none. */
struct MotionState {
    /* 0x00 */ PlayerMotion::State state;
    /* 0x04 */ int motion;
    /* 0x08 */ int nextMotion; /* once motion has ended */
    /* 0x0C */ int handPair;   /* not used, since there are no hands */
    /* 0x10 */ const StateFunctions *functions;
};
CHECK_SIZEOF(MotionState, 0x14);

/* The models, as numbers of files in the character's archive. */
static const int s_modelIds[5] = {EggMonitorFile::EGGMONITOR_DFF, EggMonitorFile::EGGMONITOREFF_DFF,
                                  EggMonitorFile::EGGMONITORMONA_DFF,
                                  EggMonitorFile::EGGMONITORMONB_DFF,
                                  EggMonitorFile::EGGMONITORNZL_DFF};

/* Where the nodes of PlayerMotion::Node are (see SetNodes). */
static const int s_nodeIds[PlayerMotion::NODE_MAX] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};

static const StateFunctions s_defaultFunctions = {&MotionImpl::PreUpdateDefault,
                                                  &MotionImpl::PostUpdateDefault};

static const MotionState s_motionStates[4] = {
    {PlayerMotion::STATE_IDLE, EGGMONITOR_FLY, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_RUN, EGGMONITOR_FLY, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_FIRST_MEET, EGGMONITOR_MEET, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_MAX, 0, 0, 0, 0},
};

/* Returns the entry of state, or that of STATE_IDLE if there is none. */
static inline const MotionState *FindMotionState(PlayerMotion::State state) {
    const MotionState *entry = s_motionStates;
    while (entry->state < PlayerMotion::STATE_MAX) {
        if (entry->state == state) {
            return entry;
        }
        entry++;
    }
    return &s_motionStates[0];
}

MotionImpl::~MotionImpl() {
    Release();
}

void MotionImpl::Update(float dt) {
    PlayerMotion::Update(dt);
    switch (m_mode) {
    case MODE_SETUP:
        if (TrySetup()) {
            m_mode = MODE_RUN;
        }
        break;
    case MODE_RUN:
        UpdateMotion(dt);
        break;
    }
}

void MotionImpl::SetMotion(State state, float blendFrames) {
    if (m_motionState == state) {
        return;
    }

    m_previousMotionState = m_motionState;
    m_motionState = state;
    m_blendFrames = blendFrames;
    m_speedFactor = 1.0f;

    const MotionState *entry = FindMotionState(m_motionState);
    if (entry->motion >= 0) {
        m_requestedMotions[0] = entry->motion + (m_firstMotionId - 1);
        m_requestedMotions[1] = -1;
    }

    m_preUpdateFn = entry->functions->preUpdate;
    m_postUpdateFn = entry->functions->postUpdate;
    m_phase = 0;
    m_npcOwner->m_motionWorkFlags.Clear();
}

void MotionImpl::CollectClumps(std::vector<void *> &objects) {
    if (m_stateFlags.Test(FLAG_UPDATED)) {
        for (int i = 0; i < 5; i++) {
            if (m_models[i]) {
                void *clump = m_models[i]->GetClump();
                if (clump) {
                    objects.push_back(clump);
                }
            }
        }
    }
}

/* Advances the motion and the models, and moves their textures on. The models go through the matrix
 * that flattens the NPC while it disappears (Npc::GetDisappearMatrix). Not checked: m_npcOwner must
 * be set, and so must its m_ground while the NPC is not hidden. */
void MotionImpl::UpdateMotion(float dt) {
    m_stateFlags.Reset(FLAG_UPDATED);
    UpdateVisibility();
    if (m_npcOwner->IsHidden()) {
        return;
    }

    if (m_playWork) {
        Vector3 offset = m_npcOwner->GetModelOffset();
        if (m_preUpdateFn != 0) {
            (this->*m_preUpdateFn)();
        }
        SyncBeforeStep(offset);
        stMtnUpdatePlayWork(m_playWork);
        m_stateFlags.Set(FLAG_UPDATED);

        if (m_npcOwner->GetDisappearRatio() < 1.0f) {
            Matrix34 matrix = m_npcOwner->GetDisappearMatrix();
            for (int i = 0; i < 5; i++) {
                if (m_models[i]) {
                    m_models[i]->Update(&matrix);
                }
            }
        } else {
            for (int i = 0; i < 5; i++) {
                if (m_models[i]) {
                    m_models[i]->Update();
                }
            }
        }

        SyncAfterStep(offset);
        if (m_postUpdateFn != 0) {
            (this->*m_postUpdateFn)();
        }
    }

    m_npcOwner->UpdateGround();
    if (!m_npcOwner->IsHidden()) {
        AddShadow(m_npcOwner->m_ground, 2.0f);
    }

    for (int i = 0; i < 5; i++) {
        if (m_models[i] && m_models[i]->GetClump()) {
            UpdateClumpUVAnim(m_models[i]->GetClump(), dt, -1.0f);
        }
    }
}

void MotionImpl::PreUpdateDefault() {
    switch (m_phase) {
    case 0:
        if (m_currentMotions[0] == m_requestedMotions[0]) {
            SetMotionProgress(0.0f);
        }
        m_phase++;
        break;
    }
}

void MotionImpl::PostUpdateDefault() {
    switch (m_phase) {
    case 1: {
        const MotionState *entry = FindMotionState(m_motionState);
        if (entry->nextMotion >= 0) {
            if (IsMotionEnd(m_npcOwner)) {
                m_requestedMotions[0] = entry->nextMotion + (m_firstMotionId - 1);
                m_requestedMotions[1] = -1;
                m_phase++;
            }
        } else {
            m_phase++;
        }
        break;
    }
    }
}

void MotionImpl::Show() {
    if (m_stateFlags.Test(FLAG_HIDDEN)) {
        m_stateFlags.Reset(FLAG_HIDDEN);
        for (int i = 0; i < 5; i++) {
            if (m_models[i]) {
                objRpClumpForAllAtomicsToRender(m_models[i]->GetClump());
            }
        }
    }
}

void MotionImpl::Hide() {
    if (!m_stateFlags.Test(FLAG_HIDDEN)) {
        m_stateFlags.Set(FLAG_HIDDEN);
        for (int i = 0; i < 5; i++) {
            if (m_models[i]) {
                objRpClumpForAllAtomicsToHide(m_models[i]->GetClump());
            }
        }
    }
}

void MotionImpl::Setup() {
    ResourceManager *res = ResourceManager::Instance();
    int key = m_npcOwner->GetResourceKey();
    unsigned int boneId = res->GetBoneId(key, EggMonitorFile::EGGMONITOR_BON);
    m_firstMotionId = res->GetMotionId(key, EggMonitorFile::EGGMONITOR_MTP);
    m_playWork = stMtnCreatePlayWork(boneId, 2);
    for (int i = 0; i < 5; i++) {
        m_models[i] = NpcMotion::CreateModel(m_npcOwner, m_playWork, key, s_modelIds[i]);
    }
    SetNodes(s_nodeIds);
}

MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner) {
    return new MotionImpl(parent, owner);
}

} // namespace EggMonitor
} // namespace Npc
} // namespace Player
