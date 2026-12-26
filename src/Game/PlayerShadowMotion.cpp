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

/* A state of the state table (placeholder name). fn_8006CB7C starts the motion field_0x0 (counted
 * from 1 above the first motion; -1 keeps the motion), passes field_0x8 to MotionHand and installs
 * the state functions; fn_800B3CA4 starts the motion field_0x4 when the first one ends. */
struct UnkMotionState_804B38A4 {
    /* 0x0 */ int field_0x0;
    /* 0x4 */ int field_0x4;
    /* 0x8 */ int field_0x8;
    /* 0xC */ const UnkStateFunctions_80521ED4 *field_0xC;
};
CHECK_SIZEOF(UnkMotionState_804B38A4, 0x10);

/* A threshold of fn_800B3538 (placeholder name) and the offset that fn_800B42A8 turns by the
 * owner's rotation (placeholder name); both are constructed at startup. */
static const float lbl_805EE5E4 = MetersToUnits(4.0f);
static Vector3 lbl_80576928(1.4375f, 3.0f, 0.28125f);

/* The motion node ids that fn_800B4328 binds to PlayerMotion's 14 node records, for the three
 * groups of owner ids that it selects (placeholder name): -1 and -2 select PlayerMotion's matrices
 * at 0x70 and 0xA0. */
