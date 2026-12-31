/* BkNinja, the BK_NINJA enemy (class names from RTTI); original filename unknown. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Enemy/BkNinja.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Enemy/EnemyWeapon.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Vehicle/VehicleTask.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Math/Random.h"
#include "Game/Common/TaskManager.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace BkNinja {

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[1] = {
    {NINJABK_ALERTB, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitType0Motions[1] = {
    {NINJABK_ALERTB, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_waitType1Motions[1] = {
    {NINJABK_AMBUSHA, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_waitType2Motions[1] = {
    {NINJABK_AMBUSHB, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_waitType3Motions[1] = {
    {NINJABK_AMBUSHB_MIRROR, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_moveMotions[1] = {
    {NINJABK_RUNA, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_fallMotions[2] = {
    {NINJABK_FALL, -1, -1, 30, MOTION_LOOP_IN_AIR},
    {NINJABK_LANDING, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_attackMotions[3] = {
    {NINJABK_SHOTGUN0PRE, 10, -1, 20, MOTION_ONCE},
    {NINJABK_SHOTGUN0PRE, 10, -1, 30, MOTION_ONCE},
    {NINJABK_SHOTGUN0, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_damageFrontMotions[4] = {
    {NINJABK_DAMAGE0, -1, 14, 0, MOTION_ONCE},
    {NINJABK_DAMAGE0, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {NINJABK_DAMAGE0, 15, -1, 0, MOTION_ONCE},
    {NINJABK_RECHALLENGE0, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_damageBackMotions[4] = {
    {NINJABK_DAMAGE1, -1, 14, 0, MOTION_ONCE},
    {NINJABK_DAMAGE1, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {NINJABK_DAMAGE1, 15, -1, 0, MOTION_ONCE},
    {NINJABK_RECHALLENGE1, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_deadFrontMotions[3] = {
    {NINJABK_DAMAGE0, -1, 14, 0, MOTION_ONCE},
    {NINJABK_DAMAGE0, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {NINJABK_DAMAGE0, 15, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_deadBackMotions[3] = {
    {NINJABK_DAMAGE1, -1, 14, 0, MOTION_ONCE},
    {NINJABK_DAMAGE1, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {NINJABK_DAMAGE1, 15, -1, 0, MOTION_ONCE},
};
const MotionSequence s_motionSequences[12] = {
    {s_waitMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitType0Motions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitType1Motions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitType2Motions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitType3Motions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_fallMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_attackMotions, 3, NEXT_SEQUENCE_DEFAULT},
    {s_damageFrontMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_damageBackMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_deadFrontMotions, 3, NEXT_SEQUENCE_DEFAULT},
    {s_deadBackMotions, 3, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 12};

/* The model part and the model resource index (name inferred). */
const EnemyModelPartDesc s_ninjaModelParts[1] = {
    {BkNinjaFile::NINJABK_DFF, -1},
};

/* The values GetWarpWaitMotion returns for wait types 0 to 3 (name inferred). */
const int s_waitTypeMotions[4] = {
    BkNinja::MOTION_WAIT_TYPE0,
    BkNinja::MOTION_WAIT_TYPE1,
    BkNinja::MOTION_WAIT_TYPE2,
    BkNinja::MOTION_WAIT_TYPE3,
};

/* The right hand holds m_weapon. When IsAttackingTarget is true, this callback (name inferred)
 * aims the right upper arm at GetAimPosition(-1.0f) (AI slot 0x1C). It clamps the angles to
 * 30 degrees about x and 10 about y and eases towards them by 0.2 times the time scale.
 * The AI aims at the nearest player, offset 30 or 50 units sideways if the ninja is off screen.
 * Without a player or view it returns the ninja's position. The negative radius adds no jitter. */
