/* Player::Shadow::MotionHand (class name and Task base from RTTI): the models of Shadow's hands and
 * their motions. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerShadowMotionHand.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerShadowMotion.h"
#include "Game/Player/PlayerShadowMotionId.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/GadgetUserData.h"
#include "Game/Motion/MotionBone.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionUtility.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

namespace Player {
namespace Shadow {

namespace {

/* The file of a hand's model, and which of the two skeletons it has: 0 for lte.bon, 1 for rte.bon,
 * or -1 for a hand that does not move (names inferred). Only bonIndex is used. */
struct HandModelInfo {
    /* 0x0 */ const char *name;
    /* 0x4 */ s32 bonIndex;
};
CHECK_SIZEOF(HandModelInfo, 0x8);

/* What belongs to a MotionHand::State: the motions of the left and the right hand (MotionId, -1 for
 * none) and the state that follows when they have ended. A state that follows itself repeats its
 * motions. (Names inferred.) */
struct HandMotionState {
    /* 0x0 */ s32 motions[2];
    /* 0x8 */ MotionHand::State nextState;
};
CHECK_SIZEOF(HandMotionState, 0xC);

static const HandModelInfo s_handModelInfo[HAND_MODEL_MAX] = {
    {"SHADOW_HAND_L.DFF", 0},      {"SHADOW_HAND_R.DFF", 1},    {"SHADOW_HAND_GUN.DFF", -1},
    {"SHADOW_HAND_SWORD.DFF", -1}, {"SHADOW_HAND_BAR.DFF", -1},
};

static const HandMotionState s_handMotionStates[MotionHand::STATE_MAX] = {
    /* STATE_NONE */
    {{-1, -1}, MotionHand::STATE_NONE},
    /* STATE_FIST */
    {{MOTION_LTE_GOO, MOTION_RTE_GOO}, MotionHand::STATE_FIST},
    /* STATE_IDLE */
    {{MOTION_LTE_IDLE, MOTION_RTE_IDLE}, MotionHand::STATE_IDLE},
    /* STATE_IDLE_B */
    {{MOTION_LTE_IDLE_B, MOTION_RTE_IDLE_B}, MotionHand::STATE_IDLE},
    /* STATE_ATTACK */
    {{MOTION_LTE_ATC, MOTION_RTE_ATC}, MotionHand::STATE_NONE},
    /* STATE_HANG */
    {{MOTION_LTE_BRA_IDLE, MOTION_RTE_BRA_IDLE}, MotionHand::STATE_HANG},
    /* STATE_HANG_START */
    {{MOTION_LTE_BRA_A, MOTION_RTE_BRA_A}, MotionHand::STATE_HANG},
    /* STATE_VERTICAL_HANG */
    {{MOTION_LTE_BRA_H_IDLE, MOTION_RTE_BRA_H_IDLE}, MotionHand::STATE_VERTICAL_HANG},
    /* STATE_VERTICAL_HANG_START */
    {{MOTION_LTE_BRA_H_A, MOTION_RTE_BRA_H_A}, MotionHand::STATE_VERTICAL_HANG},
    /* STATE_TURN_OVER */
    {{MOTION_LTE_FLIP_IDLE, MOTION_RTE_FLIP_IDLE}, MotionHand::STATE_TURN_OVER},
    /* STATE_TURN_OVER_START */
    {{MOTION_LTE_FLIP_UP, MOTION_RTE_FLIP_UP}, MotionHand::STATE_TURN_OVER},
    /* STATE_CHAOS_BLAST */
    {{MOTION_LTE_CB, MOTION_RTE_CB}, MotionHand::STATE_NONE},
    /* STATE_CHAOS_CONTROL_START */
    {{MOTION_LTE_CC_A, MOTION_RTE_CC_A}, MotionHand::STATE_CHAOS_CONTROL},
    /* STATE_CHAOS_CONTROL */
    {{MOTION_LTE_CC_B, MOTION_RTE_CC_B}, MotionHand::STATE_CHAOS_CONTROL},
    /* STATE_EXTERNAL */
    {{MOTION_LTE_IDLE_B, MOTION_RTE_IDLE_B}, MotionHand::STATE_EXTERNAL},
};

