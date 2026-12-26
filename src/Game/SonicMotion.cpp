/* Player::Npc::Sonic::MotionImpl (class name from RTTI): the motion of Sonic, who has one model and
 * hands (NpcHand). The names of the file, the functions and the tables are inferred. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/NpcMotion.h"
/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits at the start of .rodata, .data and .sdata (0x804AE9B0,
 * 0x8051FAB0, 0x805E3E50 in USA (GUPE8P)), as in TVehicleCamera.cpp and KnucklesMotion.cpp;
 * without it those three are missing. The include also brings CharaColliBaseCharInfo's RTTI string
 * and type record along with the CharaColliBase data it is there for. This file does not use
 * CharaColliBase directly. Revisit when the original inline function behind that RTTI data is
 * found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/NpcHand.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCalc.h"
/* Matching workaround: nothing in this file uses the player manager. The first copy of its instance
 * pointer (USA (GUPE8P) 0x805EE2E8) and that of the default parameters (0x805EE2F0, see
 * Game/NpcControlNoControl.cpp) stand between the .sbss of Game/WeaponStickBase.cpp and that of
 * Game/NpcControlRestartFollow.cpp (0x805EE2F8). Seven files without other .sbss are linked there.
 * The .sbss of a file starts at a multiple of 8, so the pointers come from two of the seven, which
 * include the classes (see Game/Singleton.h). That this file has the first pointer is inferred: it
 * is the first of the NPC files, and Game/Npc.cpp uses the manager. Revisit if something shows
 * which file it is. */
#include "Game/PlayerManager.h"
#include "Game/ResourceManager.h"
#include "Game/MotionBinding.h"
#include "Game/ClumpUtility.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionControl.h"

namespace Player {
namespace Npc {
namespace Sonic {

class MotionImpl : public NpcMotion {
  public:
    typedef void (MotionImpl::*StateFunction)();

    MotionImpl(Task *parent, const boost::shared_ptr<Npc> &owner) : NpcMotion(parent, owner) {
        m_mode = MODE_SETUP;
        m_model = 0;
        m_hand = 0;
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
    void PreUpdateDirectionalJump();
    void PostUpdateSpin();
    void PostUpdateDamage();

    /* 0x460 */ Mode m_mode;
    /* 0x464 */ MotionBinding *m_model;
    /* 0x468 */ NpcHand *m_hand;
    /* 0x46C */ StateFunction m_preUpdateFn;
    /* 0x478 */ StateFunction m_postUpdateFn;
    /* 0x484 */ u8 field_0x484[4]; /* nothing uses these bytes */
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
static StateFunctions s_directionalJumpFunctions = {&MotionImpl::PreUpdateDirectionalJump, 0};
static StateFunctions s_spinFunctions = {0, &MotionImpl::PostUpdateSpin};
static StateFunctions s_damageFunctions = {0, &MotionImpl::PostUpdateDamage};

/* The models of the left and the right hand of each pair, as numbers of files in the character's
 * archive. */
static const int s_handIds[2][2] = {{3, 5}, {4, 6}};

/* Where the nodes of PlayerMotion::Node are (see SetNodes). */
static const int s_nodeIds[PlayerMotion::NODE_MAX] = {
    -1, -2, 30, 24, 24, 28, 28, 44, 43, 48, 47, 40, -1, -1,
};

static const MotionState s_motionStates[17] = {
    {PlayerMotion::STATE_IDLE, 17, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_RUN, -1, -1, 0, &s_speedBlendFunctions},
    {PlayerMotion::STATE_BRAKE, 3, 4, 1, &s_defaultFunctions},
    {PlayerMotion::STATE_JUMP, 19, -1, 1, &s_defaultFunctions},
    {PlayerMotion::STATE_JUMP_DASH, 13, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_DIRECTIONAL_JUMP, -1, -1, 0, &s_directionalJumpFunctions},
    {PlayerMotion::STATE_SPIN, 20, -1, 0, &s_spinFunctions},
    {PlayerMotion::STATE_FALL, 23, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_LANDING, 24, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_LAUNCH, 13, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_OTTOTTO, 11, -1, 1, &s_defaultFunctions},
    {PlayerMotion::STATE_DAMAGE, 8, -1, 0, &s_damageFunctions},
    {PlayerMotion::STATE_HOMING_JUMP, 25, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_GROUND_ATTACK, 1, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_SLIDING, 2, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_FIRST_MEET, 26, -1, 0, &s_defaultFunctions},
    {PlayerMotion::STATE_MAX, 0, 0, 0, 0},
};

/* The two motions that PreUpdateSpeedBlend blends for a motion parameter below 1, below 2, below 3
 * and above. */
static const int s_speedBlendMotions[4][2] = {{17, 35}, {35, 30}, {30, 27}, {27, 31}};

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

/* Does not delete the hands, which are a task of their own below this one. */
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

        UpdateBodyNodes();
        SyncAfterStep(offset);
        if (m_postUpdateFn != 0) {
            (this->*m_postUpdateFn)();
        }
    }

