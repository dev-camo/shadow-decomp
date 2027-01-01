/* Player::Npc::Tails::MotionImpl (class name from RTTI): the motion of Tails, who has one model,
 * hands (NpcHand) and the two tails (NpcTailsTail.cpp). The names of the file (see
 * NpcBehaviorFirstMeet.cpp), the functions and the tables are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/Npc/NpcTailsMotion.h"
#include "Game/Common/CharacterFile.h"

#include "Game/Player/Npc/NpcMotion.h"
#include "Game/Player/Npc/NpcMotionId.h"
#include "Game/Player/Npc/NpcHand.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/Npc/NpcTailsTail.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/System/ClumpUtility.h"
#include "Game/Motion/MotionControl.h"

namespace Player {
namespace Npc {
namespace Tails {

class MotionImpl : public NpcMotion {
  public:
    typedef void (MotionImpl::*StateFunction)();

    MotionImpl(Task *parent, const boost::shared_ptr<Npc> &owner) : NpcMotion(parent, owner) {
        m_mode = MODE_SETUP;
        m_model = 0;
        m_hand = 0;
        m_tail = 0;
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
    /* The same as NpcMotion::SetNodes (see the definition). */
    void SetNodes(const int *nodeIds);
    void PreUpdateDefault();
    void PostUpdateDefault();
    void PreUpdateSpeedBlend();
    void PostUpdateSpin();
    void PostUpdateDamage();
    /* 0x460 */ Mode m_mode;
    /* 0x464 */ MotionBinding *m_model;
    /* 0x468 */ NpcHand *m_hand;
    /* 0x46C */ Tail *m_tail;
    /* 0x470 */ StateFunction m_preUpdateFn;
    /* 0x47C */ StateFunction m_postUpdateFn;
};
CHECK_SIZEOF(MotionImpl, 0x488);

struct StateFunctions {
    /* 0x00 */ MotionImpl::StateFunction preUpdate;
    /* 0x0C */ MotionImpl::StateFunction postUpdate;
};
CHECK_SIZEOF(StateFunctions, 0x18);

/* What belongs to a state. The motions are those of TailsMotionId, and -1 stands for none. */
struct MotionState {
    /* 0x00 */ PlayerMotion::State state;
    /* 0x04 */ int motion;
    /* 0x08 */ int nextMotion; /* once motion has ended */
    /* 0x0C */ int handPair;
    /* 0x10 */ Tail::Motion tailMotion;
    /* 0x14 */ const StateFunctions *functions;
};
CHECK_SIZEOF(MotionState, 0x18);

/* The models of the left and the right hand of each pair, as numbers of files in the character's
 * archive. */
static const int s_handIds[2][2] = {{TailsFile::TAILS_HAND_L01_DFF, TailsFile::TAILS_HAND_R01_DFF},
                                    {TailsFile::TAILS_HAND_L02_DFF, TailsFile::TAILS_HAND_R02_DFF}};

/* Where the nodes of PlayerMotion::Node are (see SetNodes). */
static const int s_nodeIds[PlayerMotion::NODE_MAX] = {
    -1, -2, 30, 24, 24, 28, 28, 44, 43, 48, 47, 40, 400, -1,
};

static const StateFunctions s_defaultFunctions = {&MotionImpl::PreUpdateDefault,
                                                  &MotionImpl::PostUpdateDefault};
static const StateFunctions s_speedBlendFunctions = {&MotionImpl::PreUpdateSpeedBlend, 0};
static const StateFunctions s_spinFunctions = {0, &MotionImpl::PostUpdateSpin};
static const StateFunctions s_damageFunctions = {0, &MotionImpl::PostUpdateDamage};

