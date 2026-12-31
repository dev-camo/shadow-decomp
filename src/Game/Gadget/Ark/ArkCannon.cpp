/* ArkCannon (class name from RTTI; the gadget's descriptor is "ARKCANNON"). File name inferred from
 * the class. Method names marked "(name inferred)" in the header are not original. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Ark/ArkCannon.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Common/LockonTarget.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Math/NearZero.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The break models of the two types. */
static const char *s_breakFiles[ArkCannon::TYPE_COUNT] = {"A10000ARKCANNON_BRK.DFF",
                                                          "A10000ARKCANNONAIR_BRK.DFF"};

/* The number of targets that stand around the cannon (name inferred). */
static const u32 kTargetCount = 2;

/* The ids of the model frames that the four shots are fired from (name inferred). */
static const int s_shotFrames[4] = {2, 4, 5, 3};

const char *ArkCannon::s_name = "ArkCannon";

/* The distance of these targets from the cannon (name inferred). */
static const float s_targetDistance = MetersToUnits(0.75f);

ArkCannon::ArkCannon(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(STATE_WAIT), m_attackFlags(0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ARK_CANNON, CharInfo::CATEGORY_GADGET);
    InitFromOwner(owner);
    m_target =
        Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                       Target::Status::Homing | Target::Status::LookAt | Target::Status::GroupNone);
    m_targets.reserve(kTargetCount);
    for (u32 i = 0; i < kTargetCount; i++) {
        m_targets.push_back(Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                                           Target::Status::Weapon | Target::Status::GroupNone));
    }
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "ARKCANNON.BIN");
    SetupModel();
    UpdateModelMatrix();
}

ArkCannon::~ArkCannon() {}

void ArkCannon::Initialize() {
    RequestResource("ARKCANNON.BIN", REQUEST_BIN);
}

void ArkCannon::Finalize() {}

void ArkCannon::Create(SetAdapter *owner) {
    new ArkCannon(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void ArkCannon::UpdateBody(float dt) {
    if (m_attackFlags.Test(FLAG_DESTROYED)) {
        m_model->DisableCollisionSetting(m_params.type);
        m_model->Hide();
        if (m_params.type == TYPE_GROUND) {
            EffectCrash3DRParams effect(m_charInfo, 0);

            effect.clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
                RESOURCE_STAGE_GADGET, s_breakFiles[m_params.type]));
            effect.groundY = m_charInfo->m_position.y;
            effect.speed = 1.0f;
            effect.bounce = 1;
            effect.playsEffects = 1;
            SetEffectCrash3D_R(&effect);
        } else if (m_params.type == TYPE_AIR) {
            for (u32 i = 0; i <= m_params.type; i++) {
                EffectCrash3DRParams effect(m_charInfo, 0);

                effect.clump = static_cast<RpClump *>(
                    ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, s_breakFiles[i]));
                effect.groundY = m_charInfo->m_position.y;
                effect.speed = 1.0f;
                effect.bounce = 0;
                effect.playsEffects = 1;
                SetEffectCrash3D_R(&effect);
            }
        }
        m_state = STATE_DESTROYED;
        m_attackFlags.Reset(FLAG_DESTROYED);
        m_owner->DeactivateAndKeepState();
        Finish();
        return;
    }

    switch (m_state) {
    case STATE_WAIT:
        if (IsTargetInRange()) {
            SetState(STATE_TURN);
        }
        break;

    case STATE_TURN: {
        boost::shared_ptr<CharInfo> target = m_targetInfo.lock();

        if (target) {
            if (TurnToTarget(dt, target)) {
                SetState(STATE_FIRE);
            }
        } else {
            SetState(STATE_RELOAD);
        }
        break;
    }

    case STATE_FIRE: {
        boost::shared_ptr<CharInfo> target = m_targetInfo.lock();

        if (target) {
            if (m_shotTimer < 0.0f || IsNearZero(m_shotTimer)) {
                Fire(m_shotCount, target);
                m_shotCount++;
                if (m_shotCount >= 4) {
                    SetState(STATE_RELOAD);
                } else {
                    m_shotTimer = 0.5f;
                }
            } else {
                m_shotTimer -= dt;
            }
        } else {
            SetState(STATE_RELOAD);
        }
        break;
    }

    case STATE_RELOAD:
        if (IsTargetInRange()) {
            if (m_reloadTimer < 0.0f || IsNearZero(m_reloadTimer)) {
                SetState(STATE_TURN);
            } else {
                m_reloadTimer -= dt;
            }
        } else {
            SetState(STATE_WAIT);
        }
        break;
    }

    m_model->Update(dt);
}

void ArkCannon::ResetFromOwner(SetAdapter *owner) {
    ArkCannonParams previous = m_params;

    InitFromOwner(owner);

    if (m_params.type != previous.type) {
        m_model->DeleteAllModels();
        m_model->DisableAllCollisionSettings();
        SetupModel();
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
    DrawDebugSphere(m_charInfo->m_position, m_params.range, g_defaultDebugColor);
}

void ArkCannon::InitFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_params.range = MetersToUnits(m_params.range);
    m_health = 16.0f;
    m_reloadTimer = 0.0f;
    m_shotTimer = 0.0f;
    m_shotCount = 0;
}