static const int lbl_804B37FC[3][14] = {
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

/* The state table (placeholder name), indexed by the state that fn_8006CB7C receives. */
static const UnkMotionState_804B38A4 lbl_804B38A4[48] = {
    {-1, -1, 2, &lbl_80521EF8},     {-1, -1, 1, &lbl_80521F1C},      {-1, -1, 1, &lbl_80521F40},
    {-1, -1, 0, &lbl_80521F88},     {-1, -1, 0, &lbl_80521FAC},      {-1, -1, 0, &lbl_80521F64},
    {0x53, -1, 0, &lbl_80521ED4},   {-1, -1, 0, &lbl_80521FD0},      {0x2A, -1, 0, &lbl_80521ED4},
    {0x3C, -1, 0, &lbl_80521ED4},   {0x3B, -1, 0, &lbl_80521ED4},    {0x49, -1, 0, &lbl_80521ED4},
    {-1, -1, 1, &lbl_80522000},     {0x2C, 0x37, 6, &lbl_80521ED4},  {-1, -1, 6, &lbl_80522024},
    {-1, -1, 8, &lbl_80522048},     {0x98, 0x53, 0, &lbl_80521ED4},  {0x9C, 0x9B, 0, &lbl_80521ED4},
    {0x9A, 0x99, 0, &lbl_80521ED4}, {0x9E, -1, 0, &lbl_80521ED4},    {0x9D, -1, 0, &lbl_80521ED4},
    {-1, -1, 0, &lbl_8052206C},     {-1, -1, 0, &lbl_80522090},      {0x65, -1, 0, &lbl_80521ED4},
    {-1, -1, 0, &lbl_805220B4},     {0x84, -1, 0, &lbl_80521ED4},    {0x42, -1, 0, &lbl_80521ED4},
    {0x41, -1, 0, &lbl_80521ED4},   {-1, -1, 10, &lbl_805220D8},     {-1, -1, 0, &lbl_805220FC},
    {0x29, -1, 4, &lbl_80521ED4},   {0x2B, -1, 0, &lbl_80521ED4},    {-1, -1, 0, &lbl_80522120},
    {0x73, -1, 0, &lbl_80521ED4},   {0x74, -1, 0, &lbl_80521ED4},    {0x78, -1, 0, &lbl_80522144},
    {0x26, -1, 11, &lbl_80521ED4},  {0x27, 0x28, 12, &lbl_80521ED4}, {0x53, -1, 0, &lbl_80521ED4},
    {0x51, -1, 0, &lbl_80521ED4},   {0x39, -1, 6, &lbl_80521ED4},    {0x43, -1, 0, &lbl_80522174},
    {-1, -1, 0, &lbl_80522198},     {-1, -1, 0, &lbl_805221BC},      {-1, -1, 0, &lbl_805221E0},
    {-1, -1, 0, &lbl_80522204},     {-1, -1, 0, &lbl_8052221C},      {-1, -1, 0, &lbl_8052221C},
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
                           const UnkMotionResources_800B0D3C &resources)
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
        fn_8006C098(0);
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

void ShadowMotion::fn_8006CB7C(int arg0, float arg1) {
    if (!m_owner->m_status.Test(PlayerStatus::Electric) && field_0x42C != arg0) {
        field_0x428 = field_0x42C;
        field_0x42C = arg0;
        field_0x430 = arg1;
        field_0x43C = 1.0f;
        const UnkMotionState_804B38A4 *state = &lbl_804B38A4[field_0x42C];
        if (state->field_0x0 >= 0) {
            field_0x420[0] = state->field_0x0 + (field_0x3E0 - 1);
            field_0x420[1] = -1;
        }
        field_0x460 = state->field_0xC->field_0x0;
        field_0x46C = state->field_0xC->field_0xC;
        field_0x450 = 0;
        m_owner->m_motionWorkFlags.Clear();
        if (field_0x7E0 != 0) {
            field_0x7E0->fn_800B0148(state->field_0x8, field_0x430);
        }
    }
}

void ShadowMotion::UnkSlot3(std::vector<void *> &objects) {
    if (field_0x60.Test(2)) {
        objects.push_back(m_motionBinding->GetClump());
        field_0x7E0->fn_800B01C0(objects);
        field_0x7E4->fn_800B5C0C(objects);
        if (m_motionSub != 0) {
            m_motionSub->CollectModels(objects);
        }
    }
}

void ShadowMotion::UnkSlot13() {
    if (field_0x60.Test(3)) {
        field_0x60.Reset(3);
        if (m_motionBinding != 0) {
            objRpClumpForAllAtomicsToRender(m_motionBinding->GetClump());
        }
        if (field_0x7E0 != 0) {
            field_0x7E0->fn_800B0014();
        }
        if (field_0x7E4 != 0) {
            field_0x7E4->fn_800B5BE8();
        }
        if (m_motionSub != 0) {
            m_motionSub->Show();
        }
        if (m_owner->m_weapon != 0) {
            m_owner->m_weapon->UnkSlot14();
        }
    }
}

void ShadowMotion::UnkSlot14() {
    if (!field_0x60.Test(3)) {
        field_0x60.Set(3);
        if (m_motionBinding != 0) {
            objRpClumpForAllAtomicsToHide(m_motionBinding->GetClump());
        }
        if (field_0x7E0 != 0) {
            field_0x7E0->fn_800AFFF0();
        }
        if (field_0x7E4 != 0) {
            field_0x7E4->fn_800B5BC4();
        }
        if (m_motionSub != 0) {
            m_motionSub->Hide();
        }
        if (m_owner->m_weapon != 0) {
            m_owner->m_weapon->UnkSlot13();
        }
    }
}

void ShadowMotion::fn_8006C090(int arg0) {
    if (field_0x7E0 != 0) {
        field_0x7E0->fn_800B019C(arg0);
    }
}

void ShadowMotion::fn_8006C094(const UnkModelCommand_804CD558 &arg0, float arg1) {
    /* State 0x2F is the state whose functions are both null. */
    fn_8006CB7C(0x2F, arg1);
    field_0x430 = arg1;
    field_0x420[0] = arg0.field_0x0;
    if (field_0x7E0 != 0) {
        field_0x7E0->fn_800B0124(arg0, arg1);
    }
}

void ShadowMotion::fn_8006C098(int arg0) {
    if (field_0x490[arg0].field_0xCC) {
        field_0x490[arg0].field_0xCC = false;
        field_0x490[arg0].field_0xC0.Clear();
        field_0x490[arg0].field_0xD0 = 0.0f;
    }
}

void ShadowMotion::fn_8006C09C(int arg0, const Matrix34 &matrix) {
    field_0x490[arg0].field_0xCC = true;
    field_0x490[arg0].field_0x90 = matrix;
    field_0x490[arg0].field_0xC0.Clear();
    field_0x490[arg0].field_0xD0 = 1.0f;
}

void ShadowMotion::fn_8006C09C(int arg0, const IKEventCallback &callback) {
    field_0x490[arg0].field_0xCC = true;
    field_0x490[arg0].field_0xC0 = callback;
    field_0x490[arg0].field_0xD0 = 1.0f;
}

void ShadowMotion::fn_8006C0A4(int arg0, float arg1) {
    field_0x490[arg0].field_0xD0 = arg1;
}

float ShadowMotion::fn_8006C0A8(int arg0) {
    return field_0x490[arg0].field_0xD0;
}

void ShadowMotion::fn_800AA748(_stMtnPlayWork *&first, _stMtnPlayWork *&second) {
    if (field_0x7E0 != 0) {
        field_0x7E0->fn_800B0038(first, second);
    }
}

int ShadowMotion::fn_800AA740() {
    if (field_0x7E4 != 0) {
        return field_0x7E4->fn_800B5B90();
    }
    return 0;
}

/* Waits until the owner's resources are loaded (ResourceManager::GetLoadState gives LOAD_FINISHED),
 * then loads the model and the motions, creates the hand, eye and sub tasks and enters the running
 * mode with state 0x30 (behaviour inferred). */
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
        int state = field_0x42C;
        if (state != 0x30) {
            field_0x42C = 0x30;
            fn_8006CB7C(state, 0.0f);
        }
    }
}

