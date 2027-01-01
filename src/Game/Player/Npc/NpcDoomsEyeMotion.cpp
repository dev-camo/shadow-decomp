/* Player::Npc::DoomsEye::MotionImpl (class name from RTTI): the motion of Doom's Eye, which has one
 * model. The names of the file (see NpcBehaviorFirstMeet.cpp), the functions and the tables are
 * inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/Npc/NpcDoomsEyeMotion.h"
#include "Game/Common/CharacterFile.h"

#include "Game/Player/Npc/NpcMotion.h"
#include "Game/Player/Npc/NpcMotionId.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/System/ClumpUtility.h"
#include "Game/Motion/MotionControl.h"

namespace Player {
namespace Npc {
namespace DoomsEye {

class MotionImpl : public NpcMotion {
  public:
    typedef void (MotionImpl::*StateFunction)();

    MotionImpl(Task *parent, const boost::shared_ptr<Npc> &owner) : NpcMotion(parent, owner) {
        m_mode = MODE_SETUP;
        m_model = 0;
        m_preUpdateFn = 0;
        m_postUpdateFn = 0;
    }

    virtual ~MotionImpl();
    virtual void Update(float dt);
    virtual void SetMotion(State state, float blendFrames);
    virtual void CollectClumps(std::vector<void *> &objects);
    virtual void Show();
    virtual void Hide();
    virtual void Setup();

    /* UpdateMotion steps the motion and places the model. The PreUpdate and PostUpdate functions
     * belong to the states and run before and after a step. */
    void UpdateMotion(float dt);
    void PreUpdateDefault();
    void PostUpdateDefault();

    /* 0x460 */ Mode m_mode;
    /* 0x464 */ StateFunction m_preUpdateFn;
    /* 0x470 */ StateFunction m_postUpdateFn;
    /* 0x47C */ MotionBinding *m_model;
};
CHECK_SIZEOF_GC(MotionImpl, 0x480);
CHECK_SIZEOF_PS2(MotionImpl, 0x6F0);

struct StateFunctions {
    /* 0x00 */ MotionImpl::StateFunction preUpdate;
    /* 0x0C */ MotionImpl::StateFunction postUpdate;
};
CHECK_SIZEOF(StateFunctions, 0x18);

/* What belongs to a state. The motions are those of DoomsEyeMotionId, and -1 stands for none. */
struct MotionState {
    /* 0x00 */ PlayerMotion::State state;
    /* 0x04 */ int motion;
    /* 0x08 */ int nextMotion; /* once motion has ended */
    /* 0x0C */ int handPair;   /* not used, since there are no hands */
    /* 0x10 */ const StateFunctions *functions;
};
CHECK_SIZEOF(MotionState, 0x14);

/* Where the nodes of PlayerMotion::Node are (see SetNodes). */
static const int s_nodeIds[PlayerMotion::NODE_MAX] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};

static const StateFunctions s_defaultFunctions = {&MotionImpl::PreUpdateDefault,
                                                  &MotionImpl::PostUpdateDefault};

static const MotionState s_motionStates[4] = {
    {PlayerMotion::STATE_IDLE, DOOMSEYE_STAND, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_RUN, DOOMSEYE_FLY, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_FIRST_MEET, DOOMSEYE_MEET, -1, 0, &s_defaultFunctions},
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
    NpcMotion::DestroyModel(m_model);
    m_model = 0;
    if (m_playWork) {
        stMtnDestroyPlayWork(m_playWork);
    }
    m_playWork = 0;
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

/* The model is not checked. It has to exist once there is a motion control, because UpdateMotion
 * sets FLAG_UPDATED then. */
void MotionImpl::CollectClumps(std::vector<void *> &objects) {
    if (!m_stateFlags.Test(FLAG_UPDATED)) {
        return;
    }

    objects.push_back(m_model->GetClump());
}

/* Advances the motion and the model. The model goes through the matrix that flattens the NPC while
 * it disappears (Npc::GetDisappearMatrix). Not checked: m_npcOwner must be set, and so must its
 * m_ground while the NPC is not hidden. */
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
            if (m_model) {
                m_model->Update(&matrix);
            }
        } else {
            if (m_model) {
                m_model->Update();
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
        if (m_model) {
            objRpClumpForAllAtomicsToRender(m_model->GetClump());
        }
    }
}

void MotionImpl::Hide() {
    if (!m_stateFlags.Test(FLAG_HIDDEN)) {
        m_stateFlags.Set(FLAG_HIDDEN);
        if (m_model) {
            objRpClumpForAllAtomicsToHide(m_model->GetClump());
        }
    }
}

/* Not checked: that there is a model if there is a motion control (see CollectClumps). */
void MotionImpl::Setup() {
    ResourceManager *res = ResourceManager::Instance();
    int key = m_npcOwner->GetResourceKey();
    unsigned int boneId = res->GetBoneId(key, DoomsEyeFile::DOOMSEYE_BON);
    m_firstMotionId = res->GetMotionId(key, DoomsEyeFile::DOOMSEYE_MTP);
    m_playWork = stMtnCreatePlayWork(boneId, 2);
    m_model = NpcMotion::CreateModel(m_npcOwner, m_playWork, key, DoomsEyeFile::DOOMSEYE_DFF);
    SetNodes(s_nodeIds);
}

MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner) {
    return new MotionImpl(parent, owner);
}

} // namespace DoomsEye
} // namespace Npc
} // namespace Player
