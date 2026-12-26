/* Player::Shadow::ShadowMotion (class name from RTTI): the motion of Shadow and of the characters
 * of the two-player game. The names of the file, the functions and the tables are inferred.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerShadowMotion.h"
/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits; the original unit's .rodata, .data and .sdata start
 * with that name, base list and ikTarget (0x804B37C8, 0x80521EB0, 0x805E4B00 in USA (GUPE8P)), and
 * without the include all three are missing. This file does not use CharaColliBase directly.
 * Revisit when the original inline function behind that RTTI data is found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GroundRecord.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/PickupCharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerShadowMotionEye.h"
#include "Game/PlayerShadowMotionHand.h"
#include "Game/PlayerShadowMotionId.h"
#include "Game/PlayerShadowMotionSub.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/SetClumpWorld.h"
#include "Game/SharedConstants.h"
#include "Game/ResourceManager.h"
#include "Game/WeaponBase.h"
#include "Game/WeaponItem.h"
#include "Game/MotionBinding.h"
#include "Game/MotionUtility.h"
#include "Game/SafeAcos.h"
#include "Game/ClumpUtility.h"
#include "Game/LandManager.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/ClumpAttribute.h"
#include "Game/fn_8040_random.h"
#include "Game/MotionControl.h"
#include "boost/bind.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include <cmath>

namespace Player {
namespace Shadow {

struct StateFunctions {
    /* 0x00 */ ShadowMotion::StateFunction preUpdate;
    /* 0x0C */ ShadowMotion::StateFunction postUpdate;
};
CHECK_SIZEOF(StateFunctions, 0x18);

/* What belongs to a state. The motions are numbers of MotionId, and -1 stands for none. */
struct MotionState {
    /* 0x0 */ int motion;
    /* 0x4 */ int nextMotion; /* once motion has ended */
    /* 0x8 */ MotionHand::State handState;
    /* 0xC */ const StateFunctions *functions;
};
CHECK_SIZEOF(MotionState, 0x10);

/* From this height on, a fall is a long one. */
static const float s_longFallHeight = MetersToUnits(4.0f);

/* Where the right hand is while the player holds an object, from the shoulder on. */
static Vector3 s_holdOffset(1.4375f, 3.0f, 0.28125f);

/* Where the nodes of PlayerMotion::Node are: the nodes of the skeleton, or -1 for m_effectMatrix,
 * or -2 for m_playerMatrix. A node that the body does not have belongs to the hands, such as 53 and
 * 73, a finger of the right and of the left hand. An android has a weapon in place of the left
 * hand: 9001 is its muzzle, and 9010 the place where the cartridges come out. */
static const int s_nodeIds[3][PlayerMotion::NODE_MAX] = {
    /* CHARACTER_SHADOW and CHARACTER_2P_YELLOW */
    {-1, -2, 30, 24, 53, 28, 73, 44, 43, 48, 47, 40, -1, -1},
    /* CHARACTER_2P_GUN_PINK and CHARACTER_2P_GUN_BLUE */
    {-1, -2, 30, 24, 24, 28, 28, 44, 43, 48, 47, 40, 9001, 9010},
    /* the others */
    {-1, -2, 30, 24, 24, 28, 28, 44, 43, 48, 47, 40, 9001, -1},
};

static StateFunctions s_defaultFunctions = {&ShadowMotion::PreUpdateDefault,
                                            &ShadowMotion::PostUpdateDefault};
static StateFunctions s_idleFunctions = {&ShadowMotion::PreUpdateIdle, 0};
static StateFunctions s_speedBlendFunctions = {&ShadowMotion::PreUpdateSpeedBlend, 0};
static StateFunctions s_parallelMoveFunctions = {&ShadowMotion::PreUpdateParallelMove, 0};
static StateFunctions s_jumpFunctions = {&ShadowMotion::PreUpdateJump, 0};
static StateFunctions s_fallFunctions = {&ShadowMotion::PreUpdateFall, 0};
static StateFunctions s_landingFunctions = {&ShadowMotion::PreUpdateLanding, 0};
static StateFunctions s_directionalJumpFunctions = {&ShadowMotion::PreUpdateDirectionalJump, 0};
static StateFunctions s_spinFunctions = {&ShadowMotion::PreUpdateSpin,
                                         &ShadowMotion::PostUpdateSpin};
static StateFunctions s_hangFunctions = {&ShadowMotion::PreUpdateHang, 0};
static StateFunctions s_verticalHangFunctions = {&ShadowMotion::PreUpdateVerticalHang, 0};
static StateFunctions s_grindFunctions = {&ShadowMotion::PreUpdateGrind, 0};
static StateFunctions s_railSwitchFunctions = {&ShadowMotion::PreUpdateRailSwitch, 0};
static StateFunctions s_throwFunctions = {&ShadowMotion::PreUpdateThrow, 0};
static StateFunctions s_turnOverFunctions = {&ShadowMotion::PreUpdateTurnOver, 0};
static StateFunctions s_homingJumpFunctions = {&ShadowMotion::PreUpdateHomingJump, 0};
static StateFunctions s_grindAttackFunctions = {&ShadowMotion::PreUpdateGrindAttack, 0};
static StateFunctions s_airShotFunctions = {&ShadowMotion::PreUpdateAirShot, 0};
static StateFunctions s_damageFunctions = {&ShadowMotion::PreUpdateDamage,
                                           &ShadowMotion::PostUpdateDamage};
static StateFunctions s_deadFunctions = {&ShadowMotion::PreUpdateDead, 0};
static StateFunctions s_superFunctions = {&ShadowMotion::PreUpdateSuper, 0};
static StateFunctions s_superJumpDashFunctions = {&ShadowMotion::PreUpdateSuperJumpDash, 0};
static StateFunctions s_superDamageFunctions = {&ShadowMotion::PreUpdateSuperDamage, 0};
static StateFunctions s_noFunctions = {0, 0};