static const MotionState s_motionStates[14] = {
    {PlayerMotion::STATE_IDLE, TAILS_IDLE, -1, 0, Tail::MOTION_IDLE, &s_defaultFunctions},
    {PlayerMotion::STATE_RUN, -1, -1, 0, Tail::MOTION_WALK, &s_speedBlendFunctions},
    {PlayerMotion::STATE_BRAKE, TAILS_BREAK_A, TAILS_BREAK_B, 0, Tail::MOTION_BREAK_A,
     &s_defaultFunctions},
    {PlayerMotion::STATE_JUMP, TAILS_JUMP_A, -1, 1, Tail::MOTION_JUMP_A, &s_defaultFunctions},
    {PlayerMotion::STATE_JUMP_DASH, TAILS_FW_JUMP, -1, 0, Tail::MOTION_FW_JUMP,
     &s_defaultFunctions},
    {PlayerMotion::STATE_SPIN, TAILS_JUMP_B, -1, 0, Tail::MOTION_JUMP_B, &s_spinFunctions},
    {PlayerMotion::STATE_FALL, TAILS_JUMP_D, -1, 0, Tail::MOTION_JUMP_D, &s_defaultFunctions},
    {PlayerMotion::STATE_LANDING, TAILS_JUMP_E, -1, 0, Tail::MOTION_JUMP_E, &s_defaultFunctions},
    {PlayerMotion::STATE_LAUNCH, TAILS_FW_JUMP, -1, 1, Tail::MOTION_FW_JUMP, &s_defaultFunctions},
    {PlayerMotion::STATE_OTTOTTO, TAILS_EDGE_OTTO, -1, 1, Tail::MOTION_EDGE_OTTO,
     &s_defaultFunctions},
    {PlayerMotion::STATE_DAMAGE, TAILS_DAM_M_A, -1, 1, Tail::MOTION_DAM_M_A, &s_damageFunctions},
    {PlayerMotion::STATE_GROUND_ATTACK, TAILS_ATC, -1, 0, Tail::MOTION_ATC, &s_defaultFunctions},
    {PlayerMotion::STATE_FIRST_MEET, TAILS_MEET, -1, 0, Tail::MOTION_MEET, &s_defaultFunctions},
    {PlayerMotion::STATE_MAX, 0, 0, 0, Tail::MOTION_IDLE, 0},
};

/* The two motions that PreUpdateSpeedBlend blends for a motion parameter below 1, below 2, below 3
 * and above, and what the tails do then. */
static const int s_speedBlendMotions[4][2] = {{TAILS_IDLE, TAILS_WALK},
                                              {TAILS_WALK, TAILS_SLOW_RUN},
                                              {TAILS_SLOW_RUN, TAILS_MID_RUN},
                                              {TAILS_MID_RUN, TAILS_TOP_RUN}};
static const Tail::Motion s_speedBlendTailMotions[4] = {Tail::MOTION_WALK, Tail::MOTION_SLOW_RUN,
                                                        Tail::MOTION_MID_RUN, Tail::MOTION_TOP_RUN};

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

/* Does not delete the hands and the tails, which are tasks of their own below this one. */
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
    if (m_tail) {
        m_tail->SetMotion(entry->tailMotion);
    }
}

/* The model is not checked. It has to exist once there is a motion control, because UpdateMotion
 * sets FLAG_UPDATED then. */
