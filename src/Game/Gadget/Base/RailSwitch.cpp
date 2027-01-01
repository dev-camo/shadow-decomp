/* The RAIL SWITCH gadget: RailSwitch::SetRailSwitch (behaviour in RailSwitch.h). File name
 * inferred from the namespace. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The model attack object's callback is a boost::function object built with
 * boost::bind(&SetRailSwitch::OnDamage, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Base/RailSwitch.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CharInfoTable.h"
#include "Game/Math/ColorARGB.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Gadget/RailRoute.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

static const char *s_modelFile = "RAILSWITCH.BIN";

/* The colours of the material "mat": off (index 0) and on (index 1). */
static const ColorARGB s_colors[2] = {
    ColorARGB(0xFF, 0x00, 0x88, 0x62),
    ColorARGB(0xFF, 0x88, 0x01, 0x00),
};

namespace RailSwitch {

const char *SetRailSwitch::s_name = "SetRailSwitch";

SetRailSwitch::SetRailSwitch(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_RAIL_SWITCH, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo), 0);

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&SetRailSwitch::OnDamage, this, _1));
    }

    UpdateModelMatrix();
    m_model->EnableMaterialSetting("mat");
    m_material = m_model->GetMaterialState("mat");

    if (g_escapePlaneRoutes[m_params.route].selectedPath == RailRoute::PATH_SWITCHED) {
        m_model->RequestMotion(0, MOTION_ON);
        m_material->SetColor(s_colors[1]);
        m_flags.Set(FLAG_ON_SOUND);
        m_state = STATE_ON;
    } else {
        m_material->SetColor(s_colors[0]);
        m_flags.Reset(FLAG_ON_SOUND);
        m_state = STATE_OFF;
    }
}

SetRailSwitch::~SetRailSwitch() {}

void SetRailSwitch::UpdateBody(float dt) {
    if (m_flags.Test(FLAG_SOUND_DELAY)) {
        m_soundTime -= dt;
        if (m_soundTime <= 0.0f) {
            AudioManager::Instance()->Play(SE_Z8054_JUNCTION, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_flags.Reset(FLAG_SOUND_DELAY);
        }
    }

    if (m_flags.Test(FLAG_ON_SOUND)) {
        AudioManager::Instance()->Play(SE_Z8055_WARNING_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
    }

    m_hitDelay -= dt;
    if (m_hitDelay < 0.0f) {
        m_hitDelay = 0.0f;
    }

    if (m_model) {
        m_model->Update(dt);
    }

    UpdateModelMatrix();
}

void SetRailSwitch::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
    }
}

void SetRailSwitch::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_OFF;
    m_hitDelay = 0.0f;
}

void SetRailSwitch::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
}

void SetRailSwitch::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    if (m_hitDelay > 0.0f) {
        return;
    }

    if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
        if ((attack->m_kindFlags &
             (ATTACK_KIND_BODY | ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_BULLET | ATTACK_KIND_STICK |
              ATTACK_KIND_LASER | ATTACK_KIND_EXPLOSION)) == 0) {
            return;
        }

        if (param.m_damage < 0.9f) {
            param.m_result = ATTACK_RESULT_BLOCKED;
            m_hitDelay = 1.0f;
            return;
        }

        m_state = m_state == STATE_OFF ? STATE_ON : STATE_OFF;
        if (m_state == STATE_ON) {
            m_model->RequestMotion(0, MOTION_ON);
            m_material->SetColor(s_colors[1]);
            m_flags.Set(FLAG_ON_SOUND);
        } else {
            m_model->RequestMotion(0, MOTION_OFF);
            m_material->SetColor(s_colors[0]);
            m_flags.Reset(FLAG_ON_SOUND);
        }

        GadgetUtility::StartVibrationWithPos(9, &m_charInfo->m_position);
        AudioManager::Instance()->Play(SE_Z8053_JUNCTIONSW, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);

        CharInfoNode *node =
            CharInfoTableSingleton::Instance()->Find(CharInfo::ID_ESCAPE_PLANE_CONTROLLER);
        if (node) {
            if (boost::shared_ptr<CharInfo> charInfo = node->charInfo.lock()) {
                charInfo->ReceiveCommand(new SwitchCommand(m_params.route));
            }
        }

        param.m_result = ATTACK_RESULT_DAMAGED;
        m_soundTime = 0.2f;
        m_flags.Set(FLAG_SOUND_DELAY);
        m_hitDelay = 1.0f;
    }
}

} // namespace RailSwitch

void RailSwitch::SetRailSwitch::Initialize() {
    RequestResource("RAILSWITCH.BIN", REQUEST_BIN);
}

void RailSwitch::SetRailSwitch::Finalize() {}

void RailSwitch::SetRailSwitch::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetRailSwitch(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "route", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_railSwitchGadgetTypeInfo = {
    "RAIL SWITCH",
    RailSwitch::SetRailSwitch::Initialize,
    RailSwitch::SetRailSwitch::Finalize,
    RailSwitch::SetRailSwitch::Create,
    0,
    0,
    0x13ED,
    1,
    0,
    10,
    s_paramInfo,
};