void ShadowMotion::fn_800B4804(float dt) {
    field_0x60.Reset(2);
    if (field_0x3E8 != 0) {
        field_0xA0 = m_owner->m_smoothNormalMatrix;
        field_0xA0.RotateY(m_owner->m_rotation.y);
        field_0xA0.RotateX(m_owner->m_rotation.x);
        field_0xA0.RotateZ(m_owner->m_rotation.z);
        field_0x70 = field_0xA0;
        Vector3 offset;
        offset = field_0xA0 * Vector3(0.0f, MetersToUnits(-0.5f), 0.0f);
        field_0x48C = true;
        if (field_0x460) {
            (this->*field_0x460)();
        }
        Vector3 root;
        stMtnGetPosition(field_0x3E8, &root);
        root = m_owner->m_position + offset - root;
        stMtnTranslate(field_0x3E8, &root);
        Matrix34 matrix;
        Matrix34ToMotionMatrix(&matrix, &field_0xA0);
        stMtnSetRotationMatrix(field_0x3E8, &matrix);
        Vector3 head;
        head = field_0x70 * Vector3(0.0f, MetersToUnits(0.12f), -MetersToUnits(0.16f));
        fn_8040FA20(&field_0x70, m_owner->m_position + head);
        fn_8040FA20(&field_0xA0, m_owner->m_position);
        fn_800AA404();
        if (field_0x434 >= 0.0f) {
            stMtnRequestCurrentFrame(field_0x3E8, 0, field_0x434);
            field_0x7E0->fn_800B00F0(field_0x434);
            field_0x434 = -1.0f;
            field_0x44C = 0.0f;
        } else {
            field_0x44C = fn_800A9EF8();
        }
        stMtnRequestFrameSpeed(field_0x3E8, 0, field_0x44C);
        stMtnUpdatePlayWork(field_0x3E8);
        if (m_motionBinding != 0) {
            m_motionBinding->Update();
        }
        fn_800A9EA0();
        field_0x60.Set(2);
        if (field_0x48C) {
            Vector3 position;
            stMtnGetPosition(field_0x3E8, &position);
            m_owner->m_rootMove = position - offset - m_owner->m_position;
            m_owner->m_position = position - offset;
        } else {
            m_owner->m_rootMove.Clear();
        }
        fn_800AA0D4();
        if (field_0x46C) {
            (this->*field_0x46C)();
        }
    }
    field_0x7E0->fn_800B01E4();
    field_0x7E4->fn_800B5C30();
    if (m_motionSub != 0) {
        m_motionSub->fn_8034F728();
    }
    fn_800A9E48();
    m_owner->UpdateGround();
    if (!m_owner->m_status.Test(PlayerStatus::Hidden) &&
        !m_owner->m_status.Test(PlayerStatus::InVehicle)) {
        fn_803563D0(m_owner->m_ground, 4.0f);
    }
}

/* Calls UnkSlot13, or UnkSlot14 while the owner's IsHidden is true and, while the status bit
 * InvincibleForTime is set, on every other call (behaviour from the code). */
void ShadowMotion::fn_800B4754() {
    bool slot13 = true;
    if (m_owner->IsHidden()) {
        slot13 = false;
    }
    if (m_owner->m_status.Test(PlayerStatus::InvincibleForTime)) {
        if (++field_0x3EC & 1) {
            slot13 = false;
        }
    }
    if (slot13) {
        UnkSlot13();
    } else {
        UnkSlot14();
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
        manager->GetBoneId(field_0x7EC.field_0x70.field_0x0, field_0x7EC.field_0x70.field_0x4);
    field_0x3E0 =
        manager->GetMotionId(field_0x7EC.field_0x68.field_0x0, field_0x7EC.field_0x68.field_0x4);
    RpClump *clump = static_cast<RpClump *>(
        manager->GetData(field_0x7EC.field_0x0.field_0x0, field_0x7EC.field_0x0.field_0x4));
    if (clump != 0) {
        clump = RpClumpClone(clump);
        LandManager *worlds = LandManager::Instance();
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(clump));
        SetClumpWorld(worlds->GetWorld(index), clump);
        SetClumpMaterialParam(clump, GetMaterialParam());
    }
    field_0x3E8 = stMtnCreatePlayWork(boneId, 2);
    if (field_0x3E8 != 0) {
        if (clump != 0) {
            m_motionBinding = new MotionBinding(clump, field_0x3E8);
        }
        stMtnSetNodeCallback(field_0x3E8, 0x19, fn_800B1F8C, this);
        stMtnSetNodeCallback(field_0x3E8, 0x1A, fn_800B1F68, this);
        stMtnSetNodeCallback(field_0x3E8, 0x1B, fn_800B1F44, this);
        stMtnSetNodeCallback(field_0x3E8, 0x1C, fn_800B1B1C, this);
        stMtnSetNodeCallback(field_0x3E8, 0x15, fn_800B1F20, this);
        stMtnSetNodeCallback(field_0x3E8, 0x16, fn_800B1EFC, this);
        stMtnSetNodeCallback(field_0x3E8, 0x17, fn_800B1ED8, this);
        stMtnSetNodeCallback(field_0x3E8, 0x18, fn_800B1838, this);
        stMtnSetNodeCallback(field_0x3E8, 0x1E, fn_800B1808, this);
        stMtnSetNodeCallback(field_0x3E8, 0x29, fn_800B1798, this);
        stMtnSetNodeCallback(field_0x3E8, 0x2A, fn_800B1760, this);
        stMtnSetNodeCallback(field_0x3E8, 0x2B, fn_800B1728, this);
        stMtnSetNodeCallback(field_0x3E8, 0x2D, fn_800B16B8, this);
        stMtnSetNodeCallback(field_0x3E8, 0x2E, fn_800B1680, this);
        stMtnSetNodeCallback(field_0x3E8, 0x2F, fn_800B1648, this);
    }
}