static void AimNinjaArm(_stMtnCallbackParam *data) {
    /* CreateRender registers this callback with the ninja as its argument. */
    BkNinja *ninja = static_cast<BkNinja *>(data->argument);
    Matrix34 node;
    MotionMatrixToMatrix34(&node, data->matrix);
    Vector3 position(GetTranslation(&node));
    Angle2 angles;
    Matrix34 body = GetRotationMatrix(&ninja->GetRotation(), ROTATE_ORDER_XYZ);
    if (ninja->IsAttackingTarget()) {
        Vector3 target(ninja->m_control->GetAimPosition(-1.0f));
        SetTranslation(&body, position);
        Vector3 local(body.Inverse() * target);
        Vector3 direction(local.Normalized());
        angles = ForwardToAngles(direction);
        float toRadians = g_pi / 180.0f;
        if (angles.x > 30.0f * toRadians) {
            angles.x = 30.0f * toRadians;
        } else if (angles.x < -(30.0f * toRadians)) {
            angles.x = -(30.0f * toRadians);
        }
        if (angles.y > 10.0f * toRadians) {
            angles.y = 10.0f * toRadians;
        } else if (angles.y < -(10.0f * toRadians)) {
            angles.y = -(10.0f * toRadians);
        }
    }
    ninja->m_armAngles.x = LerpAngle(ninja->m_armAngles.x, angles.x, 0.2f * ninja->GetTimeScale());
    ninja->m_armAngles.y = LerpAngle(ninja->m_armAngles.y, angles.y, 0.2f * ninja->GetTimeScale());
    Matrix34 turn;
    turn.SetIdentity();
    turn.RotateY(ninja->m_armAngles.y + ninja->GetRotation().y);
    turn.RotateX(ninja->m_armAngles.x);
    turn *= body.Inverse();
    node = turn * node;
    SetTranslation(&node, position);
    Matrix34ToMotionMatrix(data->matrix, &node);
}

BkNinja::BkNinja() : EnemyWalkerCommon(ENEMY_BK_NINJA), m_weapon(0) {
    m_warpPos = POS_0;
    m_warping = false;
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_disappearing = false;
    m_disappearMatrix.SetIdentity();
    m_disappearRatio = 0.0f;
    m_voiceTimer = RandomRange(8.0f, 12.0f);
    m_armAngles.Clear();
}

BkNinja::~BkNinja() {
    if (!m_enemy->m_set->IsFinishRequested()) {
        DestroyVehicle();
    }
    if (m_weapon) {
        delete m_weapon;
        m_weapon = 0;
    }
}

Vector3 BkNinja::GetWarpPosition(WarpPos pos) const {
    if (pos == POS_0) {
        return Vector3(m_setData.pos0X, m_setData.pos0Y, m_setData.pos0Z);
    }
    return Vector3(m_setData.pos1X, m_setData.pos1Y, m_setData.pos1Z);
}

Vector3 BkNinja::GetWarpPosition() const {
    return GetWarpPosition(m_warpPos);
}

float BkNinja::GetWarpRotationY(WarpPos pos) const {
    if (pos == POS_0) {
        return DegreesToRadians(m_setData.pos0AngY);
    }
    return DegreesToRadians(m_setData.pos1AngY);
}

float BkNinja::GetWarpRotationY() const {
    return GetWarpRotationY(m_warpPos);
}

float BkNinja::GetWarpDisappearTime() {
    if (m_warpPos == POS_0) {
        return m_setData.pos0DisappearTime;
    }
    return m_setData.pos1DisappearTime;
}

void BkNinja::SwitchWarpPos() {
    /* Matching workaround: one variable that each step changes. The original keeps the value in r5
     * from the load to the store; with m_warpPos + 1 or the remainder in one expression, in a
     * local or in the assignment itself, 6 of 8 words differ, and a choice between POS_0 and POS_1
     * has five instructions. Revisit if a plain form gives this register. */
    int next = m_warpPos;
    next++;
    next %= 2;
    m_warpPos = static_cast<WarpPos>(next);
}

bool BkNinja::IsInAir() {
    if (m_warping) {
        return false;
    }
    return EnemyStatusCommon::IsInAir();
}

float BkNinja::GetGravity() const {
    if (m_warping) {
        return 0.0f;
    }
    return EnemyParamCommon::GetGravity();
}

bool BkNinja::WasInAir() {
    if (m_warping) {
        return false;
    }
    return EnemyStatusCommon::WasInAir();
}

void BkNinja::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

/* The filter of FindPositionAround: accepts what has flag 1 or 0x40 (name inferred). */
static bool IsGround(const CollisionFilterRecord *record) {
    return (record->flags & 0x41) != 0;
}

