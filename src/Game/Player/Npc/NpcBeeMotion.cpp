/* Player::Npc::Bee::MotionImpl (class name from RTTI): the motion of Charmy Bee, who has one model,
 * hands (NpcHand) and a feather (NpcBeeFeather.cpp). The names of the file (see
 * NpcBehaviorFirstMeet.cpp), the functions and the tables are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/Npc/NpcBeeMotion.h"

#include "Game/Player/Npc/NpcBeeFeather.h"
#include "Game/Common/CharacterFile.h"
#include "Game/Player/Npc/NpcHand.h"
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
namespace Bee {

class MotionImpl : public NpcMotion {
  public:
    typedef void (MotionImpl::*StateFunction)();

    MotionImpl(Task *parent, const boost::shared_ptr<Npc> &owner) : NpcMotion(parent, owner) {
        m_mode = MODE_SETUP;
        m_model = 0;
        m_hand = 0;
        m_feather = 0;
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
    void PreUpdateSpeedBlend();
    /* 0x460 */ Mode m_mode;
    /* 0x464 */ StateFunction m_preUpdateFn;
    /* 0x470 */ StateFunction m_postUpdateFn;
    /* 0x47C */ MotionBinding *m_model;
    /* 0x480 */ NpcHand *m_hand;
    /* 0x484 */ Feather *m_feather;
};
CHECK_SIZEOF_GC(MotionImpl, 0x488);
CHECK_SIZEOF_PS2(MotionImpl, 0x700);

struct StateFunctions {
    /* 0x00 */ MotionImpl::StateFunction preUpdate;
    /* 0x0C */ MotionImpl::StateFunction postUpdate;
};
CHECK_SIZEOF(StateFunctions, 0x18);

/* What belongs to a state. The motions are those of BeeMotionId, and -1 stands for none. */
struct MotionState {
    /* 0x00 */ PlayerMotion::State state;
    /* 0x04 */ int motion;
    /* 0x08 */ int nextMotion; /* once motion has ended */
    /* 0x0C */ int handPair;
    /* 0x10 */ const StateFunctions *functions;
};
CHECK_SIZEOF(MotionState, 0x14);

/* The models of the left and the right hand of each pair, as numbers of files in the character's
 * archive. */
static const int s_handIds[2][2] = {{BeeFile::BEE_HAND_L01_DFF, BeeFile::BEE_HAND_R01_DFF},
                                    {BeeFile::BEE_HAND_L02_DFF, BeeFile::BEE_HAND_R02_DFF}};

/* Where the nodes of PlayerMotion::Node are (see SetNodes). */
static const int s_nodeIds[PlayerMotion::NODE_MAX] = {
    -1, -1, -1, 24, 24, 28, 28, -1, -1, -1, -1, -1, 1100, -1,
};

static const StateFunctions s_defaultFunctions = {&MotionImpl::PreUpdateDefault,
                                                  &MotionImpl::PostUpdateDefault};
static const StateFunctions s_speedBlendFunctions = {&MotionImpl::PreUpdateSpeedBlend, 0};

static const MotionState s_motionStates[3] = {
    {PlayerMotion::STATE_IDLE, -1, -1, 0, &s_speedBlendFunctions},
    {PlayerMotion::STATE_FIRST_MEET, BEE_MEET, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_MAX, 0, 0, 0, 0},
};

/* The two motions that PreUpdateSpeedBlend blends for a motion parameter below 1, below 2 and
 * above. The fourth pair is zero and never used. */
static const int s_speedBlendMotions[4][2] = {
    {BEE_IDLE, BEE_SLOW_RUN}, {BEE_SLOW_RUN, BEE_MID_RUN}, {BEE_MID_RUN, BEE_TOP_RUN}};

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

/* Does not delete the hands and the feather, which are tasks of their own below this one. */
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
    if (m_hand) {
        m_hand->SelectPair(entry->handPair);
    }
}