void ShadowMotion::fn_800B442C() {
    RpClump *clump = 0;
    if (m_motionBinding != 0) {
        clump = m_motionBinding->GetClump();
        delete m_motionBinding;
    }
    if (field_0x3E8 != 0) {
        stMtnDestroyPlayWork(field_0x3E8);
    }
    if (clump != 0) {
        RpWorld *world = RpClumpGetWorld(clump);
        if (world != 0) {
            RpWorldRemoveClump(world, clump);
        }
        RpClumpDestroy(clump);
    }
    m_motionBinding = 0;
    field_0x3E8 = 0;
}

void ShadowMotion::fn_800B4328() {
    if (field_0x3E8 != 0) {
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
        for (int i = 0; i < 14; i++) {
            int id = ids[i];
            bool owned = true;
            Matrix34 *matrix;
            switch (id) {
            case -1:
                matrix = &field_0x70;
                break;
            case -2:
                matrix = &field_0xA0;
                break;
            default: {
                MotionTransform *transform = stMtnGetNodeTransform(field_0x3E8, id);
                if (transform == 0) {
                    matrix = field_0x7E0->fn_800B0084(id);
                    owned = false;
                } else {
                    matrix = &transform->matrix;
                }
                break;
            }
            }
            field_0xD0[i].field_0x0 = matrix;
            field_0xD0[i].field_0x34 = owned;
        }
    }
}

/* The callback of IK target 0 (fn_800B4088): the owner's position turned to the node's frame
 * (behaviour inferred). */
void ShadowMotion::fn_800B42A8(IKEventArgs &args) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, args.field_0x0->matrix);
    Vector3 target;
    target = m_owner->TransformDirection(lbl_80576928);
    target += fn_8040FB08(&matrix);
    *args.field_0x4 = target;
}

void ShadowMotion::fn_800B4088() {
    fn_8006C09C(0, boost::bind(&ShadowMotion::fn_800B42A8, this, _1));
}

void ShadowMotion::fn_800B3D40() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x420[0]) {
            fn_800A9F9C(0.0f);
        }
        field_0x450++;
        break;
    }
}

void ShadowMotion::fn_800B3CA4() {
    switch (field_0x450) {
    case 1: {
        const UnkMotionState_804B38A4 *state = &lbl_804B38A4[field_0x42C];
        if (state->field_0x4 >= 0) {
            if (fn_800A9E1C(m_owner)) {
                field_0x420[0] = state->field_0x4 + (field_0x3E0 - 1);
                field_0x420[1] = -1;
                field_0x450++;
            }
        } else {
            field_0x450++;
        }
        break;
    }
    }
}

void ShadowMotion::fn_800B3AAC() {
    switch (field_0x450) {
    case 0:
        if (field_0x440[0] == field_0x3E0 + 0x4A || field_0x440[0] == field_0x3E0 + 0x4B) {
            field_0x450 = 2;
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
        field_0x420[0] = motion + (field_0x3E0 - 1);
        field_0x450 = 3;
        break;
    }
    case 2:
        if (fn_800A9E1C(m_owner)) {
            field_0x450 = 1;
        }
    case 3:
        if (m_owner->m_weapon != 0 && m_owner->m_weapon->UnkSlot17()) {
            if (fn_8005B904(m_owner->m_weapon->UnkSlot5()) > 0.7f) {
                field_0x420[0] = field_0x3E0 + 0x4A;
            } else {
                field_0x420[0] = field_0x3E0 + 0x4B;
            }
            if (field_0x450 == 2) {
                fn_800A9F9C(0.0f);
            }
            field_0x450 = 2;
        }
        break;
    }
    if (field_0x438 < 0.0f) {
        if (field_0x438 < -1.5f) {
            field_0x420[0] = field_0x3E0 + 0x69;
        } else {
            field_0x420[0] = field_0x3E0 + 0x67;
            if (field_0x7E0 != 0) {
                field_0x7E0->fn_800B0148(3, 0.0f);
            }
        }
        field_0x438 = 0.0f;
        field_0x450 = 2;
    }
    field_0x420[1] = -1;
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
    float speed = field_0x438;
    int handState;
    int first;
    int second;
    int range;
    if (speed < 1.0f) {
        field_0x448 = speed;
        range = 1;
        field_0x43C = 1.0f;
        first = motions[flag][0][0];
        second = motions[flag][0][1];
        handState = 1;
    } else if (speed < 2.0f) {
        range = 2;
        field_0x448 = speed - 1.0f;
        handState = 1;
        first = motions[flag][1][0];
        field_0x43C = 1.0f;
        second = motions[flag][1][1];
    } else if (speed < 3.0f) {
        range = 3;
        field_0x448 = speed - 2.0f;
        handState = 0;
        first = motions[flag][2][0];
        field_0x43C = 1.0f;
        second = motions[flag][2][1];
    } else {
        field_0x448 = speed - 3.0f;
        first = motions[flag][3][0];
        second = motions[flag][3][1];
        field_0x448 = field_0x448 < 1.0f ? field_0x448 : 1.0f;
        range = 4;
        handState = 0;
        field_0x43C = 1.0f;
    }
    field_0x420[0] = first + (field_0x3E0 - 1);
    if (second >= 0) {
        field_0x420[1] = second + (field_0x3E0 - 1);
    } else {
        field_0x448 = 0.0f;
        field_0x420[1] = -1;
    }
    if (field_0x450 != range) {
        if (field_0x450 > 0) {
            field_0x430 = 0.0f;
            float fraction = fn_800AA064();
            fn_800AA404();
            fn_800A9F9C(fraction);
        }
        if (field_0x7E0 != 0) {
            field_0x7E0->fn_800B0148(handState, 10.0f);
        }
        field_0x450 = range;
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
        field_0x448 = 1.0f - dot;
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
        field_0x448 = 2.0f * (0.5f + dot);
    } else {
        first = 0x8A;
        if (Dot(forward, side) > 0.0f) {
            second = 0x8C;
        } else {
            second = 0x8B;
        }
        field_0x448 = 2.0f * (1.0f + dot);
    }
    int motion0;
    int motion1;
    int base = field_0x3E0 - 1;
    motion0 = first + base;
    motion1 = second + base;
    field_0x43C = field_0x438;
    if (field_0x420[0] != motion0 || field_0x420[1] != motion1) {
        field_0x420[0] = motion0;
        field_0x420[1] = motion1;
        float fraction = fn_800AA064();
        fn_800AA404();
        fn_800A9F9C(fraction);
    }
}