void MotionImpl::CollectClumps(std::vector<void *> &objects) {
    if (m_stateFlags.Test(FLAG_UPDATED)) {
        objects.push_back(m_model->GetClump());
        if (m_hand) {
            m_hand->CollectClumps(objects);
        }
        if (m_tail) {
            m_tail->CollectClumps(objects);
        }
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

/* The same as NpcMotion::SetNodes, which the other NPC motion loaders call. An ordinary member
 * function: the PS2 release (SLUS-21261) calls its own copy (0x4DF8A0), which lies between
 * UpdateMotion and PreUpdateDefault there, and this compiler expands it in Setup, its only
 * caller. */
void MotionImpl::SetNodes(const int *nodeIds) {
    if (m_playWork) {
        for (int i = 0; i < 14; i++) {
            int id = nodeIds[i];
            bool owned = true;
            Matrix34 *matrix;
            switch (id) {
            case -1:
                matrix = &m_effectMatrix;
                break;
            case -2:
                matrix = &m_playerMatrix;
                break;
            default: {
                MotionTransform *transform = stMtnGetNodeTransform(m_playWork, id);
                if (!transform) {
                    owned = false;
                }
                /* As in NpcMotion::SetNodes: matrix is MotionTransform's first member. */
                matrix = reinterpret_cast<Matrix34 *>(transform);
                break;
            }
            }
            m_nodes[i].matrix = matrix;
            m_nodes[i].isBodyNode = owned;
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

/* Blends two motions for the speed of a run. Behavior::Ground turns the speed into the motion
 * parameter: its whole part chooses the pair, and the fraction is the part of the second motion (at
 * most 1 with the last pair). A new pair starts at the point of the step at which the old one was.
 * The tails get another motion as well; that they exist is not checked. */
void MotionImpl::PreUpdateSpeedBlend() {
    float value = m_motionParameter;
    int motions[2];
    int phase;

    if (value < 1.0f) {
        m_blendRatio = value;
        phase = 1;
        m_speedFactor = 1.0f;
    } else if (value < 2.0f) {
        m_blendRatio = value - 1.0f;
        phase = 2;
        m_speedFactor = 1.0f;
    } else if (value < 3.0f) {
        m_blendRatio = value - 2.0f;
        phase = 3;
        m_speedFactor = 1.0f;
    } else {
        m_blendRatio = value - 3.0f;
        m_blendRatio = m_blendRatio < 1.0f ? m_blendRatio : 1.0f;
        m_speedFactor = 1.0f;
        phase = 4;
    }

    /* phase is always 1 to 4 here. The original tests it all the same, and stores the pair in any
     * case (USA (GUPE8P) 0x802133D4-0x802133F0). */
#ifndef SHADOW_MATCHING
    motions[0] = 0;
    motions[1] = 0;
#endif
    if (phase > 0) {
        motions[0] = s_speedBlendMotions[phase - 1][0];
        motions[1] = s_speedBlendMotions[phase - 1][1];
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
        if (m_phase > 0) {
            m_tail->SetMotion(s_speedBlendTailMotions[m_phase - 1]);
        }
    }
}

/* Goes on with TAILS_JUMP_C when the first one has ended. */
void MotionImpl::PostUpdateSpin() {
    switch (m_phase) {
    case 0:
        if (m_currentMotions[0] == m_requestedMotions[0]) {
            if (IsMotionEnd(m_npcOwner)) {
                m_npcOwner->m_motionWorkFlags.Reset(3);
                m_requestedMotions[0] = TAILS_JUMP_C + (m_firstMotionId - 1);
                m_requestedMotions[1] = -1;
                m_blendFrames = 0.0f;
                m_speedFactor = 1.0f;
                m_phase++;
            }
        }
        break;
    }
}

/* Goes on with TAILS_DAM_M_B when the first one has ended, and with TAILS_DAM_M_C once the
 * character is on the ground. */
void MotionImpl::PostUpdateDamage() {
    switch (m_phase) {
    case 0:
        if (IsMotionEnd(m_npcOwner)) {
            m_npcOwner->m_motionWorkFlags.Reset(3);
            m_requestedMotions[0] = TAILS_DAM_M_B + (m_firstMotionId - 1);
            m_phase++;
        }
        break;
    case 1:
        m_npcOwner->m_motionWorkFlags.Reset(3);
        if (m_npcOwner->m_status.Test(PlayerStatus::OnGround)) {
            m_requestedMotions[0] = TAILS_DAM_M_C + (m_firstMotionId - 1);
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
        if (m_hand) {
            m_hand->Show();
        }
        if (m_tail) {
            m_tail->Show();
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
        if (m_tail) {
            m_tail->Hide();
        }
    }
}

/* Not checked: the allocation of the hands, and that there is a model if there is a motion control
 * (see CollectClumps). The tails keep the matrix of NODE_EXTRA_1, so SetNodes has to come first. */
void MotionImpl::Setup() {
    ResourceManager *res = ResourceManager::Instance();
    int key = m_npcOwner->GetResourceKey();
    unsigned int boneId = res->GetBoneId(key, TailsFile::TAILS_BON);
    m_firstMotionId = res->GetMotionId(key, TailsFile::TAILS_MTP);
    m_playWork = stMtnCreatePlayWork(boneId, 2);
    m_model = NpcMotion::CreateModel(m_npcOwner, m_playWork, key, TailsFile::TAILS_DFF);
    SetNodes(s_nodeIds);
    m_hand = new NpcHand(this, m_npcOwner);
    m_hand->Load(key, s_handIds, 2, GetMaterialParam());
    m_tail = new Tail(this, m_npcOwner, GetMaterialParam());
}

MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner) {
    return new MotionImpl(parent, owner);
}

} // namespace Tails
} // namespace Npc
} // namespace Player