void ArkCannon::SetupModel() {
    m_model->CreateModel(m_params.type, 0);
    m_model->EnableCollisionSetting(m_params.type, m_charInfo);

    boost::shared_ptr<CharaColliAttack> attack = m_model->CreateAttack(m_params.type).lock();

    if (attack) {
        attack->SetDamageCallback(ATTACK_LEVEL_1,
                                  AttackCallback(boost::bind(&ArkCannon::OnDamage, this, _1)));
    }
}

void ArkCannon::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
    m_target->SetPosition(m_charInfo->m_position);

    /* The targets stand around the cannon at even angles. */
    std::vector<boost::shared_ptr<Target> >::iterator it = m_targets.begin();
    const float step = DegreesToRadians(360.0f) / kTargetCount;

    for (u32 i = 0; it != m_targets.end(); ++i, ++it) {
        Vector3 offset(s_targetDistance, 0.0f, 0.0f);

        offset = RotateZ(offset, step * i);
        offset = matrix * offset;
        (*it)->SetPosition(offset);
    }
}

bool ArkCannon::IsTargetInRange() {
    boost::shared_ptr<CharInfo> nearest =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

    if (nearest) {
        Vector3 distance = nearest->m_position - m_charInfo->m_position;

        if (distance.Length() < m_params.range) {
            return true;
        }
    }

    return false;
}

bool ArkCannon::TurnToTarget(float dt, boost::shared_ptr<CharInfo> target) {
    Vector3 up(0.0f, 1.0f, 0.0f);
    Vector3 forward(0.0f, 0.0f, -1.0f);
    bool facing = false;
    Vector3 direction = target->m_position - m_charInfo->m_position;

    direction.Normalize();

    /* The owner's rotation turns the up direction. */
    Angle3 ownerRotation;
    m_owner->GetRotation(&ownerRotation);
    Matrix34 ownerMatrix = g_identityMatrix;
    ownerMatrix.RotateY(ownerRotation.y);
    ownerMatrix.RotateX(ownerRotation.x);
    ownerMatrix.RotateZ(ownerRotation.z);

    up = ownerMatrix * up;

    /* The cannon's rotation turns the forward direction. */
    Matrix34 matrix = g_identityMatrix;
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);

    forward = matrix * forward;

    /* Both directions are compared in the plane perpendicular to the up direction. */
    SplitVector(0, &forward, forward, up);
    SplitVector(0, &direction, direction, up);
    forward.Normalize();
    direction.Normalize();

    /* Turn by at most 45 degrees a second. */
    float angle = AngleBetween(&forward, &direction);
    if (angle < DegreesToRadians(45.0f * dt)) {
        facing = true;
    }
    angle = Min(angle, DegreesToRadians(45.0f * dt));

    Vector3 axis = Cross(forward, direction);
    axis.Normalize();

    Matrix34 turn = GetAxisAngleMatrix(axis, angle);

    matrix = turn * matrix;
    GetRotZXY(&m_charInfo->m_rotation, &matrix);

    UpdateModelMatrix();
    return facing;
}

void ArkCannon::Fire(u32 index, boost::shared_ptr<CharInfo> target) {
    Matrix34 matrix;

    if (GadgetUtility::GetPartFrameMatrix(&matrix, m_model, 0, s_shotFrames[index])) {
        boost::shared_ptr<Weapon::LockonTarget> lockon(new Weapon::LockonTarget());
        boost::shared_ptr<Player::PlayerBase> character =
            boost::static_pointer_cast<Player::PlayerBase>(target);

        if (character->m_target) {
            lockon->SetTarget(character->m_target->GetTarget());
            lockon->CreateMark();

            Weapon::Bullet::BulletParam params(boost::weak_ptr<CharInfo>(m_charInfo), lockon,
                                               Weapon::Bullet::Side::Enemy, &matrix, &g_zeroVector);
            g_arkCannonBulletDescription.create(params);
        }
    }
}

void ArkCannon::SetState(State state) {
    switch (state) {
    case STATE_TURN:
        m_targetInfo = PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position);
        break;
    case STATE_FIRE:
        m_shotTimer = 0.0f;
        m_shotCount = 0;
        break;
    case STATE_RELOAD:
        m_reloadTimer = 5.0f;
        m_targetInfo.reset();
        break;
    }
    m_state = state;
}

void ArkCannon::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;

    if (m_state != STATE_DESTROYED) {
        m_health -= param.m_damage;
        m_attackFlags.Set(FLAG_DAMAGED);

        if (m_health < 0.0f || IsNearZero(m_health)) {
            param.m_result = ATTACK_RESULT_DESTROYED;

            boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

            if (attacker) {
                AddScore(attacker, SCORE_ARK_CANNON);
            }
            m_attackFlags.Set(FLAG_DESTROYED);
        }
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "0:GRAND 1:AIR", ArkCannon::TYPE_GROUND, ArkCannon::TYPE_GROUND,
     ArkCannon::TYPE_AIR, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "RANGE m", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_arkCannonGadgetTypeInfo = {
    "ARKCANNON", ArkCannon::Initialize, ArkCannon::Finalize, ArkCannon::Create, 0, 0, 0x138E, 1, 0,
    10,          s_paramInfo,
};
