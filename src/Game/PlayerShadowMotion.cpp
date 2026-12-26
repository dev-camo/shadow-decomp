/* Player::Shadow::ShadowMotion (class name from RTTI): Shadow's motion task, its IK targets and node
 * callbacks, and the table of its motion states. File name inferred from the class. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerShadowMotion.h"
/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits; the original unit's .rodata, .data and .sdata start
 * with that name, base list and record (0x804B37C8, 0x80521EB0, 0x805E4B00 in USA (GUPE8P)), and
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
#include "Game/fn_8004962C.h"
#include "Game/ClumpAttribute.h"
#include "Game/fn_8040_random.h"
#include "Game/MotionControl.h"
#include "boost/bind.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"

namespace Player {
namespace Shadow {

/* The two state functions of a state (placeholder name): field_0x0 runs before the motion control
 * steps, field_0xC after it (fn_800B4804). */
struct UnkStateFunctions_80521ED4 {
    /* 0x00 */ ShadowMotion::StateFunction field_0x0;
    /* 0x0C */ ShadowMotion::StateFunction field_0xC;
};
CHECK_SIZEOF(UnkStateFunctions_80521ED4, 0x18);

/* What ShadowMotion plays in a PlayerMotion::State (placeholder name). SetMotion starts the motion
 * field_0x0 (counted from 1 above the first motion; with -1 it starts none and leaves that to the
 * state functions, if there are any), passes field_0x8 to MotionHand and installs the state
 * functions; fn_800B3CA4 starts the motion field_0x4 when the first one ends. */
struct UnkMotionState_804B38A4 {
    /* 0x0 */ int field_0x0;
    /* 0x4 */ int field_0x4;
    /* 0x8 */ MotionHand::State handState;
    /* 0xC */ const UnkStateFunctions_80521ED4 *field_0xC;
};
CHECK_SIZEOF(UnkMotionState_804B38A4, 0x10);

/* A threshold of fn_800B3538 (placeholder name) and the offset that fn_800B42A8 turns by the
 * owner's rotation (placeholder name); both are constructed at startup. */
static const float lbl_805EE5E4 = MetersToUnits(4.0f);
static Vector3 lbl_80576928(1.4375f, 3.0f, 0.28125f);

/* The model's node for each PlayerMotion::Node, for the three groups of characters that fn_800B4328
 * tells apart (placeholder name): -1 stands for m_effectMatrix and -2 for m_playerMatrix. */
static const int lbl_804B37FC[3][PlayerMotion::NODE_MAX] = {
    {-1, -2, 0x1E, 0x18, 0x35, 0x1C, 0x49, 0x2C, 0x2B, 0x30, 0x2F, 0x28, -1, -1},
    {-1, -2, 0x1E, 0x18, 0x18, 0x1C, 0x1C, 0x2C, 0x2B, 0x30, 0x2F, 0x28, 0x2329, 0x2332},
    {-1, -2, 0x1E, 0x18, 0x18, 0x1C, 0x1C, 0x2C, 0x2B, 0x30, 0x2F, 0x28, 0x2329, -1},
};

/* The state functions of each state (placeholder names). */
static UnkStateFunctions_80521ED4 lbl_80521ED4 = {&ShadowMotion::fn_800B3D40,
                                                  &ShadowMotion::fn_800B3CA4};
static UnkStateFunctions_80521ED4 lbl_80521EF8 = {&ShadowMotion::fn_800B3AAC, 0};
static UnkStateFunctions_80521ED4 lbl_80521F1C = {&ShadowMotion::fn_800B38C8, 0};
static UnkStateFunctions_80521ED4 lbl_80521F40 = {&ShadowMotion::fn_800B36F8, 0};
static UnkStateFunctions_80521ED4 lbl_80521F64 = {&ShadowMotion::fn_800B3624, 0};
static UnkStateFunctions_80521ED4 lbl_80521F88 = {&ShadowMotion::fn_800B3538, 0};
static UnkStateFunctions_80521ED4 lbl_80521FAC = {&ShadowMotion::fn_800B34E0, 0};
static UnkStateFunctions_80521ED4 lbl_80521FD0 = {&ShadowMotion::fn_800B33D8, 0};
static UnkStateFunctions_80521ED4 lbl_80522000 = {&ShadowMotion::fn_800B334C,
                                                  &ShadowMotion::fn_800B32B4};
static UnkStateFunctions_80521ED4 lbl_80522024 = {&ShadowMotion::fn_800B31E0, 0};
static UnkStateFunctions_80521ED4 lbl_80522048 = {&ShadowMotion::fn_800B30F8, 0};
static UnkStateFunctions_80521ED4 lbl_8052206C = {&ShadowMotion::fn_800B2F48, 0};
static UnkStateFunctions_80521ED4 lbl_80522090 = {&ShadowMotion::fn_800B2EA4, 0};
static UnkStateFunctions_80521ED4 lbl_805220B4 = {&ShadowMotion::fn_800B2E28, 0};
static UnkStateFunctions_80521ED4 lbl_805220D8 = {&ShadowMotion::fn_800B2D38, 0};
static UnkStateFunctions_80521ED4 lbl_805220FC = {&ShadowMotion::fn_800B2C70, 0};
static UnkStateFunctions_80521ED4 lbl_80522120 = {&ShadowMotion::fn_800B2C0C, 0};
static UnkStateFunctions_80521ED4 lbl_80522144 = {&ShadowMotion::fn_800B2B48, 0};
static UnkStateFunctions_80521ED4 lbl_80522174 = {&ShadowMotion::fn_800B2B44,
                                                  &ShadowMotion::fn_800B2A84};
static UnkStateFunctions_80521ED4 lbl_80522198 = {&ShadowMotion::fn_800B2A18, 0};
static UnkStateFunctions_80521ED4 lbl_805221BC = {&ShadowMotion::fn_800B2844, 0};
static UnkStateFunctions_80521ED4 lbl_805221E0 = {&ShadowMotion::fn_800B2814, 0};
static UnkStateFunctions_80521ED4 lbl_80522204 = {&ShadowMotion::fn_800B27E4, 0};
static UnkStateFunctions_80521ED4 lbl_8052221C = {0, 0};