Vector3 BkNinja::FindPositionAround(const Vector3 &center, float radius) {
    //! @bug This is set only once. From the second round on, the previous round's point, which is
    //! already a world position, is turned about the world's origin and moved by center again.
    Vector3 point(0.0f, 0.0f, -radius);
    for (int i = 0; i < 10; i++) {
        point = RotateY(point, RandomRange(0.0f, 2.0f * g_pi));
        point += center;
        if (!m_boundary.IsInMoveRange(point)) {
            point -= GetHomePosition();
            point.y = 0.0f;
            point.Normalize();
            point.Scale(0.95f * GetMoveRange());
            point.x += GetHomePosition().x;
            point.z += GetHomePosition().z;
            point.y = center.y;
        }
        Line segment(point + Vector3(0.0f, MetersToUnits(10.0f), 0.0f),
                     point + Vector3(0.0f, MetersToUnits(-100.0f), 0.0f));
        CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
            &segment, COLLISION_QUERY_LAND, CULLING_GROUP_BOSS, IsGround, 0);
        if (hits) {
            /* An empty list begins with its end marker, which has no detail. */
            CollisionResult *result = hits->Begin();
            if (result && result->GetDetail() != 0) {
                point.y = result->GetDetail()->GetPoint().y;
                delete hits;
                return point;
            }
            delete hits;
        }
    }
    return GetHomePosition();
}

void BkNinja::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    if (m_setData.appearType != APPEAR_STAND) {
        GetPosition().x += m_setData.pos0X;
        GetPosition().y += m_setData.pos0Y;
        GetPosition().z += m_setData.pos0Z;
        m_setData.pos0X += GetHomePosition().x;
        m_setData.pos0Y += GetHomePosition().y;
        m_setData.pos0Z += GetHomePosition().z;
        m_setData.pos1X += GetHomePosition().x;
        m_setData.pos1Y += GetHomePosition().y;
        m_setData.pos1Z += GetHomePosition().z;
    }
}

void BkNinja::CheckAppearance() {
    if (m_setData.appearType == APPEAR_OFFSET && !IsInBoundary(m_control->GetTargetPosition())) {
        SetHidden(true);
        SetAppeared(false);
        if (m_weapon) {
            m_weapon->Hide();
        }
    } else {
        SetHidden(false);
        SetAppeared(true);
        if (m_weapon) {
            m_weapon->Show();
        }
    }
}

void BkNinja::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, BkNinjaFile::NINJABK_BON);
    u32 motionId = resources->GetMotionId(key, BkNinjaFile::BKNINJA_MTP);
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_ninjaModelParts, 1), boneId, motionId);
    _stMtnPlayWork *motion = m_render->GetPlayWork();
    if (motion) {
        stMtnSetNodeCallback(motion, BkNinjaNode::RIGHT_UPPER_ARM, AimNinjaArm, this);
    }
}

void BkNinja::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    if (m_weapon) {
        delete m_weapon;
        m_weapon = 0;
    }
    m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(GetCharInfo()), Weapon::Kind::Reflector);
    if (m_vehicle.expired() && m_setData.appearType == APPEAR_AIR_SAUCER &&
        Vehicle::IsAvailable(Vehicle::Kind::AirSaucer)) {
        Vehicle::VehicleTask *task = Vehicle::CreateVehicle(Vehicle::Kind::AirSaucer);
        if (task) {
            task->SetRemovalRange(m_set->GetSetAdapter()->GetRangeWithMargin());
            task->SetTransform(&GetPosition(), &GetRotation());
            m_vehicle = task->GetVehicle();
            boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
            if (vehicle) {
                vehicle->SetDriver(boost::weak_ptr<CharInfo>(GetCharInfo()));
            }
        }
    }
}

/* Moves current towards target by step without passing it.
 * Matching workaround: the function and its name are inferred; no release has a copy. UpdateDisplay
 * contains this clamp twice. The North American Xbox release computes the step once in front of the
 * branches (0x139A64), so the source has one expression for it. This compiler divides in each
 * branch (USA (GUPE8P) 0x802ACC20 and 0x802ACC40), as it does for the argument of an expanded
 * function and not for a local in front of the branches. BkChaos::StretchChaosArm (0x802B1004)
 * and PierrotBall::UpdateRadius (0x8028B14C) contain the same clamp. Revisit if a copy or the
 * original's name is found. */
static inline float Approach(float current, float target, float step) {
    float next;
    if (target > current) {
        next = current + step;
        if (next > target) {
            next = target;
        }
    } else if (target < current) {
        next = current - step;
        if (next < target) {
            next = target;
        }
    } else {
        next = target;
    }
    return next;
}

const Matrix34 *BkNinja::GetExtraTransform() {
    if (m_disappearRatio <= 0.0f) {
        return 0;
    }
    return &m_disappearMatrix;
}