void ShadowMotion::fn_800B3624() {
    switch (field_0x450) {
    case 0: {
        if (m_owner->m_status.Test(PlayerStatus::HoldObject)) {
            field_0x420[0] = field_0x3E0 + 0x7A;
            field_0x420[1] = -1;
        } else {
            field_0x420[0] = field_0x3E0 + 0x6D;
            field_0x420[1] = field_0x3E0 + 0x75;
        }
        Vector3 forward(m_owner->GetForward());
        field_0x448 = Dot(forward, m_owner->field_0x18) / 700.0f;
        if (field_0x448 > 1.0f) {
            field_0x448 = 1.0f;
        }
        field_0x450++;
        break;
    }
    }
}

void ShadowMotion::fn_800B3538() {
    switch (field_0x450) {
    case 0:
        if (field_0x420[0] == field_0x3E0 + 0x70) {
            field_0x450 = 100;
            break;
        }
    case 1: {
        GroundRecord *object = m_owner->m_ground;
        if (!object->isFound || object->distance >= lbl_805EE5E4) {
            field_0x420[0] = field_0x3E0 + 0x71;
            field_0x450 = 500;
        } else {
            field_0x420[0] = field_0x3E0 + 0x6B;
        }
        break;
    }
    case 100:
        if (fn_800A9E1C(m_owner)) {
            field_0x450 = 1;
        }
        break;
    case 500:
        break;
    }
    field_0x420[1] = -1;
}

void ShadowMotion::fn_800B34E0() {
    if (field_0x450 == 0) {
        if (field_0x440[0] != field_0x3E0 + 0x28) {
            if (field_0x440[0] == field_0x3E0 + 0x71) {
                field_0x420[0] = field_0x3E0 + 0x74;
            } else {
                field_0x420[0] = field_0x3E0 + 0x6C;
            }
        }
        field_0x420[1] = -1;
        field_0x450++;
    }
}

void ShadowMotion::fn_800B33D8() {
    switch (field_0x450) {
    case 0: {
        Vector3 direction;
        fn_8040F990(0, &direction, m_owner->field_0x18, m_owner->m_up);
        direction.Normalize();
        switch (GetRelativeDirection(m_owner, direction)) {
        case DIRECTION_FRONT:
        case DIRECTION_BACK:
            field_0x420[0] = field_0x3E0 + 0x6F;
            break;
        case DIRECTION_RIGHT:
            field_0x420[0] = field_0x3E0 + 0x8F;
            break;
        case DIRECTION_LEFT:
            field_0x420[0] = field_0x3E0 + 0x8D;
            break;
        }
        field_0x420[1] = -1;
        field_0x450++;
        break;
    }
    case 1:
        if (fn_800A9E1C(m_owner)) {
            field_0x420[0] = field_0x3E0 + 0x6B;
            field_0x430 = 10.0f;
            field_0x450++;
        }
        break;
    }
}

void ShadowMotion::fn_800B334C() {
    if (field_0x450 == 0) {
        if (field_0x420[0] == field_0x3E0 + 0x70) {
            field_0x450 = 2;
            return;
        }
        if (field_0x420[0] == field_0x3E0 + 0x6D && field_0x420[1] == field_0x3E0 + 0x75) {
            field_0x420[0] = field_0x3E0 + 0x6E;
            field_0x420[1] = field_0x3E0 + 0x76;
        } else {
            field_0x420[0] = field_0x3E0 + 0x6E;
            field_0x420[1] = -1;
        }
        field_0x430 = 0.0f;
        field_0x43C = 1.0f;
        field_0x450 = 1;
    }
}

