/* MeteorsHolder and MeteorsTask (class names from RTTI; the gadget's descriptor is "METEOR_S"):
 * the placed meteor and the fragments that Meteor breaks into. Both own a Meteors (class name from
 * the bound callbacks' RTTI strings), which waits until a character comes within its range, then
 * flies along its direction while turning, shifts its model colour in the last second of its
 * lifetime and breaks up with an effect, a CommonBomb and a sound when the lifetime runs out, when
 * attacks have used up its health or when its swept sphere hits an object (behaviour inferred).
 * File name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included for the RTTI data that
 * their never-called stand-in functions emit (see TNumEdit.h); this file uses neither class.
 * TNumEdit.h comes first, in the order their names appear in the unit's .rodata (TNumEdit at
 * 0x804F0768 in USA, then CharaColliBase); alphabetical order would reverse them. Revisit when the
 * original inline functions behind that data are found. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/CommonBomb.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetCollision.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/Meteors.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/MaterialState.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/NearZero.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionManager.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cstring>

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The radius of the sphere that a moving meteor sweeps along its velocity (name inferred). */
static const float s_sweepRadius = MetersToUnits(2.5f);

/* The model colour at the start and at the end of the last second of the lifetime (names
 * inferred), the same values as Meteor's. */
static ColorARGB s_startColor(0xFF, 0x4B, 0x1B, 0x1B);
static ColorARGB s_endColor(0xFF, 0xFF, 0x73, 0x00);

/* The flags of the objects that do not break the meteor up: the sweep's filter rejects what has any
 * of them, and the collision callback skips the objects whose flags word at 0x1C has any of them
 * (name inferred). */
static const u32 s_ignoredFlags = 0x40018;

/* The filter of the sweep in Meteors::Update (name inferred): rejects the meteor's own collision
 * object, which is the context, and what has any of s_ignoredFlags. */
static bool IsMeteorObstacle(const CollisionFilterRecord *record) {
    if (record->target != 0 &&
        record->target == reinterpret_cast<CharaColliBase *>(record->context)) {
        return false;
    }
    if (record->flags & s_ignoredFlags) {
        return false;
    }
    return true;
}

MeteorsParams::MeteorsParams(const MeteorParams &params) {
    m_range = MetersToUnits(params.range);
    m_moveSpeed = MetersToUnits(params.moveSpeed);
    m_rotateSpeed.x = DegreesToRadians(params.rotateSpeedX);
    m_rotateSpeed.z = DegreesToRadians(params.rotateSpeedZ);
    m_rotateSpeed.y = DegreesToRadians(params.rotateSpeedY);

    Vector3 forward(0.0f, 0.0f, 1.0f);

    m_direction = forward;
    m_direction = RotateX(m_direction, DegreesToRadians(params.directionX));
    m_direction = RotateY(m_direction, DegreesToRadians(params.directionY));

    m_lifetime = params.lifetime;
}

MeteorsParams::MeteorsParams(float range, float moveSpeed, const Vector3 &direction,
                             Angle3 rotateSpeed, float lifetime)
    : m_range(range), m_moveSpeed(moveSpeed), m_direction(direction), m_rotateSpeed(rotateSpeed),
      m_lifetime(lifetime) {}

Meteors::Meteors(Task *task, const Vector3 &position, const Angle3 &rotation,
                 const MeteorsParams &params, State state)
    : m_task(task), m_state(state), m_params(params), m_flags(0), m_timer(params.m_lifetime),
      m_health(1.0f) {
    m_flags.Set(FLAG_REQUEST_COLLISION);

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_METEORS, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_position = position;
    m_charInfo->m_rotation = rotation;
    m_target =
        Target::Create(Target::Status::Weapon | Target::Status::LookAt | Target::Status::GroupNone);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "METEORS.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableMaterialSetting(0);
    MaterialState *material = m_model->GetMaterialState(0);
    material->SetColor(s_startColor);
    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        m_particleCtrl->PlayRefExternal(-1);
    }

    m_model->EnableCollisionSetting(0, m_charInfo);
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&Meteors::OnCollision, this, _1));

    {
        boost::shared_ptr<CharaColliBase> probe(m_model->GetCollision(0).lock());
        if (probe.get() != 0) {
            probe->SetRangeFlags(0x100100, -1);
        }
    }
    m_model->DisableCollision(0, -1);

    boost::shared_ptr<CharaColliAttack> attack(m_model->CreateAttack(0).lock());
    if (attack.get() != 0) {
        attack->SetDamageCallback(ATTACK_LEVEL_4,
                                  AttackCallback(boost::bind(&Meteors::OnDamage, this, _1)));
        attack->SetAttack(ATTACK_LEVEL_1, 3.0f, ATTACK_KIND_BODY,
                          AttackCallback(boost::bind(&Meteors::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&Meteors::OnHitAfter, this, _1)));
    }
}