void BkNinja::UpdateDisplay(float dt) {
    if (m_disappearing) {
        m_disappearRatio = Approach(m_disappearRatio, 1.0f, dt / 0.1f);
        if (m_disappearRatio >= 1.0f && !IsHidden()) {
            SetHidden(true);
            if (m_weapon) {
                m_weapon->Hide();
            }
            if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock()) {
                vehicle->Hide();
            }
        }
    } else {
        m_disappearRatio = Approach(m_disappearRatio, 0.0f, dt / 0.1f);
    }
    if (m_disappearRatio < 1.0f) {
        Matrix34 *frame = GetNodeMatrix(GetCenterNodeId());
        Vector3 position(GetTranslation(frame));
        m_disappearMatrix = Matrix34::Translation(position);
        m_disappearMatrix.Scale(1.5f * m_disappearRatio + 1.0f, 1.0f - powf(m_disappearRatio, 0.4f),
                                1.5f * m_disappearRatio + 1.0f);
        m_disappearMatrix.Translate(-position);
    }
    EnemyWalkerCommon::UpdateDisplay(dt);
    if (IsDamaged() && !WasDamaged()) {
        PlayVoice(SE_EN107_NJVOICE3);
    }
    if (IsInBoundary(m_control->GetTargetPosition())) {
        float timer = m_voiceTimer - dt;
        m_voiceTimer = timer;
        if (timer < 0.0f) {
            m_voiceTimer = RandomRange(8.0f, 12.0f);
            PlayVoice(SE_EN105_NJVOICE1);
        }
    }
    if (m_weapon) {
        Matrix34 *matrix = GetMotion()->GetNodeMatrix(BkNinjaNode::RIGHT_HAND);
        m_weapon->SetInvertedMountPose(matrix);
        m_weapon->SetAlpha((1.0f - m_disappearRatio) * GetAlpha());
        m_weapon->Update(dt);
    }
}

// The saucer placement skips the half-HP reaction. A lethal hit still requests knockback.
float BkNinja::GetKnockbackThreshold() {
    if (m_setData.appearType == APPEAR_AIR_SAUCER) {
        return -1.0f;
    }
    return EnemyStatusCommon::GetKnockbackThreshold();
}

void BkNinja::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon && event.eventId == MOTION_EVENT_ATTRIBUTE &&
        static_cast<const EnemyMotionAttribute *>(event.payload)->kind ==
            EnemyMotionAttribute::ATTACK) {
        weapon->m_aimAtPlayer = false;
        weapon->Shoot();
    }
}

bool BkNinja::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::BK_FOOTSTEP:
        PlaySound(SE_EN017_BKFOOTSTEP);
        PlayFootstepEffect();
        break;
    case EnemyDisplayEvent::BK_NINJA_LANDING:
        PlaySound(SE_EN101_NJLANDING);
        break;
    }
    return true;
}

float BkNinja::GetMaxHp() const {
    return 16.0f;
}

int BkNinja::GetWaitMotion() const {
    return MOTION_WAIT;
}

int BkNinja::GetMoveMotion() {
    if (m_vehicle.expired()) {
        return MOTION_MOVE;
    }
    return MOTION_WAIT;
}

int BkNinja::GetFallMotion() {
    return MOTION_FALL;
}

int BkNinja::GetCautionMotion() const {
    return GetWaitMotion();
}

int BkNinja::GetAttackMotion() {
    return MOTION_ATTACK;
}

int BkNinja::GetDamageMotion() const {
    return GetDamageDirection() == DAMAGE_FRONT ? MOTION_DAMAGE_FRONT : MOTION_DAMAGE_BACK;
}

int BkNinja::GetDeadMotion() const {
    return GetDamageDirection() == DAMAGE_FRONT ? MOTION_DEAD_FRONT : MOTION_DEAD_BACK;
}

int BkNinja::GetWarpWaitMotion() {
    int waitType;
    if (m_warpPos == POS_0) {
        waitType = m_setData.pos0WaitType;
    } else {
        waitType = m_setData.pos1WaitType;
    }
    return s_waitTypeMotions[waitType];
}

void BkNinja::OnDamage(AttackCallbackParam *param) {
    EnemyStatusCommon::OnDamage(param);
}

void BkNinja::PlayAppearEffect() {
    const Matrix34 *matrix = GetNodeMatrix(GetCenterNodeId());
    if (matrix) {
        Matrix34 raised;
        if (!m_vehicle.expired()) {
            raised = Matrix34::Translation(Vector3(0.0f, 7.02f, 0.0f));
            raised *= *matrix;
            matrix = &raised;
        }
        LaunchEnemyEffectAtMatrix(matrix, COMMON_EFFECT_BKWARP);
    }
    PlaySound(SE_EN103_NJWARP);
}