void ShadowMotion::fn_800B32B4() {
    switch (field_0x450) {
    case 1:
        if (field_0x440[0] == field_0x420[0] && fn_800A9E1C(m_owner)) {
            m_owner->m_motionWorkFlags.Reset(3);
            field_0x420[0] = field_0x3E0 + 0x70;
            field_0x420[1] = -1;
            field_0x430 = 0.0f;
            field_0x43C = 1.0f;
            field_0x450++;
        }
        break;
    }
}

void ShadowMotion::fn_800B31E0() {
    int motion = -1;
    switch (field_0x450) {
    case 0: {
        int start = 0x2C;
        if (field_0x420[0] == field_0x3E0 + 0x38) {
            start = 0x37;
        }
        motion = start;
        field_0x450++;
        break;
    }
    case 1:
        if (fn_800A9E1C(m_owner)) {
            motion = 0x37;
        }
        if (field_0x438 > 0.0f) {
            motion = 0x3A;
        } else if (field_0x438 < 0.0f) {
            motion = 0x38;
        }
        break;
    }
    if (motion >= 0) {
        field_0x420[0] = motion + (field_0x3E0 - 1);
    }
    field_0x420[1] = -1;
    field_0x438 = 0.0f;
}

void ShadowMotion::fn_800B30F8() {
    int motion = -1;
    switch (field_0x450) {
    case 0:
        motion = 0x30;
        field_0x450++;
        break;
    case 1:
        if (fn_800A9E1C(m_owner)) {
            motion = 0x35;
        }
        if (field_0x438 > 0.0f) {
            motion = 0x36;
        } else if (field_0x438 < 0.0f) {
            motion = 0x33;
            field_0x450 = 100;
        }
        break;
    case 100:
        if (field_0x438 < 0.0f) {
            break;
        }
        motion = 0x34;
        field_0x450 = 1;
        break;
    }
    if (motion >= 0) {
        field_0x420[0] = motion + (field_0x3E0 - 1);
    }
    field_0x420[1] = -1;
    field_0x438 = 0.0f;
}

void ShadowMotion::fn_800B2F48() {
    int motion = -1;
    switch (field_0x450) {
    case 0:
        if (field_0x438 < 0.0f) {
            if (field_0x428 == 0x20 || field_0x428 == 0x17) {
                field_0x450 = 300;
            } else {
                field_0x450 = 301;
                motion = 0x5D;
            }
        } else {
            if (field_0x428 == 0x20 || field_0x428 == 0x17) {
                field_0x450 = 100;
            } else {
                field_0x450 = 101;
                motion = 0x63;
            }
        }
        break;
    case 100:
        motion = 0x54;
    case 101:
        if (fn_800A9E1C(m_owner)) {
            field_0x450 = 100;
        }
        if (field_0x438 < 0.0f) {
            field_0x450 = 200;
        }
        break;
    case 200:
        field_0x430 = 0.0f;
        field_0x450 = 301;
        motion = 0x61;
        break;
    case 300:
        motion = 0x58;
    case 301:
        if (fn_800A9E1C(m_owner)) {
            field_0x450 = 300;
        }
        if (field_0x438 > 0.0f) {
            field_0x450 = 400;
        }
        break;
    case 400:
        field_0x430 = 0.0f;
        field_0x450 = 101;
        motion = 0x62;
        break;
    }
    if (motion > 0) {
        field_0x420[0] = motion + (field_0x3E0 - 1);
    }
    field_0x420[1] = -1;
}

void ShadowMotion::fn_800B2EA4() {
    int motion = field_0x420[0];
    switch (field_0x450) {
    case 0: {
        int start;
        if (field_0x438 > 0.0f) {
            start = 0x90;
        } else {
            start = 0x8E;
        }
        motion = start + (field_0x3E0 - 1);
        field_0x450++;
        break;
    }
    case 1:
        if (fn_800A9E1C(m_owner)) {
            field_0x450 = 200;
        }
        break;
    }
    field_0x420[0] = motion;
    field_0x420[1] = -1;
}

void ShadowMotion::fn_800B2E28() {
    switch (field_0x450) {
    case 0: {
        int motion = m_owner->m_status.Test(PlayerStatus::OnGround) ? 0x86 : 0x7C;
        field_0x420[0] = motion + (field_0x3E0 - 1);
        field_0x420[1] = -1;
        field_0x450++;
        break;
    }
    }
}

void ShadowMotion::fn_800B2D38() {
    int motion = -1;
    switch (field_0x450) {
    case 0:
        motion = 0x4F;
        field_0x450++;
        break;
    case 1:
        if (fn_800A9E1C(m_owner)) {
            motion = 0x4D;
            field_0x450++;
        }
        break;
    case 2:
        m_owner->m_motionWorkFlags.Reset(3);
        if (field_0x438 != 0.0f) {
            if (field_0x438 > 0.0f) {
                motion = 0x50;
            } else {
                motion = 0x4E;
            }
            field_0x450++;
        }
        break;
    }
    if (motion >= 0) {
        field_0x420[0] = motion + (field_0x3E0 - 1);
        field_0x420[1] = -1;
    }
    field_0x438 = 0.0f;
}

