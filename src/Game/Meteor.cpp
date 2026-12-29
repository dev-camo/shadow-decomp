/* Meteor (class name from RTTI; the gadget's descriptor is "METEOR_L"): a meteor that waits until a
 * character comes within its range, then flies along its direction while turning, shifts its
 * model colour in the last second of its lifetime and breaks up into MeteorsTask fragments at up
 * to three model parts, with an effect and a sound, when the lifetime runs out or attacks have used
 * up its health (behaviour inferred). File name inferred from the class. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included for the RTTI data that
 * their never-called stand-in functions emit (see TNumEdit.h); this file uses neither class.
 * TNumEdit.h comes first, in the order their names appear in the unit's .rodata (alphabetical order
 * would reverse them). Revisit when the original inline functions behind that data are found. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetCollision.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/Meteor.h"
#include "Game/Meteors.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/MaterialState.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/NearZero.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The ids of the model parts at which the meteor breaks into fragments (name inferred). */
static const s32 s_partIds[3] = {1, 2, 3};

/* The model colour at the start and at the end of the last second of the lifetime (names
 * inferred). The first byte is 0xFF in both and the update interpolates the other three, which
 * suggests alpha, red, green and blue (inferred). */
static ColorARGB s_startColor(0xFF, 0x4B, 0x1B, 0x1B);
static ColorARGB s_endColor(0xFF, 0xFF, 0x73, 0x00);

/* The fragments' move speed (name and meaning inferred from Meteors' use of the setting). */
static const float s_fragmentMoveSpeed = MetersToUnits(10.0f);

const char *Meteor::s_name = "Meteor";

Meteor::Meteor(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_state(STATE_WAITING) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_METEOR, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
    m_target =
        Target::Create(Target::Status::Weapon | Target::Status::LookAt | Target::Status::GroupNone);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "METEOR.BIN");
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

    boost::shared_ptr<CharaColliAttack> attack(m_model->CreateAttack(0).lock());
    if (attack.get() != 0) {
        attack->SetDamageCallback(ATTACK_LEVEL_1,
                                  AttackCallback(boost::bind(&Meteor::OnDamage, this, _1)));
        attack->SetAttack(ATTACK_LEVEL_4, 5.0f, ATTACK_KIND_BODY,
                          AttackCallback(boost::bind(&Meteor::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&Meteor::OnHitAfter, this, _1)));
    }
}

Meteor::~Meteor() {}

void Meteor::Initialize() {
    RequestResource("METEOR.BIN", REQUEST_BIN);
    RequestResource("METEORS.BIN", REQUEST_BIN);
}

void Meteor::Finalize() {}

void Meteor::Create(SetAdapter *owner) {
    new Meteor(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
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

GadgetTypeInfo g_meteorGadgetTypeInfo = {
    "METEOR_L", Meteor::Initialize, Meteor::Finalize, Meteor::Create, 0, 0, 0x138A, 1, 0,
    10,         s_paramInfo,
};

void Meteor::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_WAITING: {
        boost::shared_ptr<CharInfo> nearest(
            PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock());
        if (nearest.get() != 0) {
            Vector3 offset = nearest->m_position - m_charInfo->m_position;
            if (offset.Length() < m_params.range) {
                m_state = STATE_MOVING;
            }
        }
        break;
    }
    case STATE_MOVING: {
        m_charInfo->m_velocity = m_direction * (m_params.moveSpeed * dt);
        m_charInfo->m_position += m_charInfo->m_velocity;

        m_timer -= dt;
        if (m_timer < 0.0f) {
            m_state = STATE_BREAKING;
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
    case STATE_BREAKING: {
        m_model->DisableCollisionSetting(0);
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Stop();
            m_particleCtrl.reset();
        }
        m_model->Hide();
        AudioManager::Instance()->Play(SE_Z7047_METEORITEXPL, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);

        for (u32 i = 0; i < 3; i++) {
            Matrix34 matrix;

            if (GadgetUtility::GetPartFrameMatrix(&matrix, m_model, 0, s_partIds[i])) {
                Vector3 position(GetTranslation(&matrix));
                Vector3 direction(position - m_charInfo->m_position);

                direction.Normalize();

                Angle3 angles;
                GetRotZXY(&angles, &matrix);

                Angle3 rotateSpeed(m_params.rotateSpeedX, m_params.rotateSpeedY,
                                   m_params.rotateSpeedZ);
                MeteorsParams params(0.0f, s_fragmentMoveSpeed, direction, rotateSpeed, 3.0f);
                new MeteorsTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), position,
                                angles, params, Meteors::STATE_MOVING);
            }
        }

        EffectCrash3DRParams parameters(m_charInfo, 0);
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(1);
        parameters.clump = static_cast<RpClump *>(
            ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
        parameters.groundY = m_charInfo->m_position.y;
        parameters.speed = 1.0f;
        parameters.bounce = 0;
        parameters.playsEffects = 1;
        SetEffectCrash3D_R(&parameters);

        m_owner->DeactivateUntilOutOfRange();
        Finish();
        return;
    }
    }

    m_charInfo->m_rotation.x += m_params.rotateSpeedX * dt;
    m_charInfo->m_rotation.y += m_params.rotateSpeedY * dt;
    m_charInfo->m_rotation.z += m_params.rotateSpeedZ * dt;
    UpdateModelMatrix();
    m_model->Update(dt);
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }
}

