/* The DefenseWall gadget (class and behaviour described in DefenseWall.h). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The collision object's and the model attack object's callbacks are boost::function objects built
 * with boost::bind(&SetDefenseWall::OnCollision, this, _1) and
 * boost::bind(&SetDefenseWall::OnDamage, this, _1); their managers, invokers and copy functions
 * come from the boost headers. */
#include "Game/Gadget/Base/DefenseWall.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetBuilderCrashInfoCtrl.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The height above the position at which the wall starts (name inferred). */
static const float s_startOffset = MetersToUnits(8.0f);

namespace DefenseWall {

const char *SetDefenseWall::s_name = "SetDefenseWall";

SetDefenseWall::SetDefenseWall(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_DEFENSE_WALL, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CONCRETEDOOR.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&SetDefenseWall::OnDamage, this, _1));
    }

    UpdateModelMatrix();
    SetupColli();
}

SetDefenseWall::~SetDefenseWall() {}

void SetDefenseWall::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    if (m_charCollision) {
        m_charCollision->Update(dt);
    }

    m_recoveryTime -= dt;
    if (m_recoveryTime <= 0.0f) {
        m_recoveryTime = 0.0f;
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAIT;
        break;

    case STATE_WAIT:
        break;

    case STATE_LOWERING:
        m_offset -= m_params.speed * dt;
        if (m_offset <= 0.0f) {
            m_offset = 0.0f;
        }

        m_charInfo->m_position = m_position;
        m_charInfo->m_position.y += m_offset;

        if (m_offset <= 0.0f) {
            m_state = STATE_LOWERED;
            AudioManager::Instance()->Play(SE_Z8071_METALDOOR2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else {
            AudioManager::Instance()->Play(SE_Z8073_MOVINGWALL_LP, &m_charInfo->m_position, this,
                                           SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
        }
        break;

    case STATE_LOWERED:
        break;

    case STATE_BROKEN:
        AudioManager::Instance()->Play(SE_Z8072_METALDOOR3, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        StartCrashEffect();
        Deactivate();
        m_state = STATE_FINISHED;
        break;

    case STATE_FINISHED:
        Finish();
        break;
    }

    UpdateModelMatrix();
}

void SetDefenseWall::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_charCollision) {
        m_charCollision->m_colli->SetPosition(m_colliPosition);
        m_charCollision->m_colli->SetRotation(m_colliRotation);
        m_charCollision->m_colli->SetSize(m_params.width, m_params.height, m_params.depth, -2);
        m_charCollision->DrawDebug();
    }
}

void SetDefenseWall::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));

    m_state = STATE_START;
    m_health = 4.0f;
    m_recoveryTime = 0.0f;
    m_offset = s_startOffset;

    m_charInfo->m_position = m_position;
    m_charInfo->m_position.y += m_offset;

    m_colliPosition = m_position;
    m_colliRotation = m_charInfo->m_rotation;
}

void SetDefenseWall::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
}

void SetDefenseWall::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    if (m_recoveryTime > 0.0f) {
        return;
    }
    if (IsDamageable()) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            m_health -= param.m_damage;
            if (m_health <= 0.0f) {
                if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                    AddScore(attacker, SCORE_RING);
                }
                param.m_result = ATTACK_RESULT_DESTROYED;
                m_state = STATE_BROKEN;
            } else if (param.m_damage > 0.9f) {
                m_model->StartBlink(0.6f);
                m_recoveryTime = 0.2f;
                param.m_result = ATTACK_RESULT_DAMAGED;
            } else {
                param.m_result = ATTACK_RESULT_BLOCKED;
            }
        }
    }
}

void SetDefenseWall::SetupColli() {
    Vector3 sizes(m_params.width, m_params.height, m_params.depth);

    boost::shared_ptr<CharaColliBase> colli = CharaColliManagerSingleton::Instance()->CreateBox(
        m_colliPosition, sizes, m_colliRotation, ROTATE_ORDER_ZXY, 0x40100, CULLING_GROUP_TRIGGER,
        0, g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
    m_charCollision = CreateGadgetCharCollision(colli);

    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&SetDefenseWall::OnCollision, this, _1));
}

void SetDefenseWall::StartCrashEffect() {
    ResourceManager *manager = ResourceManager::Instance();
    GadgetBuilder::GadgetData *gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        manager->GetData(RESOURCE_STAGE_GADGET, "CONCRETEDOOR.BIN"));
    boost::shared_ptr<GadgetBuilder::CrashInfoCtrl> crashInfo =
        GadgetBuilder::CreateCrashInfoCtrl(gadgetData, 0);

    if (crashInfo) {
        const GadgetBuilder::ModelPartInfo *partInfo = crashInfo->GetCrashPart();

        if (partInfo) {
            RpClump *clump = static_cast<RpClump *>(
                manager->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));

            if (clump) {
                EffectCrash3DRParams parameters(m_charInfo, 0);

                parameters.position.x += partInfo->position.x;
                parameters.position.y += partInfo->position.y;
                parameters.position.z += partInfo->position.z;
                parameters.speed = 1.3f;
                parameters.clump = clump;
                parameters.playsEffects = 1;
                parameters.time = 150;
                parameters.groundY = m_charInfo->m_position.y;
                parameters.bounce = 1;
                SetEffectCrash3D_R(&parameters);
            }
        }
    }
}

void SetDefenseWall::OnCollision(ColliDetectArgs &args) {
    if (m_state == STATE_WAIT) {
        m_state = STATE_LOWERING;
    }
}

} // namespace DefenseWall

void DefenseWall::SetDefenseWall::Initialize() {
    RequestResource("CONCRETEDOOR.BIN", REQUEST_BIN);
}

void DefenseWall::SetDefenseWall::Finalize() {}

void DefenseWall::SetDefenseWall::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetDefenseWall(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "width", 0, 0, 0, 40.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "height", 0, 0, 0, 40.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "depth", 0, 0, 0, 40.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "speed", 0, 0, 0, 4.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_defenseWallGadgetTypeInfo = {
    "DEFENSE WALL",
    DefenseWall::SetDefenseWall::Initialize,
    DefenseWall::SetDefenseWall::Finalize,
    DefenseWall::SetDefenseWall::Create,
    0,
    0,
    0x1772,
    1,
    0,
    10,
    s_paramInfo,
};