    m_npcOwner->UpdateGround();
    if (!m_npcOwner->IsHidden()) {
        fn_803563D0(m_npcOwner->m_ground, 4.0f);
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
    } else if (value < 3.0f) {
        m_blendRatio = value - 2.0f;
        first = s_speedBlendMotions[2][0];
        second = s_speedBlendMotions[2][1];
        phase = 3;
        m_speedFactor = 1.0f;
    } else {
        m_blendRatio = value - 3.0f;
        first = s_speedBlendMotions[3][0];
        second = s_speedBlendMotions[3][1];
        m_blendRatio = m_blendRatio < 1.0f ? m_blendRatio : 1.0f;
        phase = 4;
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

/* Chooses the motion by the direction of the jump as the character sees it: 21 for forward and
 * back, 29 for right and 28 for left. Goes on with motion 23 when that has ended. */
void MotionImpl::PreUpdateDirectionalJump() {
    switch (m_phase) {
    case 0: {
        Vector3 direction;
        fn_8040F990(0, &direction, m_owner->m_velocity, m_owner->m_up);
        direction.Normalize();
        switch (GetRelativeDirection(m_owner, direction)) {
        case DIRECTION_FRONT:
        case DIRECTION_BACK:
            m_requestedMotions[0] = 21 + (m_firstMotionId - 1);
            break;
        case DIRECTION_RIGHT:
            m_requestedMotions[0] = 29 + (m_firstMotionId - 1);
            break;
        case DIRECTION_LEFT:
            m_requestedMotions[0] = 28 + (m_firstMotionId - 1);
            break;
        }
        m_requestedMotions[1] = -1;
        m_phase++;
        break;
    }
    case 1:
        if (IsMotionEnd(m_owner)) {
            m_requestedMotions[0] = 23 + (m_firstMotionId - 1);
            m_blendFrames = 10.0f;
            m_phase++;
        }
        break;
    }
}

/* Goes on with motion 22 when the first one has ended. */
void MotionImpl::PostUpdateSpin() {
    switch (m_phase) {
    case 0:
        if (m_currentMotions[0] == m_requestedMotions[0]) {
            if (IsMotionEnd(m_npcOwner)) {
                m_npcOwner->m_motionWorkFlags.Reset(3);
                m_requestedMotions[0] = 22 + (m_firstMotionId - 1);
                m_requestedMotions[1] = -1;
                m_blendFrames = 0.0f;
                m_speedFactor = 1.0f;
                m_phase++;
            }
        }
        break;
    }
}

/* Goes on with motion 9 when the first one has ended, and with motion 10 once the character is on
 * the ground. */
void MotionImpl::PostUpdateDamage() {
    switch (m_phase) {
    case 0:
        if (IsMotionEnd(m_npcOwner)) {
            m_npcOwner->m_motionWorkFlags.Reset(3);
            m_requestedMotions[0] = 9 + (m_firstMotionId - 1);
            m_phase++;
        }
        break;
    case 1:
        m_npcOwner->m_motionWorkFlags.Reset(3);
        if (m_npcOwner->m_status.Test(PlayerStatus::OnGround)) {
            m_requestedMotions[0] = 10 + (m_firstMotionId - 1);
            m_phase++;
        }
        break;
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
    }
}

/* Not checked: the allocation of the hands, and that there is a model if there is a motion control
 * (see CollectClumps). */
void MotionImpl::Setup() {
    ResourceManager *res = ResourceManager::Instance();
    int key = m_npcOwner->GetResourceKey();
    unsigned int boneId = res->GetBoneId(key, 8);
    m_firstMotionId = res->GetMotionId(key, 9);
    m_playWork = stMtnCreatePlayWork(boneId, 2);
    m_model = NpcMotion::CreateModel(m_npcOwner, m_playWork, key, 2);
    m_hand = new NpcHand(this, m_npcOwner);
    m_hand->Load(key, s_handIds, 2, GetMaterialParam());
    SetNodes(s_nodeIds);
}

NpcMotion *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner) {
    return new MotionImpl(parent, owner);
}

} // namespace Sonic
} // namespace Npc
} // namespace Player
