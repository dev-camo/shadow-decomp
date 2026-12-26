/* Player::Npc::Bee::MotionImpl (class name from RTTI): the motion of Charmy Bee, who has one model,
 * hands (NpcHand) and a feather (Game/BeeFeather.cpp). The names of the file, the functions and the
 * tables are inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/BeeMotion.h"

#include "Game/BeeFeather.h"
/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits at the start of .rodata, .data and .sdata (0x804EFFE8,
 * 0x80545560, 0x805E97B0 in USA (GUPE8P)), as in TVehicleCamera.cpp; without it those three are
 * missing. This file does not use CharaColliBase directly. Revisit when the original inline
 * function behind that RTTI data is found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/NpcHand.h"
#include "Game/NpcMotion.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/ResourceManager.h"
#include "Game/MotionBinding.h"
#include "Game/ClumpUtility.h"
#include "Game/MotionControl.h"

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
CHECK_SIZEOF(MotionImpl, 0x488);

struct StateFunctions {
    /* 0x00 */ MotionImpl::StateFunction preUpdate;
    /* 0x0C */ MotionImpl::StateFunction postUpdate;
};
CHECK_SIZEOF(StateFunctions, 0x18);

/* What belongs to a state. The motions are numbered from 1, and -1 stands for none. */
struct MotionState {
    /* 0x00 */ PlayerMotion::State state;
    /* 0x04 */ int motion;
    /* 0x08 */ int nextMotion; /* once motion has ended */
    /* 0x0C */ int handPair;
    /* 0x10 */ const StateFunctions *functions;
};
CHECK_SIZEOF(MotionState, 0x14);

static StateFunctions s_defaultFunctions = {&MotionImpl::PreUpdateDefault,
                                            &MotionImpl::PostUpdateDefault};
static StateFunctions s_speedBlendFunctions = {&MotionImpl::PreUpdateSpeedBlend, 0};

/* The models of the left and the right hand of each pair, as numbers of files in the character's
 * archive. */
static const int s_handIds[2][2] = {{4, 6}, {5, 7}};

/* Where the nodes of PlayerMotion::Node are (see SetNodes). */
static const int s_nodeIds[PlayerMotion::NODE_MAX] = {
    -1, -1, -1, 24, 24, 28, 28, -1, -1, -1, -1, -1, 1100, -1,
};

static const MotionState s_motionStates[3] = {
    {PlayerMotion::STATE_IDLE, -1, -1, 0, &s_speedBlendFunctions},
    {PlayerMotion::STATE_FIRST_MEET, 10, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_MAX, 0, 0, 0, 0},
};

/* The two motions that PreUpdateSpeedBlend blends for a motion parameter below 1, below 2 and
 * above. The fourth pair is zero and never used. */
static const int s_speedBlendMotions[4][2] = {{8, 12}, {12, 11}, {11, 13}};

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
    if (m_playWork != 0) {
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
    if (m_hand != 0) {
        m_hand->SelectPair(entry->handPair);
    }
}

/* The model is not checked. It has to exist once there is a motion control, because UpdateMotion
 * sets FLAG_UPDATED then. */
void MotionImpl::CollectClumps(std::vector<void *> &objects) {
    if (m_stateFlags.Test(FLAG_UPDATED)) {
        objects.push_back(m_model->GetClump());
        if (m_hand != 0) {
            m_hand->CollectClumps(objects);
        }
        if (m_feather != 0) {
            m_feather->CollectClumps(objects);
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

    if (m_playWork != 0) {
        Vector3 offset = m_npcOwner->GetModelOffset();
        if (m_preUpdateFn != 0) {
            (this->*m_preUpdateFn)();
        }
        SyncBeforeStep(offset);
        stMtnUpdatePlayWork(m_playWork);
        m_stateFlags.Set(FLAG_UPDATED);

        if (m_npcOwner->GetDisappearRatio() < 1.0f) {
            Matrix34 matrix = m_npcOwner->GetDisappearMatrix();
            if (m_model != 0) {
                m_model->Update(&matrix);
            }
        } else {
            if (m_model != 0) {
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
        fn_803563D0(m_npcOwner->m_ground, 2.0f);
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
    int first;
    int second;
    int phase;

    if (value < 1.0f) {
        m_blendRatio = value;
        first = s_speedBlendMotions[0][0];
        second = s_speedBlendMotions[0][1];
        phase = 1;
        m_speedFactor = 1.0f;
    } else if (value < 2.0f) {
        m_blendRatio = value - 1.0f;
        first = s_speedBlendMotions[1][0];
        second = s_speedBlendMotions[1][1];
        phase = 2;
        m_speedFactor = 1.0f;
    } else {
        m_blendRatio = value - 2.0f;
        first = s_speedBlendMotions[2][0];
        second = s_speedBlendMotions[2][1];
        phase = 3;
        m_speedFactor = 1.0f;
    }

    m_requestedMotions[0] = first + (m_firstMotionId - 1);
    m_requestedMotions[1] = second + (m_firstMotionId - 1);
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
        if (m_model != 0) {
            objRpClumpForAllAtomicsToRender(m_model->GetClump());
        }
        if (m_hand != 0) {
            m_hand->Show();
        }
        if (m_feather != 0) {
            m_feather->Show();
        }
    }
}

void MotionImpl::Hide() {
    if (!m_stateFlags.Test(FLAG_HIDDEN)) {
        m_stateFlags.Set(FLAG_HIDDEN);
        if (m_model != 0) {
            objRpClumpForAllAtomicsToHide(m_model->GetClump());
        }
        if (m_hand != 0) {
            m_hand->Hide();
        }
        if (m_feather != 0) {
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
    unsigned int boneId = res->GetBoneId(key, 9);
    m_firstMotionId = res->GetMotionId(key, 11);
    m_playWork = stMtnCreatePlayWork(boneId, 2);
    m_model = NpcMotion::CreateModel(m_npcOwner, m_playWork, key, 2);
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
