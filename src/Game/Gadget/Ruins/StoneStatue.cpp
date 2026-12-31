/* StoneStatue (class name from RTTI; the gadget's descriptor is "STONE_STATUE"): a stone statue
 * that breaks when attacks have used up its health and, when it is active, turns to the nearest
 * character once one has come into its range (behaviour inferred). StoneStatueSetState (class
 * name from RTTI) is the state that the owner remembers between creations. File name inferred
 * from the class. Method names marked "(name inferred)" in the header are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/Ruins/StoneStatue.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Gadget/Common/SetWeapon.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cmath>

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* How far below the statue's position (m_charInfo) the range cylinder starts (name inferred from
 * its uses). */
static const float s_rangeDepth = MetersToUnits(5.0f);

/* The file of the break effect, by the parameter MIRROR (both entries name the same file). */
static const char *s_breakFiles[] = {"CN0000STONESTATUEBRK.DFF", "CN0000STONESTATUEBRK.DFF"};

const char *StoneStatue::s_name = "StoneStatue";

void StoneStatue::Initialize() {
    RequestResource("STONESTATUE.BIN", REQUEST_BIN);
}

void StoneStatue::Finalize() {}

void StoneStatue::Create(SetAdapter *owner) {
    new StoneStatue(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

StoneStatue::StoneStatue(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_tracking(false) {
    m_name = s_name;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_STONE_STATUE, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;

    if (owner->m_adapterState == 0) {
        owner->SetState(new StoneStatueSetState);
    }

    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "STONESTATUE.BIN");
    m_model->CreateModel(m_params.mirror, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    {
        boost::weak_ptr<CharaColliBase> colli(m_model->GetCollision(0));

        m_attack = CharaColliManagerSingleton::Instance()->CreateAttack(colli.lock());

        boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());

        if (attack) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback =
                AttackCallback(boost::bind(&StoneStatue::OnDamage, this, _1));
        }
    }

    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::Homing | Target::Status::LookAt);
    m_target->SetFlags(Target::Status::Enabled);
    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();

    WeakGadgetParticleCtrl weakParticleCtrl;
    weakParticleCtrl.ptr = m_particleCtrl;
    m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    m_particleCtrl->PlayRefExternal(-1);
}

StoneStatue::~StoneStatue() {
    m_sound.Stop();
}

/* Whether two angles are equal within the zero tolerance of IsZero (name inferred). */
static bool IsSameAngle(float a, float b) {
    return IsZero(a - b);
}

void StoneStatue::UpdateBody(float dt) {
    if (m_params.active != 0) {
        if (!m_tracking && IsCharacterInRange()) {
            AudioManager::Instance()->Play(SE_Z3054_STATUERANGEIN, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_tracking = true;
        }

        if (m_tracking) {
            Angle3 previousRotation = m_charInfo->m_rotation;

            TurnToCharacter(dt);

            if (IsSameAngle(previousRotation.y, m_charInfo->m_rotation.y)) {
                m_sound.Stop();
            } else if (!m_sound.m_owner) {
                m_sound = PlayLoopAt(SE_Z3055_STATUETURNING, &m_charInfo->m_position, this);
            }
        }
    }

    UpdateModelMatrix();
    m_model->Update(dt);

    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
}

void StoneStatue::ResetFromOwner(SetAdapter *owner) {
    StoneStatueParams previous = m_params;

    ReadOwner(owner);

    if (m_params.mirror != previous.mirror) {
        m_model->ChangeModel(m_params.mirror, 0);
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
    DrawRange();
}

void StoneStatue::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));

    m_params.rangeRadius = MetersToUnits(m_params.rangeRadius);
    m_params.rangeHeight = MetersToUnits(m_params.rangeHeight);
    m_tracking = false;

    dynamic_cast<StoneStatueSetState *>(m_owner->m_adapterState)->Reset();
}

void StoneStatue::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }

    if (m_target) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