/* The rows are those of PlayerMotion::State. */
static const MotionState s_motionStates[PlayerMotion::STATE_MAX] = {
    /* STATE_IDLE */
    {-1, -1, MotionHand::STATE_IDLE, &s_idleFunctions},
    /* STATE_RUN */
    {-1, -1, MotionHand::STATE_FIST, &s_speedBlendFunctions},
    /* STATE_PARALLEL_MOVE */
    {-1, -1, MotionHand::STATE_FIST, &s_parallelMoveFunctions},
    /* STATE_FALL */
    {-1, -1, MotionHand::STATE_NONE, &s_fallFunctions},
    /* STATE_LANDING */
    {-1, -1, MotionHand::STATE_NONE, &s_landingFunctions},
    /* STATE_JUMP */
    {-1, -1, MotionHand::STATE_NONE, &s_jumpFunctions},
    /* STATE_JUMP_DASH */
    {MOTION_SH_FW_JUMP, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_DIRECTIONAL_JUMP */
    {-1, -1, MotionHand::STATE_NONE, &s_directionalJumpFunctions},
    /* STATE_SLIDING */
    {MOTION_SH_ATC_DASH, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_BRAKE */
    {MOTION_SH_BREAK_ALL, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_BRAKE_2 */
    {MOTION_SH_BREAK_A, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_OTTOTTO */
    {MOTION_SH_EDGE_OTTO, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_SPIN */
    {-1, -1, MotionHand::STATE_FIST, &s_spinFunctions},
    /* STATE_EDGE_HANG */
    {MOTION_SH_BRA_A, MOTION_SH_BRA_IDLE, MotionHand::STATE_HANG_START, &s_defaultFunctions},
    /* STATE_HANG */
    {-1, -1, MotionHand::STATE_HANG_START, &s_hangFunctions},
    /* STATE_VERTICAL_HANG */
    {-1, -1, MotionHand::STATE_VERTICAL_HANG_START, &s_verticalHangFunctions},
    /* STATE_WALL_JUMP */
    {MOTION_SH_WALL_JUMP, MOTION_SH_FW_JUMP, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_WALL_HANG_RIGHT */
    {MOTION_SH_WALL_R_A, MOTION_SH_WALL_R, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_WALL_HANG_LEFT */
    {MOTION_SH_WALL_L_A, MOTION_SH_WALL_L, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_WALL_RUN_RIGHT */
    {MOTION_SH_WALL_RUN_R, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_WALL_RUN_LEFT */
    {MOTION_SH_WALL_RUN_L, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_GRIND */
    {-1, -1, MotionHand::STATE_NONE, &s_grindFunctions},
    /* STATE_RAIL_SWITCH */
    {-1, -1, MotionHand::STATE_NONE, &s_railSwitchFunctions},
    /* STATE_GRIND_THROW */
    {MOTION_SH_GLIND_PICK_THROW, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_THROW */
    {-1, -1, MotionHand::STATE_NONE, &s_throwFunctions},
    /* STATE_PICKUP_OBJECT */
    {MOTION_SH_PICK, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_PICKUP_WEAPON */
    {MOTION_SH_BUKI_PICK, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_CAST_WEAPON */
    {MOTION_SH_BUKI_OFF, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_TURN_OVER */
    {-1, -1, MotionHand::STATE_TURN_OVER_START, &s_turnOverFunctions},
    /* STATE_HOMING_JUMP */
    {-1, -1, MotionHand::STATE_NONE, &s_homingJumpFunctions},
    /* STATE_GROUND_ATTACK */
    {MOTION_SH_ATC, -1, MotionHand::STATE_ATTACK, &s_defaultFunctions},
    /* STATE_GROUND_ATTACK_STICK */
    {MOTION_SH_ATC_EDA, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_GRIND_ATTACK */
    {-1, -1, MotionHand::STATE_NONE, &s_grindAttackFunctions},
    /* STATE_AIR_ATTACK */
    {MOTION_SH_JUMP_DRILL, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_AIR_ATTACK_STICK */
    {MOTION_SH_JUMP_DRILL_EDA, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_AIR_SHOT */
    {MOTION_SH_JUMP_GUN, -1, MotionHand::STATE_NONE, &s_airShotFunctions},
    /* STATE_CHAOS_BLAST */
    {MOTION_SH_CB, -1, MotionHand::STATE_CHAOS_BLAST, &s_defaultFunctions},
    /* STATE_CHAOS_CONTROL */
    {MOTION_SH_CC_A, MOTION_SH_CC_B, MotionHand::STATE_CHAOS_CONTROL_START, &s_defaultFunctions},
    /* STATE_LAUNCH */
    {MOTION_SH_FW_JUMP, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_STREAM */
    {MOTION_SH_FLOT, -1, MotionHand::STATE_NONE, &s_defaultFunctions},
    /* STATE_STREAM_HANG */
    {MOTION_SH_BRA_MOVE, -1, MotionHand::STATE_HANG_START, &s_defaultFunctions},
    /* STATE_DAMAGE */
    {MOTION_SH_DAM_M_A, -1, MotionHand::STATE_NONE, &s_damageFunctions},
    /* STATE_DEAD */
    {-1, -1, MotionHand::STATE_NONE, &s_deadFunctions},
    /* STATE_SUPER */
    {-1, -1, MotionHand::STATE_NONE, &s_superFunctions},
    /* STATE_SUPER_JUMP_DASH */
    {-1, -1, MotionHand::STATE_NONE, &s_superJumpDashFunctions},
    /* STATE_SUPER_DAMAGE */
    {-1, -1, MotionHand::STATE_NONE, &s_superDamageFunctions},
    /* STATE_FIRST_MEET */
    {-1, -1, MotionHand::STATE_NONE, &s_noFunctions},
    /* STATE_EXTERNAL */
    {-1, -1, MotionHand::STATE_NONE, &s_noFunctions},
};

/* The callbacks of the nodes (see CreateModel). */
static void UpdateLeftUpperArm(_stMtnCallbackParam *data);
static void UpdateLeftElbow(_stMtnCallbackParam *data);
static void UpdateLeftForearm(_stMtnCallbackParam *data);
static void UpdateLeftHand(_stMtnCallbackParam *data);
static void UpdateRightUpperArm(_stMtnCallbackParam *data);
static void UpdateRightElbow(_stMtnCallbackParam *data);
static void UpdateRightForearm(_stMtnCallbackParam *data);
static void UpdateRightHand(_stMtnCallbackParam *data);
static void UpdateHead(_stMtnCallbackParam *data);
static void UpdateRightThigh(_stMtnCallbackParam *data);
static void UpdateRightShin(_stMtnCallbackParam *data);
static void UpdateRightFoot(_stMtnCallbackParam *data);
static void UpdateLeftThigh(_stMtnCallbackParam *data);
static void UpdateLeftShin(_stMtnCallbackParam *data);
static void UpdateLeftFoot(_stMtnCallbackParam *data);

ShadowMotion::ShadowMotion(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
                           const MotionResources &resources)
    : PlayerMotion(parent, owner), m_mode(MODE_SETUP), m_resources(resources) {
    m_motionBinding = 0;
    m_preUpdateFn = 0;
    m_postUpdateFn = 0;
    m_motionHand = 0;
    m_motionEye = 0;
    m_motionSub = 0;
}

ShadowMotion::~ShadowMotion() {
    DestroyModel();
}

void ShadowMotion::Update(float dt) {
    m_deltaTime = dt;
    UpdateVisibility();
    PlayerMotion::Update(m_deltaTime);
    if (m_owner->m_status.Test(PlayerStatus::HoldObject) &&
        m_owner->m_status.Test(PlayerStatus::PickupFinished)) {
        SetHoldTarget();
    } else {
        ClearIKTarget(LIMB_RIGHT_ARM);
    }
    switch (m_mode) {
    case MODE_SETUP:
        TrySetup();
        break;
    case MODE_RUN:
        UpdateMotion(m_deltaTime);
        break;
    }
}

void ShadowMotion::SetMotion(State state, float blendFrames) {
    if (!m_owner->m_status.Test(PlayerStatus::Electric) && m_motionState != state) {
        m_previousMotionState = m_motionState;
        m_motionState = state;
        m_blendFrames = blendFrames;
        m_speedFactor = 1.0f;
        const MotionState *entry = &s_motionStates[m_motionState];
        if (entry->motion >= 0) {
            m_requestedMotions[0] = entry->motion + (m_firstMotionId - 1);
            m_requestedMotions[1] = -1;
        }
        m_preUpdateFn = entry->functions->preUpdate;
        m_postUpdateFn = entry->functions->postUpdate;
        m_phase = 0;
        m_owner->m_motionWorkFlags.Clear();
        if (m_motionHand != 0) {
            m_motionHand->SetMotion(entry->handState, m_blendFrames);
        }
    }
}

void ShadowMotion::CollectClumps(std::vector<void *> &objects) {
    if (m_stateFlags.Test(FLAG_UPDATED)) {
        objects.push_back(m_motionBinding->GetClump());
        m_motionHand->CollectClumps(objects);
        m_motionEye->CollectClumps(objects);
        if (m_motionSub != 0) {
            m_motionSub->CollectClumps(objects);
        }
    }
}

void ShadowMotion::Show() {
    if (m_stateFlags.Test(FLAG_HIDDEN)) {
        m_stateFlags.Reset(FLAG_HIDDEN);
        if (m_motionBinding != 0) {
            objRpClumpForAllAtomicsToRender(m_motionBinding->GetClump());
        }
        if (m_motionHand != 0) {
            m_motionHand->Show();
        }
        if (m_motionEye != 0) {
            m_motionEye->Show();
        }
        if (m_motionSub != 0) {
            m_motionSub->Show();
        }
        if (m_owner->m_weapon != 0) {
            m_owner->m_weapon->UnkSlot14();
        }
    }
}

void ShadowMotion::Hide() {
    if (!m_stateFlags.Test(FLAG_HIDDEN)) {
        m_stateFlags.Set(FLAG_HIDDEN);
        if (m_motionBinding != 0) {
            objRpClumpForAllAtomicsToHide(m_motionBinding->GetClump());
        }
        if (m_motionHand != 0) {
            m_motionHand->Hide();
        }
        if (m_motionEye != 0) {
            m_motionEye->Hide();
        }
        if (m_motionSub != 0) {
            m_motionSub->Hide();
        }
        if (m_owner->m_weapon != 0) {
            m_owner->m_weapon->UnkSlot13();
        }
    }
}

void ShadowMotion::SelectHandPair(int pair) {
    if (m_motionHand != 0) {
        m_motionHand->SelectPair(pair);
    }
}

void ShadowMotion::SetExternalMotion(const ExternalMotion &motion, float blendFrames) {
    SetMotion(STATE_EXTERNAL, blendFrames);
    m_blendFrames = blendFrames;
    m_requestedMotions[0] = motion.body;
    if (m_motionHand != 0) {
        m_motionHand->SetExternalMotion(motion, blendFrames);
    }
}

void ShadowMotion::ClearIKTarget(Limb limb) {
    if (m_ikTargets[limb].m_isSet) {
        m_ikTargets[limb].m_isSet = false;
        m_ikTargets[limb].m_callback.Clear();
        m_ikTargets[limb].m_weight = 0.0f;
    }
}

void ShadowMotion::SetIKTarget(Limb limb, const Matrix34 &target) {
    m_ikTargets[limb].m_isSet = true;
    m_ikTargets[limb].m_matrix = target;
    m_ikTargets[limb].m_callback.Clear();
    m_ikTargets[limb].m_weight = 1.0f;
}

void ShadowMotion::SetIKTarget(Limb limb, const IKEventCallback &callback) {
    m_ikTargets[limb].m_isSet = true;
    m_ikTargets[limb].m_callback = callback;
    m_ikTargets[limb].m_weight = 1.0f;
}

void ShadowMotion::SetIKWeight(Limb limb, float weight) {
    m_ikTargets[limb].m_weight = weight;
}

float ShadowMotion::GetIKWeight(Limb limb) {
    return m_ikTargets[limb].m_weight;
}

void ShadowMotion::GetHandPlayWorks(_stMtnPlayWork *&left, _stMtnPlayWork *&right) {
    if (m_motionHand != 0) {
        m_motionHand->GetPlayWorks(left, right);
    }
}

int ShadowMotion::GetEyelidFrame() {
    if (m_motionEye != 0) {
        return m_motionEye->GetEyelidFrame();
    }
    return 0;
}

void ShadowMotion::TrySetup() {
    ResourceManager *manager = ResourceManager::Instance();
    int key = m_owner->GetResourceKey();
    if (manager->GetLoadState(key) == Resource::LOAD_FINISHED) {
        CreateModel();
        m_motionHand = new MotionHand(this, m_owner, m_resources);
        m_motionEye = new MotionEye(this, m_owner, m_resources);
        m_motionSub = CreateMotionSub(this, m_owner);
        SetNodes();
        m_mode = MODE_RUN;
        m_owner->m_status.Set(PlayerStatus::Loaded2);
        m_owner->m_status.Set(PlayerStatus::Loaded1);
        State state = m_motionState;
        if (state != STATE_MAX) {
            m_motionState = STATE_MAX;
            SetMotion(state, 0.0f);
        }
    }
}

/* The root of the motion is half a metre below the player's position. When the motion moves the
 * root, the player goes with it, unless the function of the state has turned that off
 * (m_usesRootMotion). */
void ShadowMotion::UpdateMotion(float dt) {
    m_stateFlags.Reset(FLAG_UPDATED);
    if (m_playWork != 0) {
        m_playerMatrix = m_owner->m_smoothNormalMatrix;
        m_playerMatrix.RotateY(m_owner->m_rotation.y);
        m_playerMatrix.RotateX(m_owner->m_rotation.x);
        m_playerMatrix.RotateZ(m_owner->m_rotation.z);
        m_effectMatrix = m_playerMatrix;
        Vector3 offset;
        offset = m_playerMatrix * Vector3(0.0f, MetersToUnits(-0.5f), 0.0f);
        m_usesRootMotion = true;
        if (m_preUpdateFn) {
            (this->*m_preUpdateFn)();
        }
        Vector3 root;
        stMtnGetPosition(m_playWork, &root);
        root = m_owner->m_position + offset - root;
        stMtnTranslate(m_playWork, &root);
        Matrix34 matrix;
        Matrix34ToMotionMatrix(&matrix, &m_playerMatrix);
        stMtnSetRotationMatrix(m_playWork, &matrix);
        Vector3 effectOffset;
        effectOffset = m_effectMatrix * Vector3(0.0f, MetersToUnits(0.12f), -MetersToUnits(0.16f));
        SetTranslation(&m_effectMatrix, m_owner->m_position + effectOffset);
        SetTranslation(&m_playerMatrix, m_owner->m_position);
        ApplyRequestedMotions();
        if (m_requestedFrame >= 0.0f) {
            stMtnRequestCurrentFrame(m_playWork, 0, m_requestedFrame);
            m_motionHand->SetRequestedFrame(m_requestedFrame);
            m_requestedFrame = -1.0f;
            m_frameSpeed = 0.0f;
        } else {
            m_frameSpeed = CalcFrameSpeed();
        }
        stMtnRequestFrameSpeed(m_playWork, 0, m_frameSpeed);
        stMtnUpdatePlayWork(m_playWork);
        if (m_motionBinding != 0) {
            m_motionBinding->Update();
        }
        UpdateBodyNodes();
        m_stateFlags.Set(FLAG_UPDATED);
        if (m_usesRootMotion) {
            Vector3 position;
            stMtnGetPosition(m_playWork, &position);
            m_owner->m_rootMove = position - offset - m_owner->m_position;
            m_owner->m_position = position - offset;
        } else {
            m_owner->m_rootMove.Clear();
        }
        DispatchMotionEvents();
        if (m_postUpdateFn) {
            (this->*m_postUpdateFn)();
        }
    }
    m_motionHand->UpdateModels();
    m_motionEye->UpdateModels();
    if (m_motionSub != 0) {
        m_motionSub->UpdateModels();
    }
    UpdateHandNodes();
    m_owner->UpdateGround();
    if (!m_owner->m_status.Test(PlayerStatus::Hidden) &&
        !m_owner->m_status.Test(PlayerStatus::InVehicle)) {
        fn_803563D0(m_owner->m_ground, 4.0f);
    }
}

void ShadowMotion::UpdateVisibility() {
    bool visible = true;
    if (m_owner->IsHidden()) {
        visible = false;
    }
    if (m_owner->m_status.Test(PlayerStatus::InvincibleForTime)) {
        if (++m_blinkCount & 1) {
            visible = false;
        }
    }
    if (visible) {
        Show();
    } else {
        Hide();
    }
}

/* Not checked: that RpClumpClone makes a clone. Without a motion control nothing keeps the clone,
 * and it stays in its world. */
void ShadowMotion::CreateModel() {
    ResourceManager *manager = ResourceManager::Instance();
    m_owner->GetResourceKey();
    unsigned int boneId =
        manager->GetBoneId(m_resources.bones.resourceKey, m_resources.bones.index);
    m_firstMotionId =
        manager->GetMotionId(m_resources.motions.resourceKey, m_resources.motions.index);
    RpClump *clump = static_cast<RpClump *>(
        manager->GetData(m_resources.body.resourceKey, m_resources.body.index));
    if (clump != 0) {
        clump = RpClumpClone(clump);
        LandManager *worlds = LandManager::Instance();
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(clump));
        SetClumpWorld(worlds->GetWorld(index), clump);
        SetClumpMaterialParam(clump, GetMaterialParam());
    }
    m_playWork = stMtnCreatePlayWork(boneId, 2);
    if (m_playWork != 0) {
        if (clump != 0) {
            m_motionBinding = new MotionBinding(clump, m_playWork);
        }
        stMtnSetNodeCallback(m_playWork, 25, UpdateLeftUpperArm, this);
        stMtnSetNodeCallback(m_playWork, 26, UpdateLeftElbow, this);
        stMtnSetNodeCallback(m_playWork, 27, UpdateLeftForearm, this);
        stMtnSetNodeCallback(m_playWork, 28, UpdateLeftHand, this);
        stMtnSetNodeCallback(m_playWork, 21, UpdateRightUpperArm, this);
        stMtnSetNodeCallback(m_playWork, 22, UpdateRightElbow, this);
        stMtnSetNodeCallback(m_playWork, 23, UpdateRightForearm, this);
        stMtnSetNodeCallback(m_playWork, 24, UpdateRightHand, this);
        stMtnSetNodeCallback(m_playWork, 30, UpdateHead, this);
        stMtnSetNodeCallback(m_playWork, 41, UpdateRightThigh, this);
        stMtnSetNodeCallback(m_playWork, 42, UpdateRightShin, this);
        stMtnSetNodeCallback(m_playWork, 43, UpdateRightFoot, this);
        stMtnSetNodeCallback(m_playWork, 45, UpdateLeftThigh, this);
        stMtnSetNodeCallback(m_playWork, 46, UpdateLeftShin, this);
        stMtnSetNodeCallback(m_playWork, 47, UpdateLeftFoot, this);
    }
}

void ShadowMotion::DestroyModel() {
    RpClump *clump = 0;
    if (m_motionBinding != 0) {
        clump = m_motionBinding->GetClump();
        delete m_motionBinding;
    }
    if (m_playWork != 0) {
        stMtnDestroyPlayWork(m_playWork);
    }
    if (clump != 0) {
        RpWorld *world = RpClumpGetWorld(clump);
        if (world != 0) {
            RpWorldRemoveClump(world, clump);
        }
        RpClumpDestroy(clump);
    }
    m_motionBinding = 0;
    m_playWork = 0;
}

void ShadowMotion::SetNodes() {
    if (m_playWork != 0) {
        int group;
        switch (m_owner->GetCharacter()) {
        case CHARACTER_SHADOW:
        case CHARACTER_2P_YELLOW:
            group = 0;
            break;
        case CHARACTER_2P_GUN_PINK:
        case CHARACTER_2P_GUN_BLUE:
            group = 1;
            break;
        default:
            group = 2;
            break;
        }
        const int *ids = s_nodeIds[group];
        for (int i = 0; i < NODE_MAX; i++) {
            int id = ids[i];
            bool isBodyNode = true;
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
                if (transform == 0) {
                    matrix = m_motionHand->FindNodeMatrix(id);
                    isBodyNode = false;
                } else {
                    matrix = &transform->matrix;
                }
                break;
            }
            }
            m_nodes[i].matrix = matrix;
            m_nodes[i].isBodyNode = isBodyNode;
        }
    }
}

/* The callback belongs to the node of the shoulder, whose position is the starting point. */
void ShadowMotion::GetHoldTarget(IKEventArgs &args) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, args.param->matrix);
    Vector3 target;
    target = m_owner->TransformDirection(s_holdOffset);
    target += GetTranslation(&matrix);
    *args.targetPosition = target;
}

void ShadowMotion::SetHoldTarget() {
    SetIKTarget(LIMB_RIGHT_ARM, boost::bind(&ShadowMotion::GetHoldTarget, this, _1));
}

void ShadowMotion::PreUpdateDefault() {
    switch (m_phase) {
    case 0:
        if (m_currentMotions[0] == m_requestedMotions[0]) {
            SetMotionProgress(0.0f);
        }
        m_phase++;
        break;
    }
}

void ShadowMotion::PostUpdateDefault() {
    switch (m_phase) {
    case 1: {
        const MotionState *entry = &s_motionStates[m_motionState];
        if (entry->nextMotion >= 0) {
            if (IsMotionEnd(m_owner)) {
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

/* Stands in the pose for the player's weapon. A shot plays MOTION_SH_FIRE_M, or MOTION_SH_FIRE_S
 * when its recoil (fn_8005B904) is 0.7 or less. A negative parameter plays a short motion once:
 * MOTION_SH_IDLE_F below -1.5, else MOTION_SH_IDLE_B. */
void ShadowMotion::PreUpdateIdle() {
    switch (m_phase) {
    case 0:
        if (m_currentMotions[0] == MOTION_SH_FIRE_M + (m_firstMotionId - 1) ||
            m_currentMotions[0] == MOTION_SH_FIRE_S + (m_firstMotionId - 1)) {
            m_phase = 2;
            break;
        }
    case 1: {
        int motion = MOTION_SH_IDLE;
        if (m_owner->m_status.Test(PlayerStatus::HasWeapon)) {
            switch (m_owner->m_weapon->UnkSlot6()) {
            case Weapon::Type::Stick:
                motion = MOTION_SH_IDLE_EDA;
                break;
            default:
                motion = MOTION_SH_IDLE_GUN;
                break;
            }
        }
        m_requestedMotions[0] = motion + (m_firstMotionId - 1);
        m_phase = 3;
        break;
    }
    case 2:
        if (IsMotionEnd(m_owner)) {
            m_phase = 1;
        }
    case 3:
        if (m_owner->m_weapon != 0 && m_owner->m_weapon->UnkSlot17()) {
            if (fn_8005B904(m_owner->m_weapon->UnkSlot5()) > 0.7f) {
                m_requestedMotions[0] = MOTION_SH_FIRE_M + (m_firstMotionId - 1);
            } else {
                m_requestedMotions[0] = MOTION_SH_FIRE_S + (m_firstMotionId - 1);
            }
            if (m_phase == 2) {
                SetMotionProgress(0.0f);
            }
            m_phase = 2;
        }
        break;
    }
    if (m_motionParameter < 0.0f) {
        if (m_motionParameter < -1.5f) {
            m_requestedMotions[0] = MOTION_SH_IDLE_F + (m_firstMotionId - 1);
        } else {
            m_requestedMotions[0] = MOTION_SH_IDLE_B + (m_firstMotionId - 1);
            if (m_motionHand != 0) {
                m_motionHand->SetMotion(MotionHand::STATE_IDLE_B, 0.0f);
            }
        }
        m_motionParameter = 0.0f;
        m_phase = 2;
    }
    m_requestedMotions[1] = -1;
    m_usesRootMotion = false;
}

/* Blends two motions for the speed of a run. Behavior::Ground turns the speed into the motion
 * parameter: its whole part chooses the pair, and the fraction is the part of the second motion (at
 * most 1 with the last pair). A new pair starts at the point of the step at which the old one
 * was. */
void ShadowMotion::PreUpdateSpeedBlend() {
    /* The pairs, without and with an object in the hand. */
    static const int motions[2][4][2] = {
        {{MOTION_SH_IDLE, MOTION_SH_WALK},
         {MOTION_SH_WALK, MOTION_SH_RUN},
         {MOTION_SH_RUN, MOTION_SH_SLOW_SKATE},
         {MOTION_SH_SLOW_SKATE, MOTION_SH_HIGH_SKATE}},
        {{MOTION_SH_PICK_IDLE, MOTION_SH_PICK_WALK},
         {MOTION_SH_PICK_WALK, MOTION_SH_RUN},
         {MOTION_SH_RUN, MOTION_SH_RUN},
         {MOTION_SH_RUN, MOTION_SH_RUN}},
    };
    int holdsObject = m_owner->m_status.Test(PlayerStatus::HoldObject) ? 1 : 0;
    float speed = m_motionParameter;
    MotionHand::State handState;
    int first;
    int second;
    int phase;
    if (speed < 1.0f) {
        m_blendRatio = speed;
        phase = 1;
        m_speedFactor = 1.0f;
        first = motions[holdsObject][0][0];
        second = motions[holdsObject][0][1];
        handState = MotionHand::STATE_FIST;
    } else if (speed < 2.0f) {
        phase = 2;
        m_blendRatio = speed - 1.0f;
        handState = MotionHand::STATE_FIST;
        first = motions[holdsObject][1][0];
        m_speedFactor = 1.0f;
        second = motions[holdsObject][1][1];
    } else if (speed < 3.0f) {
        phase = 3;
        m_blendRatio = speed - 2.0f;
        handState = MotionHand::STATE_NONE;
        first = motions[holdsObject][2][0];
        m_speedFactor = 1.0f;
        second = motions[holdsObject][2][1];
    } else {
        m_blendRatio = speed - 3.0f;
        first = motions[holdsObject][3][0];
        second = motions[holdsObject][3][1];
        m_blendRatio = m_blendRatio < 1.0f ? m_blendRatio : 1.0f;
        phase = 4;
        handState = MotionHand::STATE_NONE;
        m_speedFactor = 1.0f;
    }
    m_requestedMotions[0] = first + (m_firstMotionId - 1);
    if (second >= 0) {
        m_requestedMotions[1] = second + (m_firstMotionId - 1);
    } else {
        m_blendRatio = 0.0f;
        m_requestedMotions[1] = -1;
    }
    if (m_phase != phase) {
        if (m_phase > 0) {
            m_blendFrames = 0.0f;
            float progress = GetMotionProgress();
            ApplyRequestedMotions();
            SetMotionProgress(progress);
        }
        if (m_motionHand != 0) {
            m_motionHand->SetMotion(handState, 10.0f);
        }
        m_phase = phase;
    }
}

/* The player looks in one direction and runs in another. Blends the two motions whose directions
 * are next to that of the run. The parameter is their speed. */
void ShadowMotion::PreUpdateParallelMove() {
    Vector3 forward(m_owner->GetForward());
    Vector3 moveDirection(m_owner->m_velocity.Normalized());
    Vector3 left(Cross(m_owner->m_normal, moveDirection).Normalized());
    float dot = Dot(forward, moveDirection);
    int first;
    int second;
    if (dot > 0.0f) {
        first = MOTION_SH_RUN;
        m_blendRatio = 1.0f - dot;
        if (Dot(forward, left) > 0.0f) {
            second = MOTION_SH_RUN_R;
        } else {
            second = MOTION_SH_RUN_L;
        }
    } else if (dot > -0.5f) {
        if (Dot(forward, left) > 0.0f) {
            first = MOTION_SH_RUN_B_R;
            second = MOTION_SH_RUN_R;
        } else {
            first = MOTION_SH_RUN_B_L;
            second = MOTION_SH_RUN_L;
        }
        m_blendRatio = 2.0f * (0.5f + dot);
    } else {
        first = MOTION_SH_RUN_B;
        if (Dot(forward, left) > 0.0f) {
            second = MOTION_SH_RUN_B_R;
        } else {
            second = MOTION_SH_RUN_B_L;
        }
        m_blendRatio = 2.0f * (1.0f + dot);
    }
    int motion0;
    int motion1;
    int base = m_firstMotionId - 1;
    motion0 = first + base;
    motion1 = second + base;
    m_speedFactor = m_motionParameter;
    if (m_requestedMotions[0] != motion0 || m_requestedMotions[1] != motion1) {
        m_requestedMotions[0] = motion0;
        m_requestedMotions[1] = motion1;
        float progress = GetMotionProgress();
        ApplyRequestedMotions();
        SetMotionProgress(progress);
    }
}

/* The faster the player moves forwards, the more of MOTION_SH_JUMP_FA is blended in; from a speed
 * of 700 on, all of it. There is only one motion for a player who holds an object. */
void ShadowMotion::PreUpdateJump() {
    switch (m_phase) {
    case 0: {
        if (m_owner->m_status.Test(PlayerStatus::HoldObject)) {
            m_requestedMotions[0] = MOTION_SH_JUMP_THROW_A + (m_firstMotionId - 1);
            m_requestedMotions[1] = -1;
        } else {
            m_requestedMotions[0] = MOTION_SH_JUMP_A + (m_firstMotionId - 1);
            m_requestedMotions[1] = MOTION_SH_JUMP_FA + (m_firstMotionId - 1);
        }
        Vector3 forward(m_owner->GetForward());
        m_blendRatio = Dot(forward, m_owner->m_velocity) / 700.0f;
        if (m_blendRatio > 1.0f) {
            m_blendRatio = 1.0f;
        }
        m_phase++;
        break;
    }
    }
}

/* Changes to MOTION_SH_JUMP_D for good once the ground is far enough away. After a spin, the fall
 * begins when the motion of the spin has ended. */
void ShadowMotion::PreUpdateFall() {
    switch (m_phase) {
    case 0:
        if (m_requestedMotions[0] == MOTION_SH_JUMP_C + (m_firstMotionId - 1)) {
            m_phase = 100;
            break;
        }
    case 1: {
        GroundRecord *ground = m_owner->m_ground;
        if (!ground->isFound || ground->distance >= s_longFallHeight) {
            m_requestedMotions[0] = MOTION_SH_JUMP_D + (m_firstMotionId - 1);
            m_phase = 500;
        } else {
            m_requestedMotions[0] = MOTION_SH_JUMP_02_D + (m_firstMotionId - 1);
        }
        break;
    }
    case 100:
        if (IsMotionEnd(m_owner)) {
            m_phase = 1;
        }
        break;
    case 500:
        break;
    }
    m_requestedMotions[1] = -1;
}

/* A long fall has a landing of its own. The motion of a ground attack goes on instead. */
void ShadowMotion::PreUpdateLanding() {
    if (m_phase == 0) {
        if (m_currentMotions[0] != MOTION_SH_ATC + (m_firstMotionId - 1)) {
            if (m_currentMotions[0] == MOTION_SH_JUMP_D + (m_firstMotionId - 1)) {
                m_requestedMotions[0] = MOTION_SH_JUMP_E + (m_firstMotionId - 1);
            } else {
                m_requestedMotions[0] = MOTION_SH_JUMP_02_E + (m_firstMotionId - 1);
            }
        }
        m_requestedMotions[1] = -1;
        m_phase++;
    }
}

/* Chooses the motion by the direction of the jump as the player sees it. When it has ended, the
 * motion of a fall follows. */
void ShadowMotion::PreUpdateDirectionalJump() {
    switch (m_phase) {
    case 0: {
        Vector3 direction;
        SplitVector(0, &direction, m_owner->m_velocity, m_owner->m_up);
        direction.Normalize();
        switch (GetRelativeDirection(m_owner, direction)) {
        case DIRECTION_FRONT:
        case DIRECTION_BACK:
            m_requestedMotions[0] = MOTION_SH_JUMP_BACK + (m_firstMotionId - 1);
            break;
        case DIRECTION_RIGHT:
            m_requestedMotions[0] = MOTION_SH_RUN_R_JUMP + (m_firstMotionId - 1);
            break;
        case DIRECTION_LEFT:
            m_requestedMotions[0] = MOTION_SH_RUN_L_JUMP + (m_firstMotionId - 1);
            break;
        }
        m_requestedMotions[1] = -1;
        m_phase++;
        break;
    }
    case 1:
        if (IsMotionEnd(m_owner)) {
            m_requestedMotions[0] = MOTION_SH_JUMP_02_D + (m_firstMotionId - 1);
            m_blendFrames = 10.0f;
            m_phase++;
        }
        break;
    }
}

/* Rolls up, with the same part of a second motion as in the jump. When that has ended,
 * PostUpdateSpin goes on with MOTION_SH_JUMP_C, in which the player stays rolled up. */
void ShadowMotion::PreUpdateSpin() {
    if (m_phase == 0) {
        if (m_requestedMotions[0] == MOTION_SH_JUMP_C + (m_firstMotionId - 1)) {
            m_phase = 2;
            return;
        }
        if (m_requestedMotions[0] == MOTION_SH_JUMP_A + (m_firstMotionId - 1) &&
            m_requestedMotions[1] == MOTION_SH_JUMP_FA + (m_firstMotionId - 1)) {
            m_requestedMotions[0] = MOTION_SH_JUMP_B + (m_firstMotionId - 1);
            m_requestedMotions[1] = MOTION_SH_JUMP_FB + (m_firstMotionId - 1);
        } else {
            m_requestedMotions[0] = MOTION_SH_JUMP_B + (m_firstMotionId - 1);
            m_requestedMotions[1] = -1;
        }
        m_blendFrames = 0.0f;
        m_speedFactor = 1.0f;
        m_phase = 1;
    }
}

void ShadowMotion::PostUpdateSpin() {
    switch (m_phase) {
    case 1:
        if (m_currentMotions[0] == m_requestedMotions[0] && IsMotionEnd(m_owner)) {
            m_owner->m_motionWorkFlags.Reset(3);
            m_requestedMotions[0] = MOTION_SH_JUMP_C + (m_firstMotionId - 1);
            m_requestedMotions[1] = -1;
            m_blendFrames = 0.0f;
            m_speedFactor = 1.0f;
            m_phase++;
        }
        break;
    }
}

/* Hangs at a line. The player moves along it in an update with a parameter: to the right when it is
 * positive, else to the left. */
void ShadowMotion::PreUpdateHang() {
    int motion = -1;
    switch (m_phase) {
    case 0: {
        int start = MOTION_SH_BRA_A;
        if (m_requestedMotions[0] == MOTION_SH_BRA_MOVE + (m_firstMotionId - 1)) {
            start = MOTION_SH_BRA_IDLE;
        }
        motion = start;
        m_phase++;
        break;
    }
    case 1:
        if (IsMotionEnd(m_owner)) {
            motion = MOTION_SH_BRA_IDLE;
        }
        if (m_motionParameter > 0.0f) {
            motion = MOTION_SH_BRA_R;
        } else if (m_motionParameter < 0.0f) {
            motion = MOTION_SH_BRA_L;
        }
        break;
    }
    if (motion >= 0) {
        m_requestedMotions[0] = motion + (m_firstMotionId - 1);
    }
    m_requestedMotions[1] = -1;
    m_motionParameter = 0.0f;
}

/* Hangs at a vertical line. A positive parameter lets the player climb, and a negative one slide
 * down until an update has none. */
void ShadowMotion::PreUpdateVerticalHang() {
    int motion = -1;
    switch (m_phase) {
    case 0:
        motion = MOTION_SH_BRA_H_A;
        m_phase++;
        break;
    case 1:
        if (IsMotionEnd(m_owner)) {
            motion = MOTION_SH_BRA_H_IDLE;
        }
        if (m_motionParameter > 0.0f) {
            motion = MOTION_SH_BRA_H_UP;
        } else if (m_motionParameter < 0.0f) {
            motion = MOTION_SH_BRA_H_DWN;
            m_phase = 100;
        }
        break;
    case 100:
        if (m_motionParameter < 0.0f) {
            break;
        }
        motion = MOTION_SH_BRA_H_DWN_STOP;
        m_phase = 1;
        break;
    }
    if (motion >= 0) {
        m_requestedMotions[0] = motion + (m_firstMotionId - 1);
    }
    m_requestedMotions[1] = -1;
    m_motionParameter = 0.0f;
}

/* The player looks backwards on the rail while the parameter is negative, and turns round when that
 * changes. The landing on the rail is left out after a throw or an attack. Phases: 100 forwards,
 * 200 turns to look backwards, 300 backwards, 400 turns to look forwards. In 101 and 301 a landing
 * or a turn has to end first. */
void ShadowMotion::PreUpdateGrind() {
    int motion = -1;
    switch (m_phase) {
    case 0:
        if (m_motionParameter < 0.0f) {
            if (m_previousMotionState == STATE_GRIND_ATTACK ||
                m_previousMotionState == STATE_GRIND_THROW) {
                m_phase = 300;
            } else {
                m_phase = 301;
                motion = MOTION_SH_GLIND_BK_LAND;
            }
        } else {
            if (m_previousMotionState == STATE_GRIND_ATTACK ||
                m_previousMotionState == STATE_GRIND_THROW) {
                m_phase = 100;
            } else {
                m_phase = 101;
                motion = MOTION_SH_GLIND_LAND;
            }
        }
        break;
    case 100:
        motion = MOTION_SH_GLIND;
    case 101:
        if (IsMotionEnd(m_owner)) {
            m_phase = 100;
        }
        if (m_motionParameter < 0.0f) {
            m_phase = 200;
        }
        break;
    case 200:
        m_blendFrames = 0.0f;
        m_phase = 301;
        motion = MOTION_SH_GLIND_FLIP_BK;
        break;
    case 300:
        motion = MOTION_SH_GLIND_BK;
    case 301:
        if (IsMotionEnd(m_owner)) {
            m_phase = 300;
        }
        if (m_motionParameter > 0.0f) {
            m_phase = 400;
        }
        break;
    case 400:
        m_blendFrames = 0.0f;
        m_phase = 101;
        motion = MOTION_SH_GLIND_FLIP_FR;
        break;
    }
    if (motion > 0) {
        m_requestedMotions[0] = motion + (m_firstMotionId - 1);
    }
    m_requestedMotions[1] = -1;
}

/* Jumps to the rail on the right when the parameter is positive, else to the left. */
void ShadowMotion::PreUpdateRailSwitch() {
    int motion = m_requestedMotions[0];
    switch (m_phase) {
    case 0: {
        int start;
        if (m_motionParameter > 0.0f) {
            start = MOTION_SH_RUN_R_JUMP;
        } else {
            start = MOTION_SH_RUN_L_JUMP;
        }
        motion = start + (m_firstMotionId - 1);
        m_phase++;
        break;
    }
    case 1:
        if (IsMotionEnd(m_owner)) {
            m_phase = 200;
        }
        break;
    }
    m_requestedMotions[0] = motion;
    m_requestedMotions[1] = -1;
}

void ShadowMotion::PreUpdateThrow() {
    switch (m_phase) {
    case 0: {
        int motion = m_owner->m_status.Test(PlayerStatus::OnGround) ? MOTION_SH_PICK_THROW
                                                                    : MOTION_SH_JUMP_THROW_B;
        m_requestedMotions[0] = motion + (m_firstMotionId - 1);
        m_requestedMotions[1] = -1;
        m_phase++;
        break;
    }
    }
}

/* Takes hold of the object and waits. Then a positive parameter turns it over, and a negative one
 * lets go of it. */
void ShadowMotion::PreUpdateTurnOver() {
    int motion = -1;
    switch (m_phase) {
    case 0:
        motion = MOTION_SH_FLIP_ON;
        m_phase++;
        break;
    case 1:
        if (IsMotionEnd(m_owner)) {
            motion = MOTION_SH_FLIP_IDLE;
            m_phase++;
        }
        break;
    case 2:
        m_owner->m_motionWorkFlags.Reset(3);
        if (m_motionParameter != 0.0f) {
            if (m_motionParameter > 0.0f) {
                motion = MOTION_SH_FLIP_UP;
            } else {
                motion = MOTION_SH_FLIP_OFF;
            }
            m_phase++;
        }
        break;
    }
    if (motion >= 0) {
        m_requestedMotions[0] = motion + (m_firstMotionId - 1);
        m_requestedMotions[1] = -1;
    }
    m_motionParameter = 0.0f;
}

/* Picks one of two motions at random. When it has ended, the motion of a fall follows. */
void ShadowMotion::PreUpdateHomingJump() {
    static const int motions[2] = {MOTION_SH_JUMP_TRICKA, MOTION_SH_JUMP_TRICKB};
    int motion = m_requestedMotions[0];
    switch (m_phase) {
    case 0:
        motion = motions[static_cast<int>(100.0f * fn_8040EE90()) & 1] + (m_firstMotionId - 1);
        SetMotionProgress(0.0f);
        m_phase++;
        break;
    case 1:
        if (IsMotionEnd(m_owner)) {
            motion = MOTION_SH_JUMP_02_D + (m_firstMotionId - 1);
            m_blendFrames = 20.0f;
            m_phase = 200;
        }
        break;
    }
    m_requestedMotions[0] = motion;
    m_requestedMotions[1] = -1;
}

/* Attacks on the rail. A player who looks backwards has a motion of their own for it. */
void ShadowMotion::PreUpdateGrindAttack() {
    if (m_phase == 0) {
        if (m_requestedMotions[0] == MOTION_SH_GLIND_BK_LAND + (m_firstMotionId - 1) ||
            m_requestedMotions[0] == MOTION_SH_GLIND_BK + (m_firstMotionId - 1) ||
            m_requestedMotions[0] == MOTION_SH_GLIND_BK_ATC_EDA + (m_firstMotionId - 1)) {
            m_requestedMotions[0] = MOTION_SH_GLIND_BK_ATC_EDA + (m_firstMotionId - 1);
        } else {
            m_requestedMotions[0] = MOTION_SH_GLIND_ATC_EDA + (m_firstMotionId - 1);
        }
        m_requestedMotions[1] = -1;
        m_phase++;
    }
}

/* Shoots, and shoots again after an update with a parameter. */
void ShadowMotion::PreUpdateAirShot() {
    m_requestedMotions[1] = -1;
    switch (m_phase) {
    case 0:
        m_requestedMotions[0] = MOTION_SH_JUMP_GUN + (m_firstMotionId - 1);
        SetMotionProgress(0.0f);
        m_phase++;
        break;
    case 1:
        if (IsMotionEnd(m_owner)) {
            m_requestedMotions[0] = MOTION_SH_JUMP_IDLE + (m_firstMotionId - 1);
            m_phase++;
        }
    case 2:
        if (m_motionParameter != 0.0f) {
            m_phase = 0;
        }
        break;
    }
    m_motionParameter = 0.0f;
}

void ShadowMotion::PreUpdateDamage() {}

/* Goes on with MOTION_SH_DAM_M_B when the first motion has ended, and with MOTION_SH_DAM_M_C once
 * the player is on the ground. */
void ShadowMotion::PostUpdateDamage() {
    switch (m_phase) {
    case 0:
        if (IsMotionEnd(m_owner)) {
            m_owner->m_motionWorkFlags.Reset(3);
            m_requestedMotions[0] = MOTION_SH_DAM_M_B + (m_firstMotionId - 1);
            m_phase++;
        }
        break;
    case 1:
        m_owner->m_motionWorkFlags.Reset(3);
        if (m_owner->m_status.Test(PlayerStatus::OnGround)) {
            m_requestedMotions[0] = MOTION_SH_DAM_M_C + (m_firstMotionId - 1);
            m_phase++;
        }
        break;
    }
}

void ShadowMotion::PreUpdateDead() {
    if (m_owner->m_status.Test(PlayerStatus::OnGround)) {
        m_requestedMotions[0] = MOTION_SH_MISS + (m_firstMotionId - 1);
        m_requestedMotions[1] = -1;
    } else {
        m_requestedMotions[0] = MOTION_SH_MISS_FALL + (m_firstMotionId - 1);
        m_requestedMotions[1] = -1;
    }
}

/* Hovers up to a speed of 15. Above that, blends a motion for the way forwards
 * (SUPER_MOTION_SH_TOP_RUN for speeds above 100) or backwards with one for the way to a side. */
void ShadowMotion::PreUpdateSuper() {
    Vector3 direction;
    SplitVector(0, &direction, m_owner->m_velocity, m_owner->m_normal);
    float speed = direction.Length();
    if (speed <= 15.0f) {
        m_phase = 0;
    } else {
        m_phase = 1;
    }
    if (m_phase == 0) {
        m_blendFrames = 30.0f;
        m_requestedMotions[0] = SUPER_MOTION_SH_IDLE + (m_firstSuperMotionId - 1);
        m_requestedMotions[1] = -1;
    } else {
        direction.Normalize();
        Vector3 forward(m_owner->GetForward());
        Vector3 left(Cross(m_owner->m_normal, direction).Normalized());
        float dot = Dot(forward, direction);
        m_blendRatio = 1.0f - std::fabs(dot);
        int first;
        if (dot > 0.0f) {
            if (speed <= 100.0f) {
                first = SUPER_MOTION_SH_MID_RUN;
            } else {
                first = SUPER_MOTION_SH_TOP_RUN;
            }
        } else {
            first = SUPER_MOTION_SH_MID_RUN_B;
        }
        int second;
        if (Dot(forward, left) > 0.0f) {
            second = SUPER_MOTION_SH_MID_RUN_R;
        } else {
            second = SUPER_MOTION_SH_MID_RUN_L;
        }
        int motion0 = first + (m_firstSuperMotionId - 1);
        int motion1 = second + (m_firstSuperMotionId - 1);
        if (m_requestedMotions[0] != motion0 || m_requestedMotions[1] != motion1) {
            m_blendFrames = 30.0f;
            m_requestedMotions[0] = motion0;
            m_requestedMotions[1] = motion1;
            float progress = GetMotionProgress();
            ApplyRequestedMotions();
            SetMotionProgress(progress);
        }
    }
}

void ShadowMotion::PreUpdateSuperJumpDash() {
    if (m_phase == 0) {
        m_requestedMotions[0] = SUPER_MOTION_SH_ATC_DASH + (m_firstSuperMotionId - 1);
        m_requestedMotions[1] = -1;
        m_phase++;
    }
}

void ShadowMotion::PreUpdateSuperDamage() {
    if (m_phase == 0) {
        m_requestedMotions[0] = SUPER_MOTION_SH_DAM + (m_firstSuperMotionId - 1);
        m_requestedMotions[1] = -1;
        m_phase++;
    }
}

/* Works out how the whole arm has to bend to reach its target, and blends the upper arm towards
 * that. Without a target, turns the upper arm to where the player aims. */
static void UpdateUpperArm(_stMtnCallbackParam *data, PlayerMotion::Limb limb) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    IKTarget &ikTarget = motion->m_ikTargets[limb];
    if (ikTarget.m_weight == 0.0f) {
        return;
    }
    if (ikTarget.m_isSet) {
        Vector3 target;
        if (ikTarget.m_callback) {
            IKEventArgs args;
            args.param = data;
            args.targetPosition = &target;
            ikTarget.m_callback(args);
        } else {
            target = GetTranslation(&ikTarget.m_matrix);
        }
        if (limb == PlayerMotion::LIMB_LEFT_ARM) {
            Matrix34 frame = Matrix34::Translation(GetTranslation(data->matrix));
            frame *= motion->m_owner->m_smoothNormalMatrix;
            frame.RotateZ(motion->m_owner->m_rotation.z);
            frame.RotateX(motion->m_owner->m_rotation.x);
            frame.RotateY(motion->m_owner->m_rotation.y);
            frame.RotateZ(-40.0f * (lbl_805FAD38 / 180.0f));
            SolveThreeJointIKNegative(&ikTarget.m_joints[0], &ikTarget.m_joints[1],
                                      &ikTarget.m_joints[2], &target, &frame, 1.4f, 0.5f, 1.35103f);
        } else {
            Matrix34 frame = Matrix34::Translation(GetTranslation(data->matrix));
            frame *= motion->m_owner->m_smoothNormalMatrix;
            frame.RotateZ(motion->m_owner->m_rotation.z);
            frame.RotateX(motion->m_owner->m_rotation.x);
            frame.RotateY(motion->m_owner->m_rotation.y);
            frame.RotateY(90.0f * (lbl_805FAD38 / 180.0f));
            SolveThreeJointIKReversed(&ikTarget.m_joints[0], &ikTarget.m_joints[1],
                                      &ikTarget.m_joints[2], &target, &frame, 1.4f, 0.5f, 1.35103f);
            Matrix34 scale(lbl_805E0720);
            scale.Scale(1.0f, 1.0f, 1.2f * ikTarget.m_weight);
            ikTarget.m_joints[2] *= scale;
        }
        Matrix34 current;
        MotionMatrixToMatrix34(&current, data->matrix);
        Matrix34 result = SlerpMatrix(&current, &ikTarget.m_joints[0], ikTarget.m_weight);
        Matrix34ToMotionMatrix(data->matrix, &result);
    } else {
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, data->matrix);
        Vector3 target(motion->m_owner->m_target->GetAimPosition());
        Vector3 position(GetTranslation(&matrix));
        SetTranslation(&matrix, Vector3(0.0f, 0.0f, 0.0f));
        Vector3 forward(matrix * Vector3(0.0f, 0.0f, 1.0f));
        Vector3 direction;
        direction = target - position;
        direction.Normalize();
        float dot = Dot(forward, direction);
        if (dot < 0.99995f) {
            float angle = ikTarget.m_weight * SafeAcos(dot);
            Vector3 axis(Cross(forward, direction).Normalized());
            matrix = GetAxisAngleMatrix(axis.Normalized(), angle) * matrix;
        }
        SetTranslation(&matrix, position);
        Matrix34ToMotionMatrix(data->matrix, &matrix);
    }
}

/* The same for the elbow, with what UpdateUpperArm has worked out. */
static void UpdateElbow(_stMtnCallbackParam *data, PlayerMotion::Limb limb) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    IKTarget &ikTarget = motion->m_ikTargets[limb];
    if (ikTarget.m_weight == 0.0f) {
        return;
    }
    if (ikTarget.m_isSet) {
        Matrix34 current;
        MotionMatrixToMatrix34(&current, data->matrix);
        Matrix34 result = SlerpMatrix(&current, &ikTarget.m_joints[1], ikTarget.m_weight);
        Matrix34ToMotionMatrix(data->matrix, &result);
    } else {
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, data->matrix);
        Vector3 target(motion->m_owner->m_target->GetAimPosition());
        Vector3 position(GetTranslation(&matrix));
        SetTranslation(&matrix, Vector3(0.0f, 0.0f, 0.0f));
        Vector3 forward(matrix * Vector3(0.0f, 0.0f, 1.0f));
        if (ikTarget.m_weight > 0.0f) {
            Vector3 direction;
            direction = target - position;
            direction.Normalize();
            float dot = Dot(forward, direction);
            if (dot < 0.99995f) {
                float angle = ikTarget.m_weight * SafeAcos(dot);
                Vector3 axis(Cross(forward, direction).Normalized());
                matrix = GetAxisAngleMatrix(axis.Normalized(), angle) * matrix;
            }
        }
        SetTranslation(&matrix, position);
        Matrix34ToMotionMatrix(data->matrix, &matrix);
    }
}

/* The same for the forearm. */
static void UpdateForearm(_stMtnCallbackParam *data, PlayerMotion::Limb limb) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    IKTarget &ikTarget = motion->m_ikTargets[limb];
    if (ikTarget.m_weight == 0.0f) {
        return;
    }
    if (ikTarget.m_isSet) {
        Matrix34 current;
        MotionMatrixToMatrix34(&current, data->matrix);
        Matrix34 result = SlerpMatrix(&current, &ikTarget.m_joints[2], ikTarget.m_weight);
        Matrix34ToMotionMatrix(data->matrix, &result);
    } else {
        Vector3 target(motion->m_owner->m_target->GetAimPosition());
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, data->matrix);
        Vector3 position(GetTranslation(&matrix));
        SetTranslation(&matrix, Vector3(0.0f, 0.0f, 0.0f));
        Vector3 forward(matrix * Vector3(0.0f, 0.0f, 1.0f));
        Vector3 direction;
        direction = target - position;
        direction.Normalize();
        float dot = Dot(forward, direction);
        if (dot < 0.99995f) {
            float angle = ikTarget.m_weight * SafeAcos(dot);
            Vector3 axis(Cross(forward, direction).Normalized());
            matrix = GetAxisAngleMatrix(axis.Normalized(), angle) * matrix;
        }
        SetTranslation(&matrix, position);
        Matrix34ToMotionMatrix(data->matrix, &matrix);
    }
}

static void UpdateLeftUpperArm(_stMtnCallbackParam *data) {
    UpdateUpperArm(data, PlayerMotion::LIMB_LEFT_ARM);
}

static void UpdateLeftElbow(_stMtnCallbackParam *data) {
    UpdateElbow(data, PlayerMotion::LIMB_LEFT_ARM);
}

static void UpdateLeftForearm(_stMtnCallbackParam *data) {
    UpdateForearm(data, PlayerMotion::LIMB_LEFT_ARM);
}

static void UpdateRightUpperArm(_stMtnCallbackParam *data) {
    UpdateUpperArm(data, PlayerMotion::LIMB_RIGHT_ARM);
}

static void UpdateRightElbow(_stMtnCallbackParam *data) {
    UpdateElbow(data, PlayerMotion::LIMB_RIGHT_ARM);
}

static void UpdateRightForearm(_stMtnCallbackParam *data) {
    UpdateForearm(data, PlayerMotion::LIMB_RIGHT_ARM);
}

/* Blends two rotations: a weight of 0 gives the one of *from, and 1 or more gives *to itself. */
static Matrix34 BlendRotation(Matrix34 *from, Matrix34 *to, float weight) {
    if (weight >= 1.0f) {
        return *to;
    }
    Quat rotationFrom;
    Quat rotationTo;
    Vector3 forward;
    Vector3 up;
    rotationTo = Quat::FromMatrix(*to);
    up = *from * Vector3(0.0f, 1.0f, 0.0f);
    forward = *from * Vector3(0.0f, 0.0f, -1.0f);
    UnkRotation3 rotation = ForwardUpToRotationZXY(forward.Normalized(), up.Normalized());
    Matrix34 matrix(lbl_805E0720);
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    matrix.RotateZ(rotation.z);
    rotationFrom = Quat::FromMatrix(matrix);
    return Matrix34::Rotation(Quat::Slerp(rotationFrom, rotationTo, weight));
}

/* Turns the hand that has a weapon to where the player aims, by the weight of the arm. */
static void UpdateLeftHand(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->m_owner->m_status.Test(PlayerStatus::HasWeapon)) {
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, data->matrix);
        Vector3 position(GetTranslation(&matrix));
        SetTranslation(&matrix, lbl_805E07A0);
        if (motion->m_ikTargets[PlayerMotion::LIMB_LEFT_ARM].m_weight > 0.0f) {
            Vector3 up;
            Vector3 forward;
            Vector3 side;
            Vector3 target(motion->m_owner->m_target->GetAimPosition());
            forward = (position - target).Normalized();
            up = -motion->m_owner->m_target->TransformToWorld(Vector3(0.0f, 1.0f, 0.0f));
            side = Cross(up, forward);
            up = Cross(forward, side).Normalized();
            UnkRotation3 rotation = ForwardUpToRotationZXY(forward, up);
            Matrix34 turn;
            turn.SetIdentity();
            turn.RotateY(rotation.y);
            turn.RotateX(rotation.x);
            turn.RotateZ(rotation.z);
            matrix = BlendRotation(&matrix, &turn,
                                   motion->m_ikTargets[PlayerMotion::LIMB_LEFT_ARM].m_weight);
        }
        SetTranslation(&matrix, position);
        Matrix34ToMotionMatrix(data->matrix, &matrix);
    }
}

/* Turns the hand that holds an object to the player's front, by the weight of the arm, and moves
 * the object with it. */
static void UpdateRightHand(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (!motion->m_owner->m_status.Test(PlayerStatus::HoldObject)) {
        return;
    }
    if (motion->m_owner->GetHeldObject().expired()) {
        return;
    }
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, data->matrix);
    Vector3 position(GetTranslation(&matrix));
    SetTranslation(&matrix, Vector3(0.0f, 0.0f, 0.0f));
    if (motion->m_ikTargets[PlayerMotion::LIMB_RIGHT_ARM].m_weight > 0.0f) {
        Vector3 axis;
        axis = -motion->m_owner->GetUp();
        Vector3 forward;
        forward = motion->m_owner->GetForward();
        Vector3 up;
        up = Cross(axis, forward);
        axis = Cross(forward, up).Normalized();
        UnkRotation3 rotation = ForwardUpToRotationZXY(forward, axis);
        Matrix34 turn;
        turn.SetIdentity();
        turn.RotateY(rotation.y);
        turn.RotateX(rotation.x);
        turn.RotateZ(rotation.z);
        matrix = BlendRotation(&matrix, &turn,
                               motion->m_ikTargets[PlayerMotion::LIMB_RIGHT_ARM].m_weight);
    }
    SetTranslation(&matrix, position);
    Matrix34ToMotionMatrix(data->matrix, &matrix);
    boost::shared_ptr<PickupCharInfo> held = motion->m_owner->GetHeldObject().lock();
    Vector3 axis;
    axis = motion->m_owner->GetUp();
    Vector3 forward;
    forward = motion->m_owner->GetForward();
    UnkRotation3 rotation = ForwardUpToRotationZXY(forward, axis);
    Matrix34 frame = Matrix34::Translation(position);
    frame.RotateY(rotation.y);
    frame.RotateX(rotation.x);
    frame.RotateZ(rotation.z);
    held->fn_801E41C4(&frame);
}

static void UpdateHead(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    motion->m_headRotation.Update(data, motion->m_deltaTime);
}

/* A leg with a target bends so that the foot reaches it, and the foot turns as the target does. */
static void UpdateRightThigh(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    IKTarget &ikTarget = motion->m_ikTargets[PlayerMotion::LIMB_RIGHT_LEG];
    if (ikTarget.m_isSet) {
        SolveTwoJointIK(&ikTarget.m_joints[0], &ikTarget.m_joints[1], 1.6750001f, 2.525f,
                        GetTranslation(&ikTarget.m_matrix), data->matrix);
        Matrix34ToMotionMatrix(data->matrix, &ikTarget.m_joints[0]);
    }
}

static void UpdateRightShin(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->m_ikTargets[PlayerMotion::LIMB_RIGHT_LEG].m_isSet) {
        Matrix34ToMotionMatrix(data->matrix,
                               &motion->m_ikTargets[PlayerMotion::LIMB_RIGHT_LEG].m_joints[1]);
    }
}

static void UpdateRightFoot(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->m_ikTargets[PlayerMotion::LIMB_RIGHT_LEG].m_isSet) {
        Matrix34ToMotionMatrix(data->matrix,
                               &motion->m_ikTargets[PlayerMotion::LIMB_RIGHT_LEG].m_matrix);
    }
}

static void UpdateLeftThigh(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    IKTarget &ikTarget = motion->m_ikTargets[PlayerMotion::LIMB_LEFT_LEG];
    if (ikTarget.m_isSet) {
        SolveTwoJointIK(&ikTarget.m_joints[0], &ikTarget.m_joints[1], 1.6750001f, 2.525f,
                        GetTranslation(&ikTarget.m_matrix), data->matrix);
        Matrix34ToMotionMatrix(data->matrix, &ikTarget.m_joints[0]);
    }
}

static void UpdateLeftShin(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->m_ikTargets[PlayerMotion::LIMB_LEFT_LEG].m_isSet) {
        Matrix34ToMotionMatrix(data->matrix,
                               &motion->m_ikTargets[PlayerMotion::LIMB_LEFT_LEG].m_joints[1]);
    }
}

static void UpdateLeftFoot(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->m_ikTargets[PlayerMotion::LIMB_LEFT_LEG].m_isSet) {
        Matrix34ToMotionMatrix(data->matrix,
                               &motion->m_ikTargets[PlayerMotion::LIMB_LEFT_LEG].m_matrix);
    }
}

HeadRotation::HeadRotation() {
    m_rotation.SetIdentity();
}

/* The head turns by up to 200 degrees per second to the position to look at, by up to 400 back, and
 * in one update at most half of the way that is left. */
void HeadRotation::Update(_stMtnCallbackParam *data, float dt) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkRotation2 angles;
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, data->matrix);
    Quat target;
    float rate;
    if (motion->m_stateFlags.Test(PlayerMotion::FLAG_LOOK_AT_TARGET) &&
        motion->m_owner->m_target->HasLookAtPosition()) {
        Vector3 local;
        Vector3 direction;
        Vector3 position;
        position = motion->m_owner->m_target->GetLookAtPosition();
        local = matrix.Inverse() * position;
        direction = local.Normalized();
        angles = ForwardToAngles(direction);
        angles.x =
            Clamp(angles.x, -40.0f * (lbl_805FAD38 / 180.0f), 45.0f * (lbl_805FAD38 / 180.0f));
        angles.y =
            Clamp(angles.y, -45.0f * (lbl_805FAD38 / 180.0f), 45.0f * (lbl_805FAD38 / 180.0f));
        Matrix34 turn;
        turn.SetIdentity();
        turn.RotateY(angles.y);
        turn.RotateX(angles.x);
        target = Quat::FromMatrix(turn);
        rate = 200.0f * (lbl_805FAD38 / 180.0f);
    } else {
        angles.Clear();
        target.SetIdentity();
        rate = 400.0f * (lbl_805FAD38 / 180.0f);
    }
    Vector3 forward(Matrix34::Rotation(m_rotation) * Vector3(0.0f, 0.0f, -1.0f));
    Vector3 goal(0.0f, 0.0f, -1.0f);
    goal = RotateX(goal, angles.x);
    goal = RotateY(goal, angles.y);
    float angle = SafeAcos(Dot(forward, goal));
    rate *= dt;
    float t;
    if (angle >= rate) {
        t = rate / angle;
        if (t >= 0.5f) {
            t = 0.5f;
        }
    } else {
        t = 0.5f;
    }
    m_rotation = Quat::Slerp(m_rotation, target, t);
    matrix.Rotate(m_rotation);
    Matrix34ToMotionMatrix(data->matrix, &matrix);
}

IKTarget::IKTarget() {
    m_isSet = false;
    m_weight = 0.0f;
}

IKTarget::~IKTarget() {}

void CreateMotion(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
                  const MotionResources &resources) {
    new ShadowMotion(parent, owner, resources);
}

} // namespace Shadow
} // namespace Player