/* The models of the left and the right hand of each pair. */
static const s32 s_handPairs[4][2] = {
    {HAND_MODEL_LEFT, HAND_MODEL_RIGHT},
    {HAND_MODEL_GUN, HAND_MODEL_RIGHT},
    {HAND_MODEL_SWORD, HAND_MODEL_RIGHT},
    {HAND_MODEL_BAR, HAND_MODEL_RIGHT},
};

/* A hand of a pair (names inferred). Only a hand that has motions has a motion control and a
 * binding. Update moves the model to the hand of the body and steps the motion, if there is one. It
 * returns true when the motion has reached its end. */
struct HandPart {
    HandPart() : m_motionBinding(0), m_clump(0), m_playWork(0) {}
    ~HandPart() {}

    void Destroy();
    bool Update(int side, const PlayerMotionNode *node, const ScaledTime *frameTime);
    void CollectClump(std::vector<void *> &objects);
    void AttachToWorld();
    void Set(RpClump *clump, _stMtnPlayWork *playWork) {
        m_clump = clump;
        m_playWork = playWork;
    }
    void DetachFromWorld() {
        if (m_clump) {
            RpWorld *world = RpClumpGetWorld(m_clump);
            if (world) {
                RpWorldRemoveClump(world, m_clump);
            }
        }
    }

    /* 0x0 */ MotionBinding *m_motionBinding;
    /* 0x4 */ RpClump *m_clump;
    /* 0x8 */ _stMtnPlayWork *m_playWork;
};
CHECK_SIZEOF(HandPart, 0xC);

void HandPart::Destroy() {
    DetachFromWorld();
    m_clump = 0;
    m_playWork = 0;
    if (m_motionBinding) {
        delete m_motionBinding;
        m_motionBinding = 0;
    }
}

bool HandPart::Update(int side, const PlayerMotionNode *node, const ScaledTime *frameTime) {
    if (!m_motionBinding) {
        if (m_clump) {
            RwFrame *frame = reinterpret_cast<RwFrame *>(m_clump->object.parent);
            Matrix34 matrix(*node->matrix);
            matrix.RotateZ(DegreesToRadians(180.0f));
            frame->modelling = ToRwMatrix(matrix);
            RwFrameUpdateObjects(frame);
        }
    } else if (node->matrix) {
        Matrix34 matrix(*node->matrix);
        Vector3 offset;
        stMtnGetPosition(m_playWork, &offset);
        offset = node->position - offset;
        stMtnTranslate(m_playWork, &offset);
        Matrix34 motionMatrix;
        Matrix34ToMotionMatrix(&motionMatrix, &matrix);
        stMtnSetRotationMatrix(m_playWork, &motionMatrix);
        stMtnRequestFrameSpeed(m_playWork, 0, frameTime->scale);
        stMtnUpdatePlayWork(m_playWork);
        m_motionBinding->Update();
        if (stMtnControlWorkFlag(m_playWork, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            return true;
        }
    }

    return false;
}

void HandPart::CollectClump(std::vector<void *> &objects) {
    if (m_clump) {
        objects.push_back(m_clump);
    }
}

void HandPart::AttachToWorld() {
    if (m_clump) {
        WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(worldIndex);
        if (world) {
            SetClumpWorld(world, m_clump);
        }
    }
}

} // namespace

/* See PlayerShadowMotionHand.h, which describes what the functions of MotionHand do with these
 * members (names inferred). */
class MotionHandImpl {
  public:
    MotionHandImpl(const boost::shared_ptr<PlayerBase> &owner, const MotionResources &resources);
    ~MotionHandImpl();