ScoreId BkNinja::GetScoreId() {
    return SCORE_BK_NINJA;
}

void BkNinja::DestroyVehicle() {
    if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock()) {
        vehicle->Finish();
        m_vehicle.reset();
    }
}

void BkNinja::LeaveVehicle() {
    if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock()) {
        vehicle->StopDriving();
        vehicle->ReleaseDriver(boost::weak_ptr<CharInfo>(GetCharInfo()));
        m_vehicle.reset();
        GetRotation().x = 0.0f;
        GetRotation().z = 0.0f;
    }
}

void BkNinja::OnDeath() {
    EnemyStatusCommon::OnDeath();
    PlayVoice(SE_EN108_NJVOICE4);
    if (m_weapon) {
        float yaw = GetRotation().y;
        if (GetDamageDirection() == DAMAGE_BACK) {
            yaw = -yaw;
        }
        Vector3 velocity = RotateY(Vector3(0.0f, 20.0f, 10.0f), yaw);
        m_weapon->Drop(velocity);
        delete m_weapon;
        m_weapon = 0;
    }
}

void BkNinja::OnKnockback() {
    if (!m_vehicle.expired()) {
        LeaveVehicle();
    }
}

void BkNinja::UpdateMovement(float deltaTime) {
    if (!m_vehicle.expired()) {
        if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock()) {
            Vector3 position;
            Angle3 rotation;
            vehicle->GetTransform(&position, &rotation);
            GetPosition().y = position.y;
            vehicle->SetTransform(&GetPosition(), &GetRotation());
            vehicle->GetSeatTransform(&GetPosition(), &GetRotation());
            return;
        }
    }
    EnemyMoveCommon::UpdateMovement(deltaTime);
}

void BkNinja::StartAppear() {
    m_disappearing = false;
    SetHidden(false);
    SetAlpha(1.0f);
    SetCollisionEnabled(true);
    SetTargetsEnabled(true);
    if (m_weapon) {
        m_weapon->Show();
    }
    if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock()) {
        vehicle->Show();
    }
    PlaySound(SE_EN099_NJAPPEAR);
}

void BkNinja::StartDisappear() {
    m_disappearing = true;
    SetCollisionEnabled(false);
    SetTargetsEnabled(false);
    PlaySound(SE_EN104_NJDISAPPEAR);
}

bool BkNinja::IsAttackingTarget() {
    if (GetCurrentMotion() == GetAttackMotion() && IsInBoundary(m_control->GetTargetPosition())) {
        return true;
    }
    return false;
}

BkNinjaTask::BkNinjaTask(Task *parent, SetAdapter *owner)
    : EnemyTemplate<BkNinja, BkNinjaAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

BkNinjaTask::~BkNinjaTask() {}

/* Label callback of AppearType, WaitInterval and the Pos0/Pos1 entries: always an empty string
 * (name inferred). */
const char *GetBkNinjaParamLabel(GadgetParamCursor *cursor) {
    return "";
}

void BkNinjaTask::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_NINJA, new ResourceOneFile("enemy/BkNinjaData.one", false));
}

void BkNinjaTask::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_NINJA);
}

void BkNinjaTask::Create(SetAdapter *owner) {
    new BkNinjaTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

const char *BkNinjaTask::s_name = "BkNinja";

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINT32, "ShootCount", 1, 1, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "AttackInterval", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "WaitInterval", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINGLE, "Pos0_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINGLE, "Pos0_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINGLE, "Pos0_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINGLE, "Pos0_AngY", 0, 0, 0, 0.0f, -180.0f, 180.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINT32, "Pos0_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINGLE, "Pos0_DisappearTime", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINGLE, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINGLE, "Pos1_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINGLE, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINGLE, "Pos1_AngY", 0, 0, 0, 0.0f, -180.0f, 180.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINT32, "Pos1_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetBkNinjaParamLabel, 0},
    {PARAM_SINGLE, "Pos1_DisappearTime", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetBkNinjaParamLabel, 0},
    {PARAM_END},
};

/* Descriptor for the "BK_NINJA" gadget type (name inferred). */
GadgetTypeInfo g_bkNinjaGadgetTypeInfo = {
    "BK_NINJA",
    BkNinjaTask::Initialize,
    BkNinjaTask::Finalize,
    BkNinjaTask::Create,
    0,
    0,
    0x93,
    2,
    0,
    5,
    s_paramInfo,
};

} // namespace BkNinja