/* The motions of the states (placeholder name), indexed by PlayerMotion::State. */
static const UnkMotionState_804B38A4 lbl_804B38A4[PlayerMotion::STATE_MAX] = {
    {-1, -1, MotionHand::STATE_IDLE, &lbl_80521EF8},
    {-1, -1, MotionHand::STATE_FIST, &lbl_80521F1C},
    {-1, -1, MotionHand::STATE_FIST, &lbl_80521F40},
    {-1, -1, MotionHand::STATE_NONE, &lbl_80521F88},
    {-1, -1, MotionHand::STATE_NONE, &lbl_80521FAC},
    {-1, -1, MotionHand::STATE_NONE, &lbl_80521F64},
    {0x53, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {-1, -1, MotionHand::STATE_NONE, &lbl_80521FD0},
    {0x2A, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x3C, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x3B, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x49, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {-1, -1, MotionHand::STATE_FIST, &lbl_80522000},
    {0x2C, 0x37, MotionHand::STATE_HANG_START, &lbl_80521ED4},
    {-1, -1, MotionHand::STATE_HANG_START, &lbl_80522024},
    {-1, -1, MotionHand::STATE_VERTICAL_HANG_START, &lbl_80522048},
    {0x98, 0x53, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x9C, 0x9B, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x9A, 0x99, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x9E, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x9D, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {-1, -1, MotionHand::STATE_NONE, &lbl_8052206C},
    {-1, -1, MotionHand::STATE_NONE, &lbl_80522090},
    {0x65, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {-1, -1, MotionHand::STATE_NONE, &lbl_805220B4},
    {0x84, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x42, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x41, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {-1, -1, MotionHand::STATE_TURN_OVER_START, &lbl_805220D8},
    {-1, -1, MotionHand::STATE_NONE, &lbl_805220FC},
    {0x29, -1, MotionHand::STATE_ATTACK, &lbl_80521ED4},
    {0x2B, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {-1, -1, MotionHand::STATE_NONE, &lbl_80522120},
    {0x73, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x74, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x78, -1, MotionHand::STATE_NONE, &lbl_80522144},
    {0x26, -1, MotionHand::STATE_CHAOS_BLAST, &lbl_80521ED4},
    {0x27, 0x28, MotionHand::STATE_CHAOS_CONTROL_START, &lbl_80521ED4},
    {0x53, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x51, -1, MotionHand::STATE_NONE, &lbl_80521ED4},
    {0x39, -1, MotionHand::STATE_HANG_START, &lbl_80521ED4},
    {0x43, -1, MotionHand::STATE_NONE, &lbl_80522174},
    {-1, -1, MotionHand::STATE_NONE, &lbl_80522198},
    {-1, -1, MotionHand::STATE_NONE, &lbl_805221BC},
    {-1, -1, MotionHand::STATE_NONE, &lbl_805221E0},
    {-1, -1, MotionHand::STATE_NONE, &lbl_80522204},
    {-1, -1, MotionHand::STATE_NONE, &lbl_8052221C},
    {-1, -1, MotionHand::STATE_NONE, &lbl_8052221C},
};

/* The node callbacks that fn_800B44B4 registers with the motion control; they are defined below in
 * reverse address order. */
static void fn_800B1F8C(_stMtnCallbackParam *data);
static void fn_800B1F68(_stMtnCallbackParam *data);
static void fn_800B1F44(_stMtnCallbackParam *data);
static void fn_800B1B1C(_stMtnCallbackParam *data);
static void fn_800B1F20(_stMtnCallbackParam *data);
static void fn_800B1EFC(_stMtnCallbackParam *data);
static void fn_800B1ED8(_stMtnCallbackParam *data);
static void fn_800B1838(_stMtnCallbackParam *data);
static void fn_800B1808(_stMtnCallbackParam *data);
static void fn_800B1798(_stMtnCallbackParam *data);
static void fn_800B1760(_stMtnCallbackParam *data);
static void fn_800B1728(_stMtnCallbackParam *data);
static void fn_800B16B8(_stMtnCallbackParam *data);
static void fn_800B1680(_stMtnCallbackParam *data);
static void fn_800B1648(_stMtnCallbackParam *data);

ShadowMotion::ShadowMotion(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
                           const MotionResources &resources)
    : PlayerMotion(parent, owner), field_0x458(0), field_0x7EC(resources) {
    m_motionBinding = 0;
    field_0x460 = 0;
    field_0x46C = 0;
    field_0x7E0 = 0;
    field_0x7E4 = 0;
    m_motionSub = 0;
}

ShadowMotion::~ShadowMotion() {
    fn_800B442C();
}

void ShadowMotion::Update(float dt) {
    field_0x478 = dt;
    fn_800B4754();
    PlayerMotion::Update(field_0x478);
    if (m_owner->m_status.Test(PlayerStatus::HoldObject) &&
        m_owner->m_status.Test(PlayerStatus::PickupFinished)) {
        fn_800B4088();
    } else {
        ClearIKTarget(LIMB_RIGHT_ARM);
    }
    switch (field_0x458) {
    case 0:
        fn_800B4B44();
        break;
    case 1:
        fn_800B4804(field_0x478);
        break;
    }
}

void ShadowMotion::SetMotion(State state, float blendFrames) {
    if (!m_owner->m_status.Test(PlayerStatus::Electric) && m_motionState != state) {
        m_previousMotionState = m_motionState;
        m_motionState = state;
        m_blendFrames = blendFrames;
        m_speedFactor = 1.0f;
        const UnkMotionState_804B38A4 *entry = &lbl_804B38A4[m_motionState];
        if (entry->field_0x0 >= 0) {
            m_requestedMotions[0] = entry->field_0x0 + (m_firstMotionId - 1);
            m_requestedMotions[1] = -1;
        }
        field_0x460 = entry->field_0xC->field_0x0;
        field_0x46C = entry->field_0xC->field_0xC;
        m_phase = 0;
        m_owner->m_motionWorkFlags.Clear();
        if (field_0x7E0 != 0) {
            field_0x7E0->SetMotion(entry->handState, m_blendFrames);
        }
    }
}

void ShadowMotion::CollectClumps(std::vector<void *> &objects) {
    if (m_stateFlags.Test(FLAG_UPDATED)) {
        objects.push_back(m_motionBinding->GetClump());
        field_0x7E0->CollectClumps(objects);
        field_0x7E4->CollectClumps(objects);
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
        if (field_0x7E0 != 0) {
            field_0x7E0->Show();
        }
        if (field_0x7E4 != 0) {
            field_0x7E4->Show();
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
        if (field_0x7E0 != 0) {
            field_0x7E0->Hide();
        }
        if (field_0x7E4 != 0) {
            field_0x7E4->Hide();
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
    if (field_0x7E0 != 0) {
        field_0x7E0->SelectPair(pair);
    }
}

void ShadowMotion::SetExternalMotion(const UnkModelCommand_804CD558 &motion, float blendFrames) {
    SetMotion(STATE_EXTERNAL, blendFrames);
    m_blendFrames = blendFrames;
    m_requestedMotions[0] = motion.field_0x0;
    if (field_0x7E0 != 0) {
        field_0x7E0->SetExternalMotion(motion, blendFrames);
    }
}

void ShadowMotion::ClearIKTarget(Limb limb) {
    if (field_0x490[limb].field_0xCC) {
        field_0x490[limb].field_0xCC = false;
        field_0x490[limb].field_0xC0.Clear();
        field_0x490[limb].field_0xD0 = 0.0f;
    }
}

void ShadowMotion::SetIKTarget(Limb limb, const Matrix34 &target) {
    field_0x490[limb].field_0xCC = true;
    field_0x490[limb].field_0x90 = target;
    field_0x490[limb].field_0xC0.Clear();
    field_0x490[limb].field_0xD0 = 1.0f;
}

void ShadowMotion::SetIKTarget(Limb limb, const IKEventCallback &callback) {
    field_0x490[limb].field_0xCC = true;
    field_0x490[limb].field_0xC0 = callback;
    field_0x490[limb].field_0xD0 = 1.0f;
}

void ShadowMotion::SetIKWeight(Limb limb, float weight) {
    field_0x490[limb].field_0xD0 = weight;
}

float ShadowMotion::GetIKWeight(Limb limb) {
    return field_0x490[limb].field_0xD0;
}

void ShadowMotion::GetHandPlayWorks(_stMtnPlayWork *&left, _stMtnPlayWork *&right) {
    if (field_0x7E0 != 0) {
        field_0x7E0->GetPlayWorks(left, right);
    }
}

int ShadowMotion::GetEyelidFrame() {
    if (field_0x7E4 != 0) {
        return field_0x7E4->GetEyelidFrame();
    }
    return 0;
}

/* Waits until the owner's resources are loaded (ResourceManager::GetLoadState gives LOAD_FINISHED),
 * then loads the model and the motions, creates the hand, eye and sub tasks, enters the running
 * mode and starts the state that was asked for in the meantime (behaviour inferred). */
void ShadowMotion::fn_800B4B44() {
    ResourceManager *manager = ResourceManager::Instance();
    int key = m_owner->GetResourceKey();
    if (manager->GetLoadState(key) == Resource::LOAD_FINISHED) {
        fn_800B44B4();
        field_0x7E0 = new MotionHand(this, m_owner, field_0x7EC);
        field_0x7E4 = new MotionEye(this, m_owner, field_0x7EC);
        m_motionSub = CreateMotionSub(this, m_owner);
        fn_800B4328();
        field_0x458 = 1;
        m_owner->m_status.Set(PlayerStatus::Loaded2);
        m_owner->m_status.Set(PlayerStatus::Loaded1);
        State state = m_motionState;
        if (state != STATE_MAX) {
            m_motionState = STATE_MAX;
            SetMotion(state, 0.0f);
        }
    }
}

void ShadowMotion::fn_800B4804(float dt) {
    m_stateFlags.Reset(FLAG_UPDATED);
    if (m_playWork != 0) {
        m_playerMatrix = m_owner->m_smoothNormalMatrix;
        m_playerMatrix.RotateY(m_owner->m_rotation.y);
        m_playerMatrix.RotateX(m_owner->m_rotation.x);
        m_playerMatrix.RotateZ(m_owner->m_rotation.z);
        m_effectMatrix = m_playerMatrix;
        Vector3 offset;
        offset = m_playerMatrix * Vector3(0.0f, MetersToUnits(-0.5f), 0.0f);
        field_0x48C = true;
        if (field_0x460) {
            (this->*field_0x460)();
        }
        Vector3 root;
        stMtnGetPosition(m_playWork, &root);
        root = m_owner->m_position + offset - root;
        stMtnTranslate(m_playWork, &root);
        Matrix34 matrix;
        Matrix34ToMotionMatrix(&matrix, &m_playerMatrix);
        stMtnSetRotationMatrix(m_playWork, &matrix);
        Vector3 head;
        head = m_effectMatrix * Vector3(0.0f, MetersToUnits(0.12f), -MetersToUnits(0.16f));
        fn_8040FA20(&m_effectMatrix, m_owner->m_position + head);
        fn_8040FA20(&m_playerMatrix, m_owner->m_position);
        ApplyRequestedMotions();
        if (m_requestedFrame >= 0.0f) {
            stMtnRequestCurrentFrame(m_playWork, 0, m_requestedFrame);
            field_0x7E0->SetRequestedFrame(m_requestedFrame);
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
        if (field_0x48C) {
            Vector3 position;
            stMtnGetPosition(m_playWork, &position);
            m_owner->m_rootMove = position - offset - m_owner->m_position;
            m_owner->m_position = position - offset;
        } else {
            m_owner->m_rootMove.Clear();
        }
        DispatchMotionEvents();
        if (field_0x46C) {
            (this->*field_0x46C)();
        }
    }
    field_0x7E0->UpdateModels();
    field_0x7E4->UpdateModels();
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

/* Calls Show, or Hide while the owner's IsHidden is true and, while the status bit
 * InvincibleForTime is set, on every other call (behaviour from the code). */
void ShadowMotion::fn_800B4754() {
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

/* Failure paths (from the code; what the data guarantees is unresolved). The clone's result is used
 * without a check, although RpClumpClone has three paths that return null: a null clone would be
 * passed to GetClumpWorldParm, RpClumpGetWorld, RpWorldAddClump (and RpWorldRemoveClump when
 * RpClumpGetWorld returns another world) and SetClumpMaterialParam. The only caller, fn_800B4B44,
 * waits only until ResourceManager::GetLoadState reports LOAD_FINISHED for the owner's resource
 * key. When stMtnCreatePlayWork returns null (after reporting "Cannot find bone data.", "Illegal
 * bonetype." or, through MotionCreatePlayWorkFromPack, "Cannot get PlayWork."), no wrapper is made
 * for a clone that is already in its world, and this object keeps no other pointer to it, so
 * fn_800B442C neither removes it from the world nor destroys it. */
void ShadowMotion::fn_800B44B4() {
    ResourceManager *manager = ResourceManager::Instance();
    m_owner->GetResourceKey();
    unsigned int boneId =
        manager->GetBoneId(field_0x7EC.bones.resourceKey, field_0x7EC.bones.index);
    m_firstMotionId =
        manager->GetMotionId(field_0x7EC.motions.resourceKey, field_0x7EC.motions.index);
    RpClump *clump = static_cast<RpClump *>(
        manager->GetData(field_0x7EC.body.resourceKey, field_0x7EC.body.index));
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
        stMtnSetNodeCallback(m_playWork, 0x19, fn_800B1F8C, this);
        stMtnSetNodeCallback(m_playWork, 0x1A, fn_800B1F68, this);
        stMtnSetNodeCallback(m_playWork, 0x1B, fn_800B1F44, this);
        stMtnSetNodeCallback(m_playWork, 0x1C, fn_800B1B1C, this);
        stMtnSetNodeCallback(m_playWork, 0x15, fn_800B1F20, this);
        stMtnSetNodeCallback(m_playWork, 0x16, fn_800B1EFC, this);
        stMtnSetNodeCallback(m_playWork, 0x17, fn_800B1ED8, this);
        stMtnSetNodeCallback(m_playWork, 0x18, fn_800B1838, this);
        stMtnSetNodeCallback(m_playWork, 0x1E, fn_800B1808, this);
        stMtnSetNodeCallback(m_playWork, 0x29, fn_800B1798, this);
        stMtnSetNodeCallback(m_playWork, 0x2A, fn_800B1760, this);
        stMtnSetNodeCallback(m_playWork, 0x2B, fn_800B1728, this);
        stMtnSetNodeCallback(m_playWork, 0x2D, fn_800B16B8, this);
        stMtnSetNodeCallback(m_playWork, 0x2E, fn_800B1680, this);
        stMtnSetNodeCallback(m_playWork, 0x2F, fn_800B1648, this);
    }
}

void ShadowMotion::fn_800B442C() {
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

void ShadowMotion::fn_800B4328() {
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
        const int *ids = lbl_804B37FC[group];
        for (int i = 0; i < NODE_MAX; i++) {
            int id = ids[i];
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
                if (transform == 0) {
                    matrix = field_0x7E0->FindNodeMatrix(id);
                    owned = false;
                } else {
                    matrix = &transform->matrix;
                }
                break;
            }
            }
            m_nodes[i].matrix = matrix;
            m_nodes[i].isBodyNode = owned;
        }
    }
}

/* Gives the target of the right arm while fn_800B4088 has set this callback: a point above the
 * shoulder, at lbl_80576928 from the arm's first node, turned with the owner (behaviour
 * inferred). */
void ShadowMotion::fn_800B42A8(IKEventArgs &args) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, args.param->matrix);
    Vector3 target;
    target = m_owner->TransformDirection(lbl_80576928);
    target += fn_8040FB08(&matrix);
    *args.targetPosition = target;
}

void ShadowMotion::fn_800B4088() {
    SetIKTarget(LIMB_RIGHT_ARM, boost::bind(&ShadowMotion::fn_800B42A8, this, _1));
}

void ShadowMotion::fn_800B3D40() {
    switch (m_phase) {
    case 0:
        if (m_currentMotions[0] == m_requestedMotions[0]) {
            SetMotionProgress(0.0f);
        }
        m_phase++;
        break;
    }
}

void ShadowMotion::fn_800B3CA4() {
    switch (m_phase) {
    case 1: {
        const UnkMotionState_804B38A4 *state = &lbl_804B38A4[m_motionState];
        if (state->field_0x4 >= 0) {
            if (IsMotionEnd(m_owner)) {
                m_requestedMotions[0] = state->field_0x4 + (m_firstMotionId - 1);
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

void ShadowMotion::fn_800B3AAC() {
    switch (m_phase) {
    case 0:
        if (m_currentMotions[0] == m_firstMotionId + 0x4A ||
            m_currentMotions[0] == m_firstMotionId + 0x4B) {
            m_phase = 2;
            break;
        }
    case 1: {
        int motion = 0x67;
        if (m_owner->m_status.Test(PlayerStatus::HasWeapon)) {
            switch (m_owner->m_weapon->UnkSlot6()) {
            case Weapon::Type::Stick:
                motion = 0x69;
                break;
            default:
                motion = 0x6B;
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
                m_requestedMotions[0] = m_firstMotionId + 0x4A;
            } else {
                m_requestedMotions[0] = m_firstMotionId + 0x4B;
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
            m_requestedMotions[0] = m_firstMotionId + 0x69;
        } else {
            m_requestedMotions[0] = m_firstMotionId + 0x67;
            if (field_0x7E0 != 0) {
                field_0x7E0->SetMotion(MotionHand::STATE_IDLE_B, 0.0f);
            }
        }
        m_motionParameter = 0.0f;
        m_phase = 2;
    }
    m_requestedMotions[1] = -1;
    field_0x48C = false;
}

void ShadowMotion::fn_800B38C8() {
    /* The motions of the four speed ranges, by whether the status bit HoldObject is set
     * (placeholder name). */
    static const int motions[2][4][2] = {
        {{0x67, 0x93}, {0x93, 0x88}, {0x88, 0x91}, {0x91, 0x66}},
        {{0x85, 0x87}, {0x87, 0x88}, {0x88, 0x88}, {0x88, 0x88}},
    };
    int flag = m_owner->m_status.Test(PlayerStatus::HoldObject) ? 1 : 0;
    float speed = m_motionParameter;
    MotionHand::State handState;
    int first;
    int second;
    int range;
    if (speed < 1.0f) {
        m_blendRatio = speed;
        range = 1;
        m_speedFactor = 1.0f;
        first = motions[flag][0][0];
        second = motions[flag][0][1];
        handState = MotionHand::STATE_FIST;
    } else if (speed < 2.0f) {
        range = 2;
        m_blendRatio = speed - 1.0f;
        handState = MotionHand::STATE_FIST;
        first = motions[flag][1][0];
        m_speedFactor = 1.0f;
        second = motions[flag][1][1];
    } else if (speed < 3.0f) {
        range = 3;
        m_blendRatio = speed - 2.0f;
        handState = MotionHand::STATE_NONE;
        first = motions[flag][2][0];
        m_speedFactor = 1.0f;
        second = motions[flag][2][1];
    } else {
        m_blendRatio = speed - 3.0f;
        first = motions[flag][3][0];
        second = motions[flag][3][1];
        m_blendRatio = m_blendRatio < 1.0f ? m_blendRatio : 1.0f;
        range = 4;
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
    if (m_phase != range) {
        if (m_phase > 0) {
            m_blendFrames = 0.0f;
            float fraction = GetMotionProgress();
            ApplyRequestedMotions();
            SetMotionProgress(fraction);
        }
        if (field_0x7E0 != 0) {
            field_0x7E0->SetMotion(handState, 10.0f);
        }
        m_phase = range;
    }
}

void ShadowMotion::fn_800B36F8() {
    Vector3 forward(m_owner->GetForward());
    Vector3 up(m_owner->field_0x18.Normalized());
    Vector3 side(Cross(m_owner->m_normal, up).Normalized());
    float dot = Dot(forward, up);
    int first;
    int second;
    if (dot > 0.0f) {
        first = 0x88;
        m_blendRatio = 1.0f - dot;
        if (Dot(forward, side) > 0.0f) {
            second = 0x8F;
        } else {
            second = 0x8D;
        }
    } else if (dot > -0.5f) {
        if (Dot(forward, side) > 0.0f) {
            first = 0x8C;
            second = 0x8F;
        } else {
            first = 0x8B;
            second = 0x8D;
        }
        m_blendRatio = 2.0f * (0.5f + dot);
    } else {
        first = 0x8A;
        if (Dot(forward, side) > 0.0f) {
            second = 0x8C;
        } else {
            second = 0x8B;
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
        float fraction = GetMotionProgress();
        ApplyRequestedMotions();
        SetMotionProgress(fraction);
    }
}

void ShadowMotion::fn_800B3624() {
    switch (m_phase) {
    case 0: {
        if (m_owner->m_status.Test(PlayerStatus::HoldObject)) {
            m_requestedMotions[0] = m_firstMotionId + 0x7A;
            m_requestedMotions[1] = -1;
        } else {
            m_requestedMotions[0] = m_firstMotionId + 0x6D;
            m_requestedMotions[1] = m_firstMotionId + 0x75;
        }
        Vector3 forward(m_owner->GetForward());
        m_blendRatio = Dot(forward, m_owner->field_0x18) / 700.0f;
        if (m_blendRatio > 1.0f) {
            m_blendRatio = 1.0f;
        }
        m_phase++;
        break;
    }
    }
}

void ShadowMotion::fn_800B3538() {
    switch (m_phase) {
    case 0:
        if (m_requestedMotions[0] == m_firstMotionId + 0x70) {
            m_phase = 100;
            break;
        }
    case 1: {
        GroundRecord *object = m_owner->m_ground;
        if (!object->isFound || object->distance >= lbl_805EE5E4) {
            m_requestedMotions[0] = m_firstMotionId + 0x71;
            m_phase = 500;
        } else {
            m_requestedMotions[0] = m_firstMotionId + 0x6B;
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

void ShadowMotion::fn_800B34E0() {
    if (m_phase == 0) {
        if (m_currentMotions[0] != m_firstMotionId + 0x28) {
            if (m_currentMotions[0] == m_firstMotionId + 0x71) {
                m_requestedMotions[0] = m_firstMotionId + 0x74;
            } else {
                m_requestedMotions[0] = m_firstMotionId + 0x6C;
            }
        }
        m_requestedMotions[1] = -1;
        m_phase++;
    }
}

void ShadowMotion::fn_800B33D8() {
    switch (m_phase) {
    case 0: {
        Vector3 direction;
        fn_8040F990(0, &direction, m_owner->field_0x18, m_owner->m_up);
        direction.Normalize();
        switch (GetRelativeDirection(m_owner, direction)) {
        case DIRECTION_FRONT:
        case DIRECTION_BACK:
            m_requestedMotions[0] = m_firstMotionId + 0x6F;
            break;
        case DIRECTION_RIGHT:
            m_requestedMotions[0] = m_firstMotionId + 0x8F;
            break;
        case DIRECTION_LEFT:
            m_requestedMotions[0] = m_firstMotionId + 0x8D;
            break;
        }
        m_requestedMotions[1] = -1;
        m_phase++;
        break;
    }
    case 1:
        if (IsMotionEnd(m_owner)) {
            m_requestedMotions[0] = m_firstMotionId + 0x6B;
            m_blendFrames = 10.0f;
            m_phase++;
        }
        break;
    }
}

void ShadowMotion::fn_800B334C() {
    if (m_phase == 0) {
        if (m_requestedMotions[0] == m_firstMotionId + 0x70) {
            m_phase = 2;
            return;
        }
        if (m_requestedMotions[0] == m_firstMotionId + 0x6D &&
            m_requestedMotions[1] == m_firstMotionId + 0x75) {
            m_requestedMotions[0] = m_firstMotionId + 0x6E;
            m_requestedMotions[1] = m_firstMotionId + 0x76;
        } else {
            m_requestedMotions[0] = m_firstMotionId + 0x6E;
            m_requestedMotions[1] = -1;
        }
        m_blendFrames = 0.0f;
        m_speedFactor = 1.0f;
        m_phase = 1;
    }
}

void ShadowMotion::fn_800B32B4() {
    switch (m_phase) {
    case 1:
        if (m_currentMotions[0] == m_requestedMotions[0] && IsMotionEnd(m_owner)) {
            m_owner->m_motionWorkFlags.Reset(3);
            m_requestedMotions[0] = m_firstMotionId + 0x70;
            m_requestedMotions[1] = -1;
            m_blendFrames = 0.0f;
            m_speedFactor = 1.0f;
            m_phase++;
        }
        break;
    }
}

void ShadowMotion::fn_800B31E0() {
    int motion = -1;
    switch (m_phase) {
    case 0: {
        int start = 0x2C;
        if (m_requestedMotions[0] == m_firstMotionId + 0x38) {
            start = 0x37;
        }
        motion = start;
        m_phase++;
        break;
    }
    case 1:
        if (IsMotionEnd(m_owner)) {
            motion = 0x37;
        }
        if (m_motionParameter > 0.0f) {
            motion = 0x3A;
        } else if (m_motionParameter < 0.0f) {
            motion = 0x38;
        }
        break;
    }
    if (motion >= 0) {
        m_requestedMotions[0] = motion + (m_firstMotionId - 1);
    }
    m_requestedMotions[1] = -1;
    m_motionParameter = 0.0f;
}

void ShadowMotion::fn_800B30F8() {
    int motion = -1;
    switch (m_phase) {
    case 0:
        motion = 0x30;
        m_phase++;
        break;
    case 1:
        if (IsMotionEnd(m_owner)) {
            motion = 0x35;
        }
        if (m_motionParameter > 0.0f) {
            motion = 0x36;
        } else if (m_motionParameter < 0.0f) {
            motion = 0x33;
            m_phase = 100;
        }
        break;
    case 100:
        if (m_motionParameter < 0.0f) {
            break;
        }
        motion = 0x34;
        m_phase = 1;
        break;
    }
    if (motion >= 0) {
        m_requestedMotions[0] = motion + (m_firstMotionId - 1);
    }
    m_requestedMotions[1] = -1;
    m_motionParameter = 0.0f;
}

void ShadowMotion::fn_800B2F48() {
    int motion = -1;
    switch (m_phase) {
    case 0:
        if (m_motionParameter < 0.0f) {
            if (m_previousMotionState == STATE_GRIND_ATTACK ||
                m_previousMotionState == STATE_GRIND_THROW) {
                m_phase = 300;
            } else {
                m_phase = 301;
                motion = 0x5D;
            }
        } else {
            if (m_previousMotionState == STATE_GRIND_ATTACK ||
                m_previousMotionState == STATE_GRIND_THROW) {
                m_phase = 100;
            } else {
                m_phase = 101;
                motion = 0x63;
            }
        }
        break;
    case 100:
        motion = 0x54;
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
        motion = 0x61;
        break;
    case 300:
        motion = 0x58;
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
        motion = 0x62;
        break;
    }
    if (motion > 0) {
        m_requestedMotions[0] = motion + (m_firstMotionId - 1);
    }
    m_requestedMotions[1] = -1;
}

void ShadowMotion::fn_800B2EA4() {
    int motion = m_requestedMotions[0];
    switch (m_phase) {
    case 0: {
        int start;
        if (m_motionParameter > 0.0f) {
            start = 0x90;
        } else {
            start = 0x8E;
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

void ShadowMotion::fn_800B2E28() {
    switch (m_phase) {
    case 0: {
        int motion = m_owner->m_status.Test(PlayerStatus::OnGround) ? 0x86 : 0x7C;
        m_requestedMotions[0] = motion + (m_firstMotionId - 1);
        m_requestedMotions[1] = -1;
        m_phase++;
        break;
    }
    }
}

void ShadowMotion::fn_800B2D38() {
    int motion = -1;
    switch (m_phase) {
    case 0:
        motion = 0x4F;
        m_phase++;
        break;
    case 1:
        if (IsMotionEnd(m_owner)) {
            motion = 0x4D;
            m_phase++;
        }
        break;
    case 2:
        m_owner->m_motionWorkFlags.Reset(3);
        if (m_motionParameter != 0.0f) {
            if (m_motionParameter > 0.0f) {
                motion = 0x50;
            } else {
                motion = 0x4E;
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

void ShadowMotion::fn_800B2C70() {
    /* The two motions that the state picks between at random (placeholder name). */
    static const int motions[2] = {0x7F, 0x80};
    int motion = m_requestedMotions[0];
    switch (m_phase) {
    case 0:
        motion = motions[static_cast<int>(100.0f * fn_8040EE90()) & 1] + (m_firstMotionId - 1);
        SetMotionProgress(0.0f);
        m_phase++;
        break;
    case 1:
        if (IsMotionEnd(m_owner)) {
            motion = m_firstMotionId + 0x6B;
            m_blendFrames = 20.0f;
            m_phase = 200;
        }
        break;
    }
    m_requestedMotions[0] = motion;
    m_requestedMotions[1] = -1;
}

void ShadowMotion::fn_800B2C0C() {
    if (m_phase == 0) {
        if (m_requestedMotions[0] == m_firstMotionId + 0x5C ||
            m_requestedMotions[0] == m_firstMotionId + 0x57 ||
            m_requestedMotions[0] == m_firstMotionId + 0x59) {
            m_requestedMotions[0] = m_firstMotionId + 0x59;
        } else {
            m_requestedMotions[0] = m_firstMotionId + 0x55;
        }
        m_requestedMotions[1] = -1;
        m_phase++;
    }
}

void ShadowMotion::fn_800B2B48() {
    m_requestedMotions[1] = -1;
    switch (m_phase) {
    case 0:
        m_requestedMotions[0] = m_firstMotionId + 0x77;
        SetMotionProgress(0.0f);
        m_phase++;
        break;
    case 1:
        if (IsMotionEnd(m_owner)) {
            m_requestedMotions[0] = m_firstMotionId + 0x78;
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

void ShadowMotion::fn_800B2B44() {}

void ShadowMotion::fn_800B2A84() {
    switch (m_phase) {
    case 0:
        if (IsMotionEnd(m_owner)) {
            m_owner->m_motionWorkFlags.Reset(3);
            m_requestedMotions[0] = m_firstMotionId + 0x43;
            m_phase++;
        }
        break;
    case 1:
        m_owner->m_motionWorkFlags.Reset(3);
        if (m_owner->m_status.Test(PlayerStatus::OnGround)) {
            m_requestedMotions[0] = m_firstMotionId + 0x44;
            m_phase++;
        }
        break;
    }
}

void ShadowMotion::fn_800B2A18() {
    if (m_owner->m_status.Test(PlayerStatus::OnGround)) {
        m_requestedMotions[0] = m_firstMotionId + 0x81;
        m_requestedMotions[1] = -1;
    } else {
        m_requestedMotions[0] = m_firstMotionId + 0x82;
        m_requestedMotions[1] = -1;
    }
}

void ShadowMotion::fn_800B2844() {
    Vector3 direction;
    fn_8040F990(0, &direction, m_owner->field_0x18, m_owner->m_normal);
    float length = direction.Length();
    if (length <= 15.0f) {
        m_phase = 0;
    } else {
        m_phase = 1;
    }
    if (m_phase == 0) {
        m_blendFrames = 30.0f;
        m_requestedMotions[0] = m_firstSuperMotionId + 0xC;
        m_requestedMotions[1] = -1;
    } else {
        direction.Normalize();
        Vector3 forward(m_owner->GetForward());
        Vector3 side(Cross(m_owner->m_normal, direction).Normalized());
        float dot = Dot(forward, direction);
        m_blendRatio = 1.0f - fn_8000A980(dot);
        int first;
        if (dot > 0.0f) {
            if (length <= 100.0f) {
                first = 0xE;
            } else {
                first = 0x12;
            }
        } else {
            first = 0xF;
        }
        int second;
        if (Dot(forward, side) > 0.0f) {
            second = 0x11;
        } else {
            second = 0x10;
        }
        int motion0 = first + (m_firstSuperMotionId - 1);
        int motion1 = second + (m_firstSuperMotionId - 1);
        if (m_requestedMotions[0] != motion0 || m_requestedMotions[1] != motion1) {
            m_blendFrames = 30.0f;
            m_requestedMotions[0] = motion0;
            m_requestedMotions[1] = motion1;
            float fraction = GetMotionProgress();
            ApplyRequestedMotions();
            SetMotionProgress(fraction);
        }
    }
}

void ShadowMotion::fn_800B2814() {
    if (m_phase == 0) {
        m_requestedMotions[0] = m_firstSuperMotionId + 0xA;
        m_requestedMotions[1] = -1;
        m_phase++;
    }
}

void ShadowMotion::fn_800B27E4() {
    if (m_phase == 0) {
        m_requestedMotions[0] = m_firstSuperMotionId + 0xB;
        m_requestedMotions[1] = -1;
        m_phase++;
    }
}

/* The callback of the upper arm nodes (behaviour inferred): blends the node towards the solution
 * for the arm when its target is set, otherwise turns the node towards the point that the owner
 * aims at. */
static void fn_800B23B0(_stMtnCallbackParam *data, PlayerMotion::Limb limb) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkIKRecord_800B1264 &record = motion->field_0x490[limb];
    if (record.field_0xD0 == 0.0f) {
        return;
    }
    if (record.field_0xCC) {
        Vector3 target;
        if (record.field_0xC0) {
            IKEventArgs args;
            args.param = data;
            args.targetPosition = &target;
            record.field_0xC0(args);
        } else {
            target = fn_8040FB08(&record.field_0x90);
        }
        if (limb == PlayerMotion::LIMB_LEFT_ARM) {
            Matrix34 frame = Matrix34::Translation(fn_8040FB08(data->matrix));
            frame *= motion->m_owner->m_smoothNormalMatrix;
            frame.RotateZ(motion->m_owner->m_rotation.z);
            frame.RotateX(motion->m_owner->m_rotation.x);
            frame.RotateY(motion->m_owner->m_rotation.y);
            frame.RotateZ(-40.0f * (lbl_805FAD38 / 180.0f));
            SolveThreeJointIKNegative(&record.field_0x0[0], &record.field_0x0[1],
                                      &record.field_0x0[2], &target, &frame, 1.4f, 0.5f, 1.35103f);
        } else {
            Matrix34 frame = Matrix34::Translation(fn_8040FB08(data->matrix));
            frame *= motion->m_owner->m_smoothNormalMatrix;
            frame.RotateZ(motion->m_owner->m_rotation.z);
            frame.RotateX(motion->m_owner->m_rotation.x);
            frame.RotateY(motion->m_owner->m_rotation.y);
            frame.RotateY(90.0f * (lbl_805FAD38 / 180.0f));
            SolveThreeJointIKReversed(&record.field_0x0[0], &record.field_0x0[1],
                                      &record.field_0x0[2], &target, &frame, 1.4f, 0.5f, 1.35103f);
            Matrix34 scale(lbl_805E0720);
            scale.Scale(1.0f, 1.0f, 1.2f * record.field_0xD0);
            record.field_0x0[2] *= scale;
        }
        Matrix34 current;
        MotionMatrixToMatrix34(&current, data->matrix);
        Matrix34 result = fn_8040EFA4(&current, &record.field_0x0[0], record.field_0xD0);
        Matrix34ToMotionMatrix(data->matrix, &result);
    } else {
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, data->matrix);
        Vector3 target(motion->m_owner->m_target->GetSmoothedAimPos());
        Vector3 position(fn_8040FB08(&matrix));
        fn_8040FA20(&matrix, Vector3(0.0f, 0.0f, 0.0f));
        Vector3 forward(matrix * Vector3(0.0f, 0.0f, 1.0f));
        Vector3 direction;
        direction = target - position;
        direction.Normalize();
        float dot = Dot(forward, direction);
        if (dot < 0.99995f) {
            float angle = record.field_0xD0 * SafeAcos(dot);
            Vector3 axis(Cross(forward, direction).Normalized());
            matrix = fn_80049778(axis.Normalized(), angle) * matrix;
        }
        fn_8040FA20(&matrix, position);
        Matrix34ToMotionMatrix(data->matrix, &matrix);
    }
}

/* The callback of the second nodes of the arms (behaviour inferred; see fn_800B23B0). */
static void fn_800B21A8(_stMtnCallbackParam *data, PlayerMotion::Limb limb) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkIKRecord_800B1264 &record = motion->field_0x490[limb];
    if (record.field_0xD0 == 0.0f) {
        return;
    }
    if (record.field_0xCC) {
        Matrix34 current;
        MotionMatrixToMatrix34(&current, data->matrix);
        Matrix34 result = fn_8040EFA4(&current, &record.field_0x0[1], record.field_0xD0);
        Matrix34ToMotionMatrix(data->matrix, &result);
    } else {
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, data->matrix);
        Vector3 target(motion->m_owner->m_target->GetSmoothedAimPos());
        Vector3 position(fn_8040FB08(&matrix));
        fn_8040FA20(&matrix, Vector3(0.0f, 0.0f, 0.0f));
        Vector3 forward(matrix * Vector3(0.0f, 0.0f, 1.0f));
        if (record.field_0xD0 > 0.0f) {
            Vector3 direction;
            direction = target - position;
            direction.Normalize();
            float dot = Dot(forward, direction);
            if (dot < 0.99995f) {
                float angle = record.field_0xD0 * SafeAcos(dot);
                Vector3 axis(Cross(forward, direction).Normalized());
                matrix = fn_80049778(axis.Normalized(), angle) * matrix;
            }
        }
        fn_8040FA20(&matrix, position);
        Matrix34ToMotionMatrix(data->matrix, &matrix);
    }
}

/* The callback of the third nodes of the arms (behaviour inferred; see fn_800B23B0). */
static void fn_800B1FB0(_stMtnCallbackParam *data, PlayerMotion::Limb limb) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkIKRecord_800B1264 &record = motion->field_0x490[limb];
    if (record.field_0xD0 == 0.0f) {
        return;
    }
    if (record.field_0xCC) {
        Matrix34 current;
        MotionMatrixToMatrix34(&current, data->matrix);
        Matrix34 result = fn_8040EFA4(&current, &record.field_0x0[2], record.field_0xD0);
        Matrix34ToMotionMatrix(data->matrix, &result);
    } else {
        Vector3 target(motion->m_owner->m_target->GetSmoothedAimPos());
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, data->matrix);
        Vector3 position(fn_8040FB08(&matrix));
        fn_8040FA20(&matrix, Vector3(0.0f, 0.0f, 0.0f));
        Vector3 forward(matrix * Vector3(0.0f, 0.0f, 1.0f));
        Vector3 direction;
        direction = target - position;
        direction.Normalize();
        float dot = Dot(forward, direction);
        if (dot < 0.99995f) {
            float angle = record.field_0xD0 * SafeAcos(dot);
            Vector3 axis(Cross(forward, direction).Normalized());
            matrix = fn_80049778(axis.Normalized(), angle) * matrix;
        }
        fn_8040FA20(&matrix, position);
        Matrix34ToMotionMatrix(data->matrix, &matrix);
    }
}

/* The callbacks of the arms' nodes: 0x19-0x1B of the left arm, 0x15-0x17 of the right arm. */
static void fn_800B1F8C(_stMtnCallbackParam *data) {
    fn_800B23B0(data, PlayerMotion::LIMB_LEFT_ARM);
}

static void fn_800B1F68(_stMtnCallbackParam *data) {
    fn_800B21A8(data, PlayerMotion::LIMB_LEFT_ARM);
}

static void fn_800B1F44(_stMtnCallbackParam *data) {
    fn_800B1FB0(data, PlayerMotion::LIMB_LEFT_ARM);
}

static void fn_800B1F20(_stMtnCallbackParam *data) {
    fn_800B23B0(data, PlayerMotion::LIMB_RIGHT_ARM);
}

static void fn_800B1EFC(_stMtnCallbackParam *data) {
    fn_800B21A8(data, PlayerMotion::LIMB_RIGHT_ARM);
}

static void fn_800B1ED8(_stMtnCallbackParam *data) {
    fn_800B1FB0(data, PlayerMotion::LIMB_RIGHT_ARM);
}

/* Returns from turned by weight towards to: a copy of to for a weight of 1 or more, otherwise a
 * rotation interpolated between from's and to's with a zero translation (behaviour inferred). The
 * matrix is returned by value (inferred): the original passes its return slot straight to
 * Matrix34::Rotation, and fn_800B1838 assigns the result to its matrix through a call temporary. */
static Matrix34 fn_800B1D34(Matrix34 *from, Matrix34 *to, float weight) {
    if (weight >= 1.0f) {
        return *to;
    }
    Quat rotationFrom;
    Quat rotationTo;
    Vector3 back;
    Vector3 up;
    rotationTo = Quat::FromMatrix(*to);
    up = *from * Vector3(0.0f, 1.0f, 0.0f);
    back = *from * Vector3(0.0f, 0.0f, -1.0f);
    UnkRotation3 rotation = fn_8040F364(back.Normalized(), up.Normalized());
    Matrix34 matrix(lbl_805E0720);
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    matrix.RotateZ(rotation.z);
    rotationFrom = Quat::FromMatrix(matrix);
    return Matrix34::Rotation(Quat::Slerp(rotationFrom, rotationTo, weight));
}

/* The callback of the left hand's node, 0x1C (behaviour inferred): while the status bit HasWeapon
 * is set, turns the hand towards the point that the owner aims at, by the weight of the left
 * arm. */
static void fn_800B1B1C(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->m_owner->m_status.Test(PlayerStatus::HasWeapon)) {
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, data->matrix);
        Vector3 position(fn_8040FB08(&matrix));
        fn_8040FA20(&matrix, lbl_805E07A0);
        if (motion->field_0x490[PlayerMotion::LIMB_LEFT_ARM].field_0xD0 > 0.0f) {
            Vector3 up;
            Vector3 forward;
            Vector3 side;
            Vector3 target(motion->m_owner->m_target->GetSmoothedAimPos());
            forward = (position - target).Normalized();
            up = -motion->m_owner->m_target->TransformToWorld(Vector3(0.0f, 1.0f, 0.0f));
            side = Cross(up, forward);
            up = Cross(forward, side).Normalized();
            UnkRotation3 rotation = fn_8040F364(forward, up);
            Matrix34 turn;
            turn.SetIdentity();
            turn.RotateY(rotation.y);
            turn.RotateX(rotation.x);
            turn.RotateZ(rotation.z);
            matrix = fn_800B1D34(&matrix, &turn,
                                 motion->field_0x490[PlayerMotion::LIMB_LEFT_ARM].field_0xD0);
        }
        fn_8040FA20(&matrix, position);
        Matrix34ToMotionMatrix(data->matrix, &matrix);
    }
}

/* The callback of the right hand's node, 0x18 (behaviour inferred): while the status bit HoldObject
 * is set and the owner holds an object, turns the hand to the owner's facing, by the weight of the
 * right arm, and passes the hand's position and the owner's facing to the object's grab position
 * handler. */
static void fn_800B1838(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (!motion->m_owner->m_status.Test(PlayerStatus::HoldObject)) {
        return;
    }
    if (motion->m_owner->GetHeldObject().expired()) {
        return;
    }
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, data->matrix);
    Vector3 position(fn_8040FB08(&matrix));
    fn_8040FA20(&matrix, Vector3(0.0f, 0.0f, 0.0f));
    if (motion->field_0x490[PlayerMotion::LIMB_RIGHT_ARM].field_0xD0 > 0.0f) {
        Vector3 axis;
        axis = -motion->m_owner->GetUp();
        Vector3 forward;
        forward = motion->m_owner->GetForward();
        Vector3 up;
        up = Cross(axis, forward);
        axis = Cross(forward, up).Normalized();
        UnkRotation3 rotation = fn_8040F364(forward, axis);
        Matrix34 turn;
        turn.SetIdentity();
        turn.RotateY(rotation.y);
        turn.RotateX(rotation.x);
        turn.RotateZ(rotation.z);
        matrix = fn_800B1D34(&matrix, &turn,
                             motion->field_0x490[PlayerMotion::LIMB_RIGHT_ARM].field_0xD0);
    }
    fn_8040FA20(&matrix, position);
    Matrix34ToMotionMatrix(data->matrix, &matrix);
    boost::shared_ptr<PickupCharInfo> held = motion->m_owner->GetHeldObject().lock();
    Vector3 axis;
    axis = motion->m_owner->GetUp();
    Vector3 forward;
    forward = motion->m_owner->GetForward();
    UnkRotation3 rotation = fn_8040F364(forward, axis);
    Matrix34 frame = Matrix34::Translation(position);
    frame.RotateY(rotation.y);
    frame.RotateX(rotation.x);
    frame.RotateZ(rotation.z);
    held->fn_801E41C4(&frame);
}

/* The callback of the head's node, 0x1E: turns the head by the rotation at 0x47C (fn_800B1308). */
static void fn_800B1808(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    motion->field_0x47C.fn_800B1308(data, motion->field_0x478);
}

/* The callbacks of the legs' nodes, 0x29-0x2B of the right leg and 0x2D-0x2F of the left leg
 * (behaviour inferred): while the leg's target is set, they store its matrices in the nodes, the
 * first after solving the two-joint chain towards the target. */
static void fn_800B1798(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkIKRecord_800B1264 &record = motion->field_0x490[PlayerMotion::LIMB_RIGHT_LEG];
    if (record.field_0xCC) {
        SolveTwoJointIK(&record.field_0x0[0], &record.field_0x0[1], 1.6750001f, 2.525f,
                        fn_8040FB08(&record.field_0x90), data->matrix);
        Matrix34ToMotionMatrix(data->matrix, &record.field_0x0[0]);
    }
}

static void fn_800B1760(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->field_0x490[PlayerMotion::LIMB_RIGHT_LEG].field_0xCC) {
        Matrix34ToMotionMatrix(data->matrix,
                               &motion->field_0x490[PlayerMotion::LIMB_RIGHT_LEG].field_0x0[1]);
    }
}

static void fn_800B1728(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->field_0x490[PlayerMotion::LIMB_RIGHT_LEG].field_0xCC) {
        Matrix34ToMotionMatrix(data->matrix,
                               &motion->field_0x490[PlayerMotion::LIMB_RIGHT_LEG].field_0x90);
    }
}

static void fn_800B16B8(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkIKRecord_800B1264 &record = motion->field_0x490[PlayerMotion::LIMB_LEFT_LEG];
    if (record.field_0xCC) {
        SolveTwoJointIK(&record.field_0x0[0], &record.field_0x0[1], 1.6750001f, 2.525f,
                        fn_8040FB08(&record.field_0x90), data->matrix);
        Matrix34ToMotionMatrix(data->matrix, &record.field_0x0[0]);
    }
}

static void fn_800B1680(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->field_0x490[PlayerMotion::LIMB_LEFT_LEG].field_0xCC) {
        Matrix34ToMotionMatrix(data->matrix,
                               &motion->field_0x490[PlayerMotion::LIMB_LEFT_LEG].field_0x0[1]);
    }
}

static void fn_800B1648(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->field_0x490[PlayerMotion::LIMB_LEFT_LEG].field_0xCC) {
        Matrix34ToMotionMatrix(data->matrix,
                               &motion->field_0x490[PlayerMotion::LIMB_LEFT_LEG].field_0x90);
    }
}

UnkRotation_800B1618::UnkRotation_800B1618() {
    field_0x0.SetIdentity();
}

/* Turns the node's rotation towards the owner's target, within limits, while bit 1 of the motion's
 * flags is set and the target object reports one (slot 2), and back towards the rest pose
 * otherwise, at most by a rate per second (behaviour inferred). */
void UnkRotation_800B1618::fn_800B1308(_stMtnCallbackParam *data, float dt) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    Vector2 angles(0.0f, 0.0f);
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, data->matrix);
    Quat target;
    float rate;
    if (motion->m_stateFlags.Test(PlayerMotion::FLAG_LOOK_AT_TARGET) &&
        motion->m_owner->m_target->HasAimPos()) {
        Vector3 local;
        Vector3 direction;
        Vector3 position;
        position = motion->m_owner->m_target->GetAimPos();
        local = matrix.Inverse() * position;
        direction = local.Normalized();
        angles = fn_8040F760(direction);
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
        fn_8040E988(&angles);
        target.SetIdentity();
        rate = 400.0f * (lbl_805FAD38 / 180.0f);
    }
    Vector3 back(Matrix34::Rotation(field_0x0) * Vector3(0.0f, 0.0f, -1.0f));
    Vector3 goal(0.0f, 0.0f, -1.0f);
    goal = RotateX(goal, angles.x);
    goal = RotateY(goal, angles.y);
    float angle = SafeAcos(Dot(back, goal));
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
    field_0x0 = Quat::Slerp(field_0x0, target, t);
    matrix.Rotate(field_0x0);
    Matrix34ToMotionMatrix(data->matrix, &matrix);
}

UnkIKRecord_800B1264::UnkIKRecord_800B1264() {
    field_0xCC = false;
    field_0xD0 = 0.0f;
}

UnkIKRecord_800B1264::~UnkIKRecord_800B1264() {}

} // namespace Shadow
} // namespace Player

void fn_800B10CC(Task *parent, const boost::shared_ptr<Player::PlayerBase> &owner,
                 const Player::Shadow::MotionResources &resources) {
    new Player::Shadow::ShadowMotion(parent, owner, resources);
}