void ShadowMotion::fn_800B2C70() {
    /* The two motions that the state picks between at random (placeholder name). */
    static const int motions[2] = {0x7F, 0x80};
    int motion = field_0x420[0];
    switch (field_0x450) {
    case 0:
        motion = motions[static_cast<int>(100.0f * fn_8040EE90()) & 1] + (field_0x3E0 - 1);
        fn_800A9F9C(0.0f);
        field_0x450++;
        break;
    case 1:
        if (fn_800A9E1C(m_owner)) {
            motion = field_0x3E0 + 0x6B;
            field_0x430 = 20.0f;
            field_0x450 = 200;
        }
        break;
    }
    field_0x420[0] = motion;
    field_0x420[1] = -1;
}

void ShadowMotion::fn_800B2C0C() {
    if (field_0x450 == 0) {
        if (field_0x420[0] == field_0x3E0 + 0x5C || field_0x420[0] == field_0x3E0 + 0x57 ||
            field_0x420[0] == field_0x3E0 + 0x59) {
            field_0x420[0] = field_0x3E0 + 0x59;
        } else {
            field_0x420[0] = field_0x3E0 + 0x55;
        }
        field_0x420[1] = -1;
        field_0x450++;
    }
}

void ShadowMotion::fn_800B2B48() {
    field_0x420[1] = -1;
    switch (field_0x450) {
    case 0:
        field_0x420[0] = field_0x3E0 + 0x77;
        fn_800A9F9C(0.0f);
        field_0x450++;
        break;
    case 1:
        if (fn_800A9E1C(m_owner)) {
            field_0x420[0] = field_0x3E0 + 0x78;
            field_0x450++;
        }
    case 2:
        if (field_0x438 != 0.0f) {
            field_0x450 = 0;
        }
        break;
    }
    field_0x438 = 0.0f;
}

void ShadowMotion::fn_800B2B44() {}

void ShadowMotion::fn_800B2A84() {
    switch (field_0x450) {
    case 0:
        if (fn_800A9E1C(m_owner)) {
            m_owner->m_motionWorkFlags.Reset(3);
            field_0x420[0] = field_0x3E0 + 0x43;
            field_0x450++;
        }
        break;
    case 1:
        m_owner->m_motionWorkFlags.Reset(3);
        if (m_owner->m_status.Test(PlayerStatus::OnGround)) {
            field_0x420[0] = field_0x3E0 + 0x44;
            field_0x450++;
        }
        break;
    }
}

void ShadowMotion::fn_800B2A18() {
    if (m_owner->m_status.Test(PlayerStatus::OnGround)) {
        field_0x420[0] = field_0x3E0 + 0x81;
        field_0x420[1] = -1;
    } else {
        field_0x420[0] = field_0x3E0 + 0x82;
        field_0x420[1] = -1;
    }
}

void ShadowMotion::fn_800B2844() {
    Vector3 direction;
    fn_8040F990(0, &direction, m_owner->field_0x18, m_owner->m_normal);
    float length = direction.Length();
    if (length <= 15.0f) {
        field_0x450 = 0;
    } else {
        field_0x450 = 1;
    }
    if (field_0x450 == 0) {
        field_0x430 = 30.0f;
        field_0x420[0] = field_0x3E4 + 0xC;
        field_0x420[1] = -1;
    } else {
        direction.Normalize();
        Vector3 forward(m_owner->GetForward());
        Vector3 side(Cross(m_owner->m_normal, direction).Normalized());
        float dot = Dot(forward, direction);
        field_0x448 = 1.0f - fn_8000A980(dot);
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
        int motion0 = first + (field_0x3E4 - 1);
        int motion1 = second + (field_0x3E4 - 1);
        if (field_0x420[0] != motion0 || field_0x420[1] != motion1) {
            field_0x430 = 30.0f;
            field_0x420[0] = motion0;
            field_0x420[1] = motion1;
            float fraction = fn_800AA064();
            fn_800AA404();
            fn_800A9F9C(fraction);
        }
    }
}

void ShadowMotion::fn_800B2814() {
    if (field_0x450 == 0) {
        field_0x420[0] = field_0x3E4 + 0xA;
        field_0x420[1] = -1;
        field_0x450++;
    }
}

void ShadowMotion::fn_800B27E4() {
    if (field_0x450 == 0) {
        field_0x420[0] = field_0x3E4 + 0xB;
        field_0x420[1] = -1;
        field_0x450++;
    }
}

/* The node callback of the hand-side IK chains (behaviour inferred): blends the node towards the
 * solution of IK target index when the target is set, otherwise turns the node towards the owner's
 * target. */
