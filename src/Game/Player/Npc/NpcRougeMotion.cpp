/* Player::Npc::Rouge::MotionImpl (class name from RTTI): the motion of Rouge, who has one model.
 * The names of the file (see NpcBehaviorFirstMeet.cpp), the functions and the tables are inferred.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/Npc/NpcRougeMotion.h"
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
namespace Rouge {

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
    void PreUpdateSpeedBlend();
    void PostUpdateSpin();
    void PostUpdateDamage();

    /* 0x460 */ Mode m_mode;
    /* 0x464 */ MotionBinding *m_model;
    /* 0x468 */ StateFunction m_preUpdateFn;
    /* 0x474 */ StateFunction m_postUpdateFn;
};
CHECK_SIZEOF_GC(MotionImpl, 0x480);
CHECK_SIZEOF_PS2(MotionImpl, 0x6F0);

struct StateFunctions {
    /* 0x00 */ MotionImpl::StateFunction preUpdate;
    /* 0x0C */ MotionImpl::StateFunction postUpdate;
};
CHECK_SIZEOF(StateFunctions, 0x18);

/* What belongs to a state. The motions are those of RougeMotionId, and -1 stands for none. */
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
    -1, -2, 30, 24, 24, 28, 28, 44, 43, 48, 47, 40, -1, -1,
};

static const StateFunctions s_defaultFunctions = {&MotionImpl::PreUpdateDefault,
                                                  &MotionImpl::PostUpdateDefault};
static const StateFunctions s_speedBlendFunctions = {&MotionImpl::PreUpdateSpeedBlend, 0};
static const StateFunctions s_spinFunctions = {0, &MotionImpl::PostUpdateSpin};
static const StateFunctions s_damageFunctions = {0, &MotionImpl::PostUpdateDamage};

static const MotionState s_motionStates[14] = {
    {PlayerMotion::STATE_IDLE, ROUGE_IDLE, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_RUN, -1, -1, 0, &s_speedBlendFunctions},
    {PlayerMotion::STATE_BRAKE, ROUGE_BREAK_A, ROUGE_BREAK_B, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_JUMP, ROUGE_JUMP_A, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_JUMP_DASH, ROUGE_FW_JUMP, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_SPIN, ROUGE_JUMP_B, -1, 0, &s_spinFunctions},
    {PlayerMotion::STATE_FALL, ROUGE_JUMP_D, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_LANDING, ROUGE_JUMP_E, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_LAUNCH, ROUGE_FW_JUMP, -1, 1, &s_defaultFunctions},
    {PlayerMotion::STATE_OTTOTTO, ROUGE_EDGE_OTTO, -1, 1, &s_defaultFunctions},
    {PlayerMotion::STATE_DAMAGE, ROUGE_DAM_M_A, -1, 1, &s_damageFunctions},
    {PlayerMotion::STATE_GROUND_ATTACK, ROUGE_ATC_KICK, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_FIRST_MEET, ROUGE_MEET, -1, 1, &s_defaultFunctions},
    {PlayerMotion::STATE_MAX, 0, 0, 0, 0},
};

/* The two motions that PreUpdateSpeedBlend blends for a motion parameter below 1, below 2, below 3
 * and above. */
static const int s_speedBlendMotions[4][2] = {{ROUGE_IDLE, ROUGE_WALK},
                                              {ROUGE_WALK, ROUGE_SLOW_RUN},
                                              {ROUGE_SLOW_RUN, ROUGE_MID_RUN},
                                              {ROUGE_MID_RUN, ROUGE_TOP_RUN}};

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

        UpdateBodyNodes();
        SyncAfterStep(offset);
        if (m_postUpdateFn != 0) {
            (this->*m_postUpdateFn)();
        }
    }

    m_npcOwner->UpdateGround();
    if (!m_npcOwner->IsHidden()) {
        AddShadow(m_npcOwner->m_ground, 4.0f);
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
 * parameter: its whole part chooses the pair, and the fraction is the part of the second motion (at
 * most 1 with the last pair). A new pair starts at the point of the step at which the old one
 * was. */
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
    } else if (value < 3.0f) {
        m_blendRatio = value - 2.0f;
        motions[0] = s_speedBlendMotions[2][0];
        motions[1] = s_speedBlendMotions[2][1];
        phase = 3;
        m_speedFactor = 1.0f;
    } else {
        m_blendRatio = value - 3.0f;
        motions[0] = s_speedBlendMotions[3][0];
        motions[1] = s_speedBlendMotions[3][1];
        m_blendRatio = m_blendRatio < 1.0f ? m_blendRatio : 1.0f;
        m_speedFactor = 1.0f;
        phase = 4;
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

/* Goes on with ROUGE_JUMP_C when the first one has ended. */
void MotionImpl::PostUpdateSpin() {
    switch (m_phase) {
    case 0:
        if (m_currentMotions[0] == m_requestedMotions[0]) {
            if (IsMotionEnd(m_npcOwner)) {
                m_npcOwner->m_motionWorkFlags.Reset(3);
                m_requestedMotions[0] = ROUGE_JUMP_C + (m_firstMotionId - 1);
                m_requestedMotions[1] = -1;
                m_blendFrames = 0.0f;
                m_speedFactor = 1.0f;
                m_phase++;
            }
        }
        break;
    }
}

/* Goes on with ROUGE_DAM_M_B when the first one has ended, and with ROUGE_DAM_M_C once the
 * character is on the ground. */
void MotionImpl::PostUpdateDamage() {
    switch (m_phase) {
    case 0:
        if (IsMotionEnd(m_npcOwner)) {
            m_npcOwner->m_motionWorkFlags.Reset(3);
            m_requestedMotions[0] = ROUGE_DAM_M_B + (m_firstMotionId - 1);
            m_phase++;
        }
        break;
    case 1:
        m_npcOwner->m_motionWorkFlags.Reset(3);
        if (m_npcOwner->m_status.Test(PlayerStatus::OnGround)) {
            m_requestedMotions[0] = ROUGE_DAM_M_C + (m_firstMotionId - 1);
            m_phase++;
        }
        break;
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
    unsigned int boneId = res->GetBoneId(key, RougeFile::ROUGE_BON);
    m_firstMotionId = res->GetMotionId(key, RougeFile::ROUGE_MTP);
    m_playWork = stMtnCreatePlayWork(boneId, 2);
    m_model = NpcMotion::CreateModel(m_npcOwner, m_playWork, key, RougeFile::ROUGE_DFF);
    SetNodes(s_nodeIds);
}

MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner) {
    return new MotionImpl(parent, owner);
}

} // namespace Rouge
} // namespace Npc
} // namespace Player