Meteors::~Meteors() {}

void Meteors::Update(float dt) {
    switch (m_state) {
    case STATE_WAITING: {
        boost::shared_ptr<CharInfo> nearest(
            PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock());
        if (nearest.get() != 0) {
            Vector3 offset = nearest->m_position - m_charInfo->m_position;
            if (offset.Length() < m_params.m_range) {
                m_state = STATE_MOVING;
            }
        }
        break;
    }
    case STATE_MOVING: {
        m_charInfo->m_velocity = m_params.m_direction * (m_params.m_moveSpeed * dt);
        m_charInfo->m_position += m_charInfo->m_velocity;

        m_timer -= dt;
        if (m_timer < 0.0f) {
            m_flags.Set(FLAG_REQUEST_BROKEN);
        } else if (m_timer < 1.0f) {
            float t = 1.0f - m_timer;
            float red;
            float green;
            float blue;

            red = t * (s_endColor.red - s_startColor.red);
            green = t * (s_endColor.green - s_startColor.green);
            blue = t * (s_endColor.blue - s_startColor.blue);
            red += s_startColor.red;
            red = Clamp(red, 0.0f, 255.0f);
            green += s_startColor.green;
            green = Clamp(green, 0.0f, 255.0f);
            blue += s_startColor.blue;
            blue = Clamp(blue, 0.0f, 255.0f);

            MaterialState *material = m_model->GetMaterialState(0);
            material->SetColor(0xFF, red, green, blue);
        }
        break;
    }
    }

    if (m_state != STATE_BROKEN) {
        if (!m_flags.Test(FLAG_REQUEST_COLLISION)) {
            boost::shared_ptr<CharaColliBase> probe(m_model->GetCollision(0).lock());
            if (probe.get() != 0) {
                Sphere sphere(&m_charInfo->m_position, s_sweepRadius);

                Vector3 motion = m_charInfo->m_velocity;
                boost::shared_ptr<CollisionResultList> hits(
                    CollisionManagerSingleton::Instance()->FindHitsAlongMotion(
                        &sphere, &motion, COLLISION_QUERY_ALL, CULLING_GROUP_EXPLOSION, 0,
                        IsMeteorObstacle, reinterpret_cast<std::intptr_t>(probe.get()), false));
                if (hits.get() != 0) {
                    m_flags.Set(FLAG_REQUEST_BROKEN);
                }
            }
        }

        m_charInfo->m_rotation.x += m_params.m_rotateSpeed.x * dt;
        m_charInfo->m_rotation.y += m_params.m_rotateSpeed.y * dt;
        m_charInfo->m_rotation.z += m_params.m_rotateSpeed.z * dt;
        UpdateModelMatrix();
        m_model->Update(dt);
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Update(dt);
        }
    }

    if (m_flags.Test(FLAG_REQUEST_COLLISION)) {
        m_model->EnableCollision(0, -1);
        m_flags.Reset(FLAG_REQUEST_COLLISION);
    }

    if (m_flags.Test(FLAG_REQUEST_BROKEN)) {
        m_model->DisableCollisionSetting(0);
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Stop();
            m_particleCtrl.reset();
        }
        m_model->Hide();

        EffectCrash3DRParams parameters(m_charInfo, 0);
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(1);
        parameters.clump = static_cast<RpClump *>(
            ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
        parameters.groundY = m_charInfo->m_position.y;
        parameters.speed = 1.0f;
        parameters.bounce = 0;
        parameters.playsEffects = 1;
        SetEffectCrash3D_R(&parameters);

        CreateCommonBomb(&m_charInfo->m_position, 1, 7, 3.0f);
        AudioManager::Instance()->Play(SE_Z7047_METEORITEXPL, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);

        m_task->Finish();
        m_state = STATE_BROKEN;
        m_flags.Reset(FLAG_REQUEST_BROKEN);
    }
}

void Meteors::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();

    /* Draws the range around the meteor and a line along its path, at least 50 long. */
    DrawDebugSphere(m_charInfo->m_position, m_params.m_range, g_defaultDebugColor);

    float length = m_params.m_lifetime * m_params.m_moveSpeed;
    if (length < 50.0f) {
        length = 50.0f;
    }

    Vector3 path = m_params.m_direction * length;
    Line segment(m_charInfo->m_position, m_charInfo->m_position + path);

    DrawDebugLine(segment, 10.0f, ColorARGB(0xFF, 0xFF, 0xFF, 0));
}

void Meteors::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
    m_target->SetPosition(m_charInfo->m_position);
}