void Meteor::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();

    /* Draws the range around the meteor and a line along its path, at least 100 long. */
    DrawDebugSphere(m_charInfo->m_position, m_params.range, g_defaultDebugColor);

    float length = m_params.lifetime * m_params.moveSpeed;
    if (length < 100.0f) {
        length = 100.0f;
    }

    Vector3 path = m_direction * length;
    Line segment(m_charInfo->m_position, m_charInfo->m_position + path);

    DrawDebugLine(segment, 10.0f, ColorARGB(0xFF, 0xFF, 0xFF, 0));
}

void Meteor::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));

    m_params.range = MetersToUnits(m_params.range);
    m_params.moveSpeed = MetersToUnits(m_params.moveSpeed);
    m_params.directionX = DegreesToRadians(m_params.directionX);
    m_params.directionY = DegreesToRadians(m_params.directionY);
    m_params.rotateSpeedX = DegreesToRadians(m_params.rotateSpeedX);
    m_params.rotateSpeedZ = DegreesToRadians(m_params.rotateSpeedZ);
    m_params.rotateSpeedY = DegreesToRadians(m_params.rotateSpeedY);
    m_timer = m_params.lifetime;

    /* The direction: the z axis turned about the x axis, then about the y axis. */
    Vector3 forward(0.0f, 0.0f, 1.0f);

    m_direction = forward;
    m_direction = RotateX(m_direction, m_params.directionX);
    m_direction = RotateY(m_direction, m_params.directionY);

    m_state = STATE_WAITING;
    m_health = 1.0f;
}

void Meteor::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
    m_target->SetPosition(m_charInfo->m_position);
}

void Meteor::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_direction;
    param.m_speed = m_params.moveSpeed;
    param.m_damage = 5.0f;
}

void Meteor::OnHitAfter(AttackCallbackParam &param) {}

void Meteor::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;
    if (m_state != STATE_BREAKING) {
        m_health -= param.m_damage;
        if (m_health < 0.0f || IsNearZero(m_health)) {
            param.m_result = ATTACK_RESULT_DESTROYED;

            boost::shared_ptr<CharInfo> attacker = GetAttacker(param);
            if (attacker.get() != 0) {
                AddScore(attacker, SCORE_ARK_METEOR);
            }
            m_state = STATE_BREAKING;
        }
    }
}

/* True when info has category CATEGORY_PLAYER and id ID_PLAYER, ID_INTERNAL_OPTION or
 * ID_EXTERNAL_OPTION (name and behaviour inferred; requires non-null info). Meteor does not call
 * it; other files do. It lies between the end of ElecPillar.cpp's code and Meteor's own functions
 * and has no data of its own, so it is placed here as the last definition of this file (the
 * original file boundary at this function is not certain). */
bool IsPlayerOrOption(const boost::shared_ptr<CharInfo> &info) {
    if (info->GetCategory() == CharInfo::CATEGORY_PLAYER &&
        (info->GetId() == CharInfo::ID_PLAYER || info->GetId() == CharInfo::ID_INTERNAL_OPTION ||
         info->GetId() == CharInfo::ID_EXTERNAL_OPTION)) {
        return true;
    }
    return false;
}