bool StoneStatue::IsCharacterInRange() {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

    if (!character) {
        return false;
    }

    Vector3 statuePosition = m_charInfo->m_position;
    Vector3 characterPosition = character->m_position;
    statuePosition.y = 0.0f;
    characterPosition.y = 0.0f;
    Vector3 offset = characterPosition - statuePosition;

    if (offset.Length() > m_params.rangeRadius) {
        return false;
    }

    float height = character->m_position.y - (m_charInfo->m_position.y - s_rangeDepth);

    if (height < 0.0f || height > m_params.rangeHeight) {
        return false;
    }

    return true;
}

void StoneStatue::TurnToCharacter(float dt) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

    if (character) {
        Vector3 statuePosition = m_charInfo->m_position;
        Vector3 characterPosition = character->m_position;
        statuePosition.y = 0.0f;
        characterPosition.y = 0.0f;
        Vector3 facing = characterPosition - statuePosition;
        Vector3 forward(0.0f, 0.0f, 1.0f);
        forward = RotateY(forward, m_charInfo->m_rotation.y);
        facing.Normalize();
        Vector3 axis = Cross(facing, forward);

        float angle = AngleBetween(&facing, &forward);
        float maxTurn = dt * DegreesToRadians(40.0f);

        if (std::fabs(angle) < DegreesToRadians(5.0f)) {
            return;
        }

        /* This adds angle whichever side the character is on, as the original does: angle is an
         * arc cosine and never negative, so this last step turns the wrong way when axis.y > 0. */
        if (std::fabs(angle) < maxTurn) {
            m_charInfo->m_rotation.y += angle;
        } else if (axis.y > 0.0f) {
            m_charInfo->m_rotation.y -= maxTurn;
        } else {
            m_charInfo->m_rotation.y += maxTurn;
        }
    }
}

void StoneStatue::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    StoneStatueSetState *state = dynamic_cast<StoneStatueSetState *>(m_owner->m_adapterState);

    state->m_health -= param.m_damage;

    if (state->m_health < 0.0001f) {
        if (IsAlive()) {
            {
                boost::shared_ptr<CharInfo> attacker(GetAttacker(param));

                if (attacker) {
                    AddScore(attacker, SCORE_CANYON_STONE_STATUE);
                }
            }

            Break();
        }

        param.m_result = ATTACK_RESULT_DESTROYED;
    } else {
        param.m_result = ATTACK_RESULT_DAMAGED;
    }
}

void StoneStatue::Break() {
    AudioManager::Instance()->Play(SE_Z3053_STATUECRASH, &m_charInfo->m_position, 0,
                                   SE_OPTION_POSITION);

    {
        EffectCrash3DRParams breakEffect(m_charInfo, 0);

        breakEffect.clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_STAGE_GADGET, s_breakFiles[m_params.mirror]));
        breakEffect.groundY = m_charInfo->m_position.y;
        breakEffect.speed = 1.0f;
        breakEffect.bounce = 0;
        breakEffect.playsEffects = 1;
        SetEffectCrash3D_R(&breakEffect);
    }

    if (m_params.active != 0) {
        SetWeapon::WeaponTask::CreateOnGround(Weapon::Kind::BlackSword, &m_charInfo->m_position,
                                              &m_charInfo->m_rotation);
    }

    m_owner->Deactivate();
    Finish();
}

void StoneStatue::DrawRange() {
    Vector3 center = m_charInfo->m_position;
    center.y -= s_rangeDepth;

    float halfHeight = 0.5f * m_params.rangeHeight;

    center.y += halfHeight;

    Angle3 rotation(0.5f * g_pi, 0.0f, 0.0f);

    DrawDebugCylinder(center, halfHeight, m_params.rangeRadius, rotation, ROTATE_ORDER_XYZ);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "ACTIVE 0:off 1:On", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_UINT32, "MIRROR 0:off 1:On", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "RANGE_RADIUS m", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "RANGE_HEIGHT m", 0, 0, 0, 6.5f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_stoneStatueGadgetTypeInfo = {
    "STONE_STATUE",
    StoneStatue::Initialize,
    StoneStatue::Finalize,
    StoneStatue::Create,
    0,
    0,
    0x838,
    1,
    0,
    10,
    s_paramInfo,
};