static void fn_800B23B0(_stMtnCallbackParam *data, int index) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkIKRecord_800B1264 &record = motion->field_0x490[index];
    if (record.field_0xD0 == 0.0f) {
        return;
    }
    if (record.field_0xCC) {
        Vector3 target;
        if (record.field_0xC0) {
            IKEventArgs args;
            args.field_0x0 = data;
            args.field_0x4 = &target;
            record.field_0xC0(args);
        } else {
            target = fn_8040FB08(&record.field_0x90);
        }
        if (index == 1) {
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

/* The node callback of the middle joints of the IK chains (behaviour inferred; see fn_800B23B0). */
static void fn_800B21A8(_stMtnCallbackParam *data, int index) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkIKRecord_800B1264 &record = motion->field_0x490[index];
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

/* The node callback of the end joints of the IK chains (behaviour inferred; see fn_800B23B0). */
static void fn_800B1FB0(_stMtnCallbackParam *data, int index) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkIKRecord_800B1264 &record = motion->field_0x490[index];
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

/* The node callbacks of the two IK chains (nodes 0x15-0x17 and 0x19-0x1B). */
static void fn_800B1F8C(_stMtnCallbackParam *data) {
    fn_800B23B0(data, 1);
}

static void fn_800B1F68(_stMtnCallbackParam *data) {
    fn_800B21A8(data, 1);
}

static void fn_800B1F44(_stMtnCallbackParam *data) {
    fn_800B1FB0(data, 1);
}

static void fn_800B1F20(_stMtnCallbackParam *data) {
    fn_800B23B0(data, 0);
}

static void fn_800B1EFC(_stMtnCallbackParam *data) {
    fn_800B21A8(data, 0);
}

static void fn_800B1ED8(_stMtnCallbackParam *data) {
    fn_800B1FB0(data, 0);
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

/* The node callback of node 0x1C (behaviour inferred): turns the node towards the owner's target by
 * the weight of IK target 1 when the status bit HasWeapon is set. */
static void fn_800B1B1C(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->m_owner->m_status.Test(PlayerStatus::HasWeapon)) {
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, data->matrix);
        Vector3 position(fn_8040FB08(&matrix));
        fn_8040FA20(&matrix, lbl_805E07A0);
        if (motion->field_0x490[1].field_0xD0 > 0.0f) {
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
            matrix = fn_800B1D34(&matrix, &turn, motion->field_0x490[1].field_0xD0);
        }
        fn_8040FA20(&matrix, position);
        Matrix34ToMotionMatrix(data->matrix, &matrix);
    }
}

/* The node callback of node 0x18 (behaviour inferred): while the status bit HoldObject is set and
 * the owner holds an object, turns the node towards the owner's facing by the weight of IK target 0
 * and passes the node's frame to the held object's grab position handler. */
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
    if (motion->field_0x490[0].field_0xD0 > 0.0f) {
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
        matrix = fn_800B1D34(&matrix, &turn, motion->field_0x490[0].field_0xD0);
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

/* The node callback of node 0x1E: turns the node by the rotation at 0x47C (fn_800B1308). */
static void fn_800B1808(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    motion->field_0x47C.fn_800B1308(data, motion->field_0x478);
}

/* The node callbacks of nodes 0x29-0x2B and 0x2D-0x2F (behaviour inferred): while IK target 2 or 3
 * is set, they store its joint matrices in the nodes, the first after solving the two-joint chain
 * towards the target matrix. */
static void fn_800B1798(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkIKRecord_800B1264 &record = motion->field_0x490[2];
    if (record.field_0xCC) {
        SolveTwoJointIK(&record.field_0x0[0], &record.field_0x0[1], 1.6750001f, 2.525f,
                        fn_8040FB08(&record.field_0x90), data->matrix);
        Matrix34ToMotionMatrix(data->matrix, &record.field_0x0[0]);
    }
}

static void fn_800B1760(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->field_0x490[2].field_0xCC) {
        Matrix34ToMotionMatrix(data->matrix, &motion->field_0x490[2].field_0x0[1]);
    }
}

static void fn_800B1728(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->field_0x490[2].field_0xCC) {
        Matrix34ToMotionMatrix(data->matrix, &motion->field_0x490[2].field_0x90);
    }
}

static void fn_800B16B8(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    UnkIKRecord_800B1264 &record = motion->field_0x490[3];
    if (record.field_0xCC) {
        SolveTwoJointIK(&record.field_0x0[0], &record.field_0x0[1], 1.6750001f, 2.525f,
                        fn_8040FB08(&record.field_0x90), data->matrix);
        Matrix34ToMotionMatrix(data->matrix, &record.field_0x0[0]);
    }
}

static void fn_800B1680(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->field_0x490[3].field_0xCC) {
        Matrix34ToMotionMatrix(data->matrix, &motion->field_0x490[3].field_0x0[1]);
    }
}

static void fn_800B1648(_stMtnCallbackParam *data) {
    ShadowMotion *motion = static_cast<ShadowMotion *>(data->argument);
    if (motion->field_0x490[3].field_0xCC) {
        Matrix34ToMotionMatrix(data->matrix, &motion->field_0x490[3].field_0x90);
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
    if (motion->field_0x60.Test(1) && motion->m_owner->m_target->HasAimPos()) {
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
                 const Player::Shadow::UnkMotionResources_800B0D3C &resources) {
    new Player::Shadow::ShadowMotion(parent, owner, resources);
}