void Meteors::OnCollision(ColliDetectArgs &args) {
    if (m_state != STATE_BROKEN && args.m_hits != 0) {
        for (CollisionResultIterator iterator(args.m_hits->Begin()); iterator != args.m_hits->End();
             iterator++) {
            if (((*iterator)->m_range->m_flags & s_ignoredFlags) == 0) {
                m_flags.Set(FLAG_REQUEST_BROKEN);
                return;
            }
        }
    }
}

void Meteors::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_params.m_direction;
    param.m_speed = m_params.m_moveSpeed;
    param.m_damage = 3.0f;
}

void Meteors::OnHitAfter(AttackCallbackParam &param) {
    if (param.m_result == ATTACK_RESULT_DAMAGED) {
        m_flags.Set(FLAG_REQUEST_BROKEN);
    }
}

void Meteors::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;
    if (m_state != STATE_BROKEN) {
        m_health -= param.m_damage;
        if (m_health < 0.0f || IsNearZero(m_health)) {
            param.m_result = ATTACK_RESULT_DESTROYED;

            boost::shared_ptr<CharInfo> attacker = GetAttacker(param);
            if (attacker.get() != 0) {
                AddScore(attacker, SCORE_ARK_METEOR_SMALL);
            }
            m_flags.Set(FLAG_REQUEST_BROKEN);
        }
    }
}

const char *MeteorsTask::s_name = "MeteorsTask";

MeteorsTask::MeteorsTask(Task *parent, const Vector3 &position, const Angle3 &rotation,
                         const MeteorsParams &params, Meteors::State state)
    : Task(parent) {
    m_name = s_name;
    m_meteors = boost::shared_ptr<Meteors>(new Meteors(this, position, rotation, params, state));
}

MeteorsTask::~MeteorsTask() {}

void MeteorsTask::Update(float dt) {
    if (m_meteors.get() != 0) {
        m_meteors->Update(dt);
    }
}

const char *MeteorsHolder::s_name = "MeteorsHolder";

MeteorsHolder::MeteorsHolder(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
}

MeteorsHolder::~MeteorsHolder() {}

void MeteorsHolder::Initialize() {
    RequestResource("METEORS.BIN", REQUEST_BIN);
}

void MeteorsHolder::Finalize() {}

void MeteorsHolder::Create(SetAdapter *owner) {
    MeteorsHolder *holder =
        new MeteorsHolder(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);

    holder->CreateMeteors(owner);
    owner->DeactivateUntilOutOfRange();
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "RANGE m", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MOVE_SPD m/s", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "DIRECTION_X deg", 0, 0, 0, 0.0f, -180.0f, 180.0f, GetParamName, 0},
    {PARAM_SINGLE, "DIRECTION_Y deg", 0, 0, 0, 0.0f, -180.0f, 180.0f, GetParamName, 0},
    {PARAM_SINGLE, "ROT_SPD_X deg/s", 0, 0, 0, 0.0f, -1080.0f, 1080.0f, GetParamName, 0},
    {PARAM_SINGLE, "ROT_SPD_Z deg/s", 0, 0, 0, 0.0f, -1080.0f, 1080.0f, GetParamName, 0},
    {PARAM_SINGLE, "ROT_SPD_Y deg/s", 0, 0, 0, 0.0f, -1080.0f, 1080.0f, GetParamName, 0},
    {PARAM_SINGLE, "LIFETIME s", 0, 0, 0, 5.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_meteorsHolderGadgetTypeInfo = {
    "METEOR_S",
    MeteorsHolder::Initialize,
    MeteorsHolder::Finalize,
    MeteorsHolder::Create,
    0,
    0,
    0x138B,
    1,
    0,
    10,
    s_paramInfo,
};

void MeteorsHolder::UpdateBody(float dt) {
    if (m_meteors.get() != 0) {
        m_meteors->Update(dt);
    }
}

void MeteorsHolder::ResetFromOwner(SetAdapter *owner) {
    MeteorParams previous = m_params;

    owner->GetParams(&m_params, sizeof(m_params));
    if (memcmp(&previous, &m_params, sizeof(m_params)) != 0) {
        CreateMeteors(owner);
    }
    if (m_meteors.get() != 0) {
        m_meteors->ReadOwner(owner);
    }
}

void MeteorsHolder::CreateMeteors(SetAdapter *owner) {
    Vector3 position;
    Angle3 rotation;

    owner->GetPosition(&position);
    owner->GetRotation(&rotation);
    MeteorsParams params(m_params);
    m_meteors = boost::shared_ptr<Meteors>(
        new Meteors(this, position, rotation, params, Meteors::STATE_WAITING));
}