/* The model is not checked. It has to exist once there is a motion control, because UpdateMotion
 * sets FLAG_UPDATED then. */
void MotionImpl::CollectClumps(std::vector<void *> &objects) {
    if (!m_stateFlags.Test(FLAG_UPDATED)) {
        return;
    }

    objects.push_back(m_model->GetClump());
    if (m_hand) {
        m_hand->CollectClumps(objects);
    }
    if (m_feather) {
        m_feather->CollectClumps(objects);
    }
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

/* Blends two motions for the speed of a run. Behavior::Ground turns the speed into the motion
 * parameter: its whole part chooses the pair, and the fraction is the part of the second motion
 * (more than 1 is possible with the last pair). A new pair starts at the point of the step at which
 * the old one was. */
void MotionImpl::PreUpdateSpeedBlend() {
    float value = m_motionParameter;
    int motions[2];
    int phase;

    if (value < 1.0f) {
        m_blendRatio = value;
        motions[0] = s_speedBlendMotions[0][0];
        motions[1] = s_speedBlendMotions[0][1];
        phase = 1;
        m_speedFactor = 1.0f;
    } else if (value < 2.0f) {
        m_blendRatio = value - 1.0f;
        motions[0] = s_speedBlendMotions[1][0];
        motions[1] = s_speedBlendMotions[1][1];
        phase = 2;
        m_speedFactor = 1.0f;
    } else {
        m_blendRatio = value - 2.0f;
        motions[0] = s_speedBlendMotions[2][0];
        motions[1] = s_speedBlendMotions[2][1];
        phase = 3;
        m_speedFactor = 1.0f;
    }

    m_requestedMotions[0] = motions[0] + (m_firstMotionId - 1);
    m_requestedMotions[1] = motions[1] + (m_firstMotionId - 1);
    if (m_phase != phase) {
        if (m_phase > 0) {
            m_blendFrames = 0.0f;
            float progress = GetMotionProgress();
            StartMotionPair();
            SetMotionProgress(progress);
        }
        m_phase = phase;
    }
}

void MotionImpl::Show() {
    if (m_stateFlags.Test(FLAG_HIDDEN)) {
        m_stateFlags.Reset(FLAG_HIDDEN);
        if (m_model) {
            objRpClumpForAllAtomicsToRender(m_model->GetClump());
        }
        if (m_hand) {
            m_hand->Show();
        }
        if (m_feather) {
            m_feather->Show();
        }
    }
}

void MotionImpl::Hide() {
    if (!m_stateFlags.Test(FLAG_HIDDEN)) {
        m_stateFlags.Set(FLAG_HIDDEN);
        if (m_model) {
            objRpClumpForAllAtomicsToHide(m_model->GetClump());
        }
        if (m_hand) {
            m_hand->Hide();
        }
        if (m_feather) {
            m_feather->Hide();
        }
    }
}

/* Not checked: the allocation of the hands, and that there is a model if there is a motion control
 * (see CollectClumps). The feather keeps the matrix of NODE_EXTRA_1, so SetNodes has to come
 * first. */
void MotionImpl::Setup() {
    ResourceManager *res = ResourceManager::Instance();
    int key = m_npcOwner->GetResourceKey();
    unsigned int boneId = res->GetBoneId(key, BeeFile::BEE_BON);
    m_firstMotionId = res->GetMotionId(key, BeeFile::BEE_MTP);
    m_playWork = stMtnCreatePlayWork(boneId, 2);
    m_model = NpcMotion::CreateModel(m_npcOwner, m_playWork, key, BeeFile::BEE_DFF);
    SetNodes(s_nodeIds);
    m_hand = new NpcHand(this, m_npcOwner);
    m_hand->Load(key, s_handIds, 2, GetMaterialParam());
    m_feather = new Feather(this, m_npcOwner);
}

MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner) {
    return new MotionImpl(parent, owner);
}

} // namespace Bee
} // namespace Npc
} // namespace Player
