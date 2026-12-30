/* The BAMine gadget (class described in Game/BAMine.h; the gadget's descriptor is "BA Mine"). File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The command handler and the two attack callbacks are boost::function objects built with
 * boost::bind(&BAMine::Method, this, _1); their managers, invokers and copy functions come from the
 * boost headers. */
/* Matching workaround: TNumEdit.h comes before CharaColliBaseCharInfo.h, in the order their names
 * appear in the unit's .rodata; the headers' stand-in inline functions emit that RTTI data (see
 * TNumEdit.h). Revisit when the original inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharCommand.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/BAMine.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/CommonBomb.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/VacuumBomb.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

static const char *s_modelFile = "BAMINE.BIN";

namespace BAMine {

const char *BAMine::s_name = "BAMine";

BAMine::BAMine(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BA_MINE, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&BAMine::OnCommand, this, _1));
    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, m_charInfo);

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = true;
        attack->m_strength = ATTACK_LEVEL_1;
        attack->m_damage = 1.0f;
        attack->m_hitBeforeCallback = AttackCallback(boost::bind(&BAMine::OnHitBefore, this, _1));
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&BAMine::OnDamage, this, _1));
    }

    m_target = Target::Create(m_charInfo, Target::Status::Vacuum | Target::Status::Weapon);
    UpdateModelMatrix();
}

BAMine::~BAMine() {
    Target::Release(m_target);
}

void BAMine::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_RUN;
        break;

    case STATE_RUN:
        UpdateMove(dt);
        UpdateModelMatrix();
        break;

    case STATE_FINISH:
        Deactivate();
        Finish();
        break;

    case STATE_EXPLODE:
        CreateCommonBomb(&m_charInfo->m_position, 1, 7, 1.0f);
        AudioManager::Instance()->Play(SE_Z9052_EXPLOSION, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        Deactivate();
        Finish();
        break;
    }
}

void BAMine::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    Vector3 start = m_charInfo->m_position;

    Vector3 end(m_params.x, m_params.y, m_params.z);
    end += start;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);
}

void BAMine::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_START;
    m_startPosition = m_charInfo->m_position;

    m_angleSpeed = m_params.second != 0.0f ? 360.0f / m_params.second : 0.0f;
    m_timer = 0.0f;

    if (m_params.second <= 0.0f) {
        m_moveFlags.Set(MOVE_STILL);
    } else {
        m_moveFlags.Reset(MOVE_STILL);
    }
}

void BAMine::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
    if (m_target.get() != 0) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

void BAMine::UpdateMove(float dt) {
    if (!m_moveFlags.Test(MOVE_STILL)) {
        m_timer += dt;

        if (m_timer > m_params.second) {
            m_timer = 0.0f;
            m_moveFlags.Clear();
        } else if (m_timer > 0.5f * m_params.second + 0.5f) {
            if (!m_moveFlags.Test(MOVE_SOUND_HALF)) {
                m_moveFlags.Set(MOVE_SOUND_HALF);
                m_moveFlags.Set(MOVE_PLAY_SOUND);
            }
        } else if (m_timer > 0.5f) {
            if (!m_moveFlags.Test(MOVE_SOUND_START)) {
                m_moveFlags.Set(MOVE_SOUND_START);
                m_moveFlags.Set(MOVE_PLAY_SOUND);
            }
        }

        if (m_moveFlags.Test(MOVE_PLAY_SOUND)) {
            AudioManager::Instance()->Play(SE_Z9051_FLOATING, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_moveFlags.Reset(MOVE_PLAY_SOUND);
        }
    }

    float angle = m_angleSpeed * m_timer;
    Vector3 offset(m_params.x, m_params.y, m_params.z);
    float length = offset.Length();

    offset = offset.Normalized();

    offset *= 0.5f * length - 0.5f * length * std::cos(ToRadians(angle));

    m_charInfo->m_position = m_startPosition + offset;
}

void BAMine::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    if (m_state == STATE_RUN) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags &
                 (ATTACK_KIND_BODY | ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_BULLET |
                  ATTACK_KIND_STICK | ATTACK_KIND_LASER | ATTACK_KIND_EXPLOSION)) == 0) {
                return;
            }

            param.m_result = ATTACK_RESULT_DESTROYED;
            m_state = STATE_EXPLODE;
        }
    }
}

void BAMine::OnHitBefore(AttackCallbackParam &param) {
    if (m_state == STATE_RUN) {
        m_state = STATE_EXPLODE;
    }
}

void BAMine::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_VACUUM:
        if (m_state == STATE_RUN) {
            m_model->DisableAllCollisionSettings();
            CreateVacuumBomb(&command, m_model, 0, &m_charInfo->m_position,
                             &m_charInfo->m_rotation);
            m_model.reset();
            m_state = STATE_FINISH;
        }
        break;
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

} // namespace BAMine

void BAMine::BAMine::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void BAMine::BAMine::Finalize() {}

void BAMine::BAMine::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new BAMine(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "second", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_baMineGadgetTypeInfo = {
    "BA Mine",
    BAMine::BAMine::Initialize,
    BAMine::BAMine::Finalize,
    BAMine::BAMine::Create,
    0,
    0,
    0x17D5,
    1,
    0,
    10,
    s_paramInfo,
};