    void SetMotion(MotionHand::State state, float blendFrames) {
        if (m_requestedState != state) {
            m_requestedState = state;
            m_nextState = state;
            m_blendFrames = blendFrames;
        }
    }
    void SetRequestedFrame(float frame) {
        m_requestedFrame = frame;
    }
    void GetPlayWorks(_stMtnPlayWork *&left, _stMtnPlayWork *&right) {
        left = m_playWorks[HAND_MODEL_LEFT];
        right = m_playWorks[HAND_MODEL_RIGHT];
    }
    Matrix34 *FindNodeMatrix(int nodeId) {
        for (u32 i = 0; i < HAND_MODEL_MAX; i++) {
            if (m_playWorks[i]) {
                MotionTransform *transform = stMtnGetNodeTransform(m_playWorks[i], nodeId);
                if (transform) {
                    return &transform->matrix;
                }
            }
        }
        return 0;
    }

    void UpdateModels();
    void CollectClumps(std::vector<void *> &objects);
    void SelectPair(int pair);
    u16 GetMotionId(s32 id) const {
        if (id < 0) {
            return 0xFFFF;
        }
        return static_cast<u16>((m_firstMotionId - 1) + id);
    }
    void SetExternalMotion(const ExternalMotion &motion, float blendFrames);
    void ApplyExternalMotion(u16 leftId, u16 rightId) {
        m_nextState = MotionHand::STATE_EXTERNAL;
        m_requestedState = MotionHand::STATE_EXTERNAL;
        m_currentState = m_nextState;

        stMtnRequestSingleMotion(m_pairs[0][0].m_playWork, leftId);
        stMtnRequestSingleMotion(m_pairs[0][1].m_playWork, rightId);
        stMtnControlWorkFlag(m_pairs[0][0].m_playWork, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
        stMtnControlWorkFlag(m_pairs[0][1].m_playWork, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);

        for (int i = 0; i < 2; i++) {
            HandPart &part = m_pairs[0][i];
            if (part.m_playWork) {
                stMtnControlWorkFlag(part.m_playWork, 0, ST_MTN_FLG_NOTMOVE, ST_MTN_FLAG_CTRL_SET);
                stMtnControlWorkFlag(part.m_playWork, 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_SET);
            }
        }
    }
    void Show();
    void Hide();
    void ApplyPendingMotion();
    void LoadResources();
    void ReleaseResources();

    /* 0x000 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x008 */ MotionHand::State m_nextState;      /* begins in the next step */
    /* 0x00C */ MotionHand::State m_requestedState; /* what was asked for last */
    /* 0x010 */ MotionHand::State m_currentState;   /* whose motions play */
    /* 0x014 */ float m_requestedFrame;             /* -1 for none */
    /* 0x018 */ float m_blendFrames;
    /* 0x01C */ u32 m_firstMotionId; /* the motions are numbered from 1 */
    /* 0x020 */ MotionResources m_resources;
    /* 0x098 */ HandPart *m_activePair;
    /* 0x09C */ HandPart m_pairs[4][2];
    /* 0x0FC */ RpClump *m_clumps[HAND_MODEL_MAX];
    /* 0x110 */ _stMtnPlayWork *m_playWorks[HAND_MODEL_MAX];
};
CHECK_SIZEOF_GC(MotionHandImpl, 0x124);
CHECK_SIZEOF_PS2(MotionHandImpl, 0x11C);

MotionHandImpl::MotionHandImpl(const boost::shared_ptr<PlayerBase> &owner,
                               const MotionResources &resources)
    : m_owner(owner), m_requestedFrame(-1.0f), m_blendFrames(0.0f), m_firstMotionId(0),
      m_resources(resources), m_activePair(0) {
    for (u32 i = 0; i < HAND_MODEL_MAX; i++) {
        m_playWorks[i] = 0;
        m_clumps[i] = 0;
    }

    LoadResources();
    SelectPair(0);
    m_requestedState = MotionHand::STATE_MAX;
    m_currentState = MotionHand::STATE_MAX;
    SetMotion(MotionHand::STATE_NONE, 0.0f);
}

MotionHandImpl::~MotionHandImpl() {
    ReleaseResources();
}

void MotionHandImpl::UpdateModels() {
    if (m_activePair != 0 && m_owner->m_motion) {
        PlayerMotion *motion = m_owner->m_motion;
        bool finished = false;
        PlayerMotionNode *nodes[2];
        nodes[0] = motion->GetNode(PlayerMotion::NODE_LEFT_HAND);
        nodes[1] = motion->GetNode(PlayerMotion::NODE_RIGHT_HAND);

        ApplyPendingMotion();

        for (int i = 0; i < 2; i++) {
            HandPart &part = m_activePair[i];
            if (m_requestedFrame >= 0.0f) {
                stMtnRequestCurrentFrame(part.m_playWork, 0, m_requestedFrame);
            }
            finished |= part.Update(i, nodes[i], m_owner->GetFrameTime());
        }

        m_requestedFrame = -1.0f;
        if (finished) {
            m_nextState = s_handMotionStates[m_currentState].nextState;
        }
    }
}

void MotionHandImpl::CollectClumps(std::vector<void *> &objects) {
    if (m_activePair != 0) {
        for (int i = 0; i < 2; i++) {
            m_activePair[i].CollectClump(objects);
        }
    }
}

void MotionHandImpl::SelectPair(int pair) {
    HandPart *nextPair = m_pairs[pair];
    if (m_activePair != nextPair) {
        if (m_activePair != 0) {
            m_activePair[0].DetachFromWorld();
            m_activePair[1].DetachFromWorld();
        }

        m_activePair = nextPair;
        if (m_activePair != 0) {
            m_activePair[0].AttachToWorld();
            m_activePair[1].AttachToWorld();

            if (m_owner->m_motion) {
                PlayerMotion *motion = m_owner->m_motion;
                ScaledTime zero;
                zero.time = 0.0f;
                zero.scale = 0.0f;
                PlayerMotionNode *nodes[2];
                nodes[0] = motion->GetNode(PlayerMotion::NODE_LEFT_HAND);
                nodes[1] = motion->GetNode(PlayerMotion::NODE_RIGHT_HAND);
                for (int i = 0; i < 2; i++) {
                    m_activePair[i].Update(i, nodes[i], &zero);
                }
            }
        }

        if (m_owner->IsHidden()) {
            Hide();
        }
    }
}

void MotionHandImpl::SetExternalMotion(const ExternalMotion &motion, float) {
    ApplyExternalMotion(static_cast<u16>(motion.leftHand), static_cast<u16>(motion.rightHand));
}

void MotionHandImpl::Show() {
    if (m_activePair != 0) {
        m_activePair[0].AttachToWorld();
        m_activePair[1].AttachToWorld();
    }
}

void MotionHandImpl::Hide() {
    if (m_activePair != 0) {
        m_activePair[0].DetachFromWorld();
        m_activePair[1].DetachFromWorld();
    }
}

void MotionHandImpl::ApplyPendingMotion() {
    if (m_currentState != m_nextState) {
        for (int i = 0; i < 2; i++) {
            HandPart &part = m_pairs[0][i];
            if (part.m_playWork) {
                if (m_blendFrames > 1.0f) {
                    stMtnPrepareBlendWithTarget(part.m_playWork, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
                    stMtnRequestBlendFrame(part.m_playWork, 0, m_blendFrames);
                }

                stMtnRequestSingleMotion(part.m_playWork,
                                         GetMotionId(s_handMotionStates[m_nextState].motions[i]));
                stMtnControlWorkFlag(part.m_playWork, 0, ST_MTN_FLG_NOTMOVE, ST_MTN_FLAG_CTRL_SET);
                stMtnControlWorkFlag(part.m_playWork, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
                if (m_nextState == s_handMotionStates[m_nextState].nextState) {
                    stMtnControlWorkFlag(part.m_playWork, 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_SET);
                }
            }
        }

        m_currentState = m_nextState;
        m_blendFrames = 0.0f;
    }
}

void MotionHandImpl::LoadResources() {
    u32 bonIds[2];
    ResourceManager *manager = ResourceManager::Instance();
    m_owner->GetResourceKey();

    bonIds[0] = BoneFindIdByPath("lte.bon");
    bonIds[1] = BoneFindIdByPath("rte.bon");

    m_firstMotionId =
        manager->GetMotionId(m_resources.motions.resourceKey, m_resources.motions.index);

    for (u32 i = 0; i < HAND_MODEL_MAX; i++) {
        m_playWorks[i] = 0;
        if (m_resources.hands[i].index >= 0) {
            m_clumps[i] = static_cast<RpClump *>(
                manager->GetData(m_resources.hands[i].resourceKey, m_resources.hands[i].index));
        }
        if (m_clumps[i]) {
            m_clumps[i] = RpClumpClone(m_clumps[i]);
            if (m_owner->m_motion) {
                SetClumpMaterialParam(m_clumps[i], m_owner->m_motion->GetMaterialParam());
            }
            s32 bonIndex = s_handModelInfo[i].bonIndex;
            if (bonIndex >= 0) {
                m_playWorks[i] = stMtnCreatePlayWork(bonIds[bonIndex], 1);
            }
        }
    }

    for (int p = 0; p < 4; p++) {
        for (int s = 0; s < 2; s++) {
            HandPart &part = m_pairs[p][s];
            s32 model = s_handPairs[p][s];
            part.Set(m_clumps[model], m_playWorks[model]);
            if (part.m_clump && part.m_playWork) {
                part.m_motionBinding = new MotionBinding(part.m_clump, part.m_playWork);
            } else {
                part.m_motionBinding = 0;
            }
        }
    }
}

void MotionHandImpl::ReleaseResources() {
    for (int p = 0; p < 4; p++) {
        for (int s = 0; s < 2; s++) {
            m_pairs[p][s].Destroy();
        }
    }

    for (u32 i = 0; i < HAND_MODEL_MAX; i++) {
        stMtnDestroyPlayWork(m_playWorks[i]);
        m_playWorks[i] = 0;
        if (m_clumps[i]) {
            RpWorld *world = RpClumpGetWorld(m_clumps[i]);
            if (world) {
                RpWorldRemoveClump(world, m_clumps[i]);
            }
            RpClumpDestroy(m_clumps[i]);
            m_clumps[i] = 0;
        }
    }

    m_activePair = 0;
}

MotionHand::MotionHand(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
                       const MotionResources &resources)
    : Task(parent), m_impl(new MotionHandImpl(owner, resources)) {
    m_name = "MotionHand";
}

MotionHand::~MotionHand() {}

void MotionHand::Update(float) {}

void MotionHand::UpdateModels() {
    m_impl->UpdateModels();
}

void MotionHand::CollectClumps(std::vector<void *> &objects) {
    m_impl->CollectClumps(objects);
}

void MotionHand::SelectPair(int pair) {
    m_impl->SelectPair(pair);
}

void MotionHand::SetMotion(State state, float blendFrames) {
    m_impl->SetMotion(state, blendFrames);
}

void MotionHand::SetExternalMotion(const ExternalMotion &motion, float blendFrames) {
    m_impl->SetExternalMotion(motion, blendFrames);
}

void MotionHand::SetRequestedFrame(float frame) {
    m_impl->SetRequestedFrame(frame);
}

Matrix34 *MotionHand::FindNodeMatrix(int nodeId) {
    return m_impl->FindNodeMatrix(nodeId);
}

void MotionHand::GetPlayWorks(_stMtnPlayWork *&left, _stMtnPlayWork *&right) {
    m_impl->GetPlayWorks(left, right);
}

void MotionHand::Show() {
    m_impl->Show();
}

void MotionHand::Hide() {
    m_impl->Hide();
}

} // namespace Shadow
} // namespace Player
