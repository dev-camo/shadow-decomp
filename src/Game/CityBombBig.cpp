/* The CITY_BOMB_BIG gadget (class described in Game/CityBombBig.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The command handler and the damage callback are boost::function objects built with
 * boost::bind(&CityBombBig::Method, this, _1); their managers, invokers and copy functions come
 * from the boost headers. */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included for the RTTI data that
 * their never-called stand-in functions emit (see TNumEdit.h); this file uses neither class.
 * TNumEdit.h comes first, in the order their names appear in the unit's .rodata. Revisit when the
 * original inline functions behind that data are found. */
#include "Game/TNumEdit.h"
#include "Game/CharCommand.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CityBombBig.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/CommonBomb.h"
#include "Game/GadgetCollision.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/MetersToUnits.h"
#include "Game/Mission.h"
#include "Game/GameState.h"
#include "Game/CameraManager.h"
#include "Game/SwitchManager.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/MissionManager.h"
#include "Game/NearZero.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The height of m_missionTarget above the character info's position and the depth beyond which it
 * is not drawn (names inferred from their uses). */
static const float s_objectHeight = MetersToUnits(3.4f);
static const float s_objectFarDistance = MetersToUnits(120.0f);

const char *CityBombBig::s_name = "CityBombBig";

CityBombBig::CityBombBig(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CITY_BOMB_BIG, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&CityBombBig::OnCommand, this, _1));
    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CITYBOMBBIG.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, m_charInfo);

    {
        boost::shared_ptr<CharaColliAttack> attack(m_model->CreateAttack(0).lock());

        if (attack.get() != 0) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&CityBombBig::OnDamage, this, _1)));
        }
    }

    m_target = Target::Create(m_charInfo, Target::Status::Homing | Target::Status::Weapon |
                                              Target::Status::LookAt | Target::Status::GroupNone);
    m_missionTarget = GiMissionTarget::Create(Mission::Type::Dark, 0);
    m_missionTarget->SetFarDistance(s_objectFarDistance);
    m_missionTarget->SetVisible(true);
    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;

        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }
    m_particleCtrl->PlayExternal(1);

    m_sound = PlayLoopAt(SE_Z1074_BOMB_LP, &m_charInfo->m_position, this);
}

CityBombBig::~CityBombBig() {
    m_sound.Stop();
}

void CityBombBig::Initialize() {
    RequestResource("CITYBOMBBIG.BIN", REQUEST_BIN);
}

void CityBombBig::Finalize() {}

void CityBombBig::Create(SetAdapter *owner) {
    new CityBombBig(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_cityBombBigGadgetTypeInfo = {
    "CITY_BOMB_BIG",
    CityBombBig::Initialize,
    CityBombBig::Finalize,
    CityBombBig::Create,
    0,
    0,
    0xFA0,
    1,
    0,
    10,
    0,
};

void CityBombBig::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_ARMED:
        if (m_stateFlags.Test(FLAG_TRIGGERED)) {
            m_particleCtrl->Stop(1);
            m_sound.Stop();
            m_particleCtrl->PlayExternal(2);
            AudioManager::Instance()->Play(SE_Z1049_LASER1, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            AudioManager::Instance()->Play(SE_Z1050_LASER2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_state = STATE_COUNTDOWN;
            m_stateFlags.Reset(FLAG_TRIGGERED);
        }
        break;

    case STATE_COUNTDOWN:
        m_countdown -= dt;
        if (m_countdown < 0.0f || IsNearZero(m_countdown)) {
            m_model->Hide();
            m_model->DisableAllCollisionSettings();
            m_particleCtrl->Stop();

            EffectCrash3DRParams parameters(m_charInfo, 0);
            GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(1000);
            parameters.clump = static_cast<RpClump *>(
                ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.groundY = m_charInfo->m_position.y;
            parameters.speed = 1.0f;
            parameters.bounce = 0;
            parameters.playsEffects = 1;
            SetEffectCrash3D_R(&parameters);

            CreateCommonBomb(&m_charInfo->m_position, 2, 7, 25.0f);
            AudioManager::Instance()->Play(SE_Z1075_BOMBEXPL1, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);

            {
                boost::shared_ptr<Mission::Mission> mission =
                    MissionManager::Instance()
                        ->GetMission(g_gameState.sequence.isHardMode ? Mission::Type::Normal
                                                                     : Mission::Type::Dark)
                        .lock();

                if (mission.get() != 0) {
                    mission->AddCount(1, Mission::Counter::Success);
                }
            }

            SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);
            CameraManager::Instance()->StartShake(2.2f, 3.0f, 15.0f, 0);
            m_missionTarget.reset();
            m_owner->DeactivateAndKeepState();
            Finish();
        }
        break;
    }

    m_model->Update(dt);
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }
}

void CityBombBig::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void CityBombBig::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    m_health = 10.0f;
    m_countdown = 1.0f;
    m_state = STATE_ARMED;
    m_stateFlags.Clear();
}

void CityBombBig::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);
    m_target->SetPosition(m_charInfo->m_position);

    if (m_missionTarget.get() != 0) {
        Vector3 above(0.0f, s_objectHeight, 0.0f);

        const Vector3 &position = above + m_charInfo->m_position;
        m_missionTarget->SetPosition(position);
    }
}

void CityBombBig::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_BIND:
        if (m_state != STATE_COUNTDOWN) {
            m_state = STATE_IDLE;
        }
        break;
    case CharCommand::TYPE_RELEASE:
        if (m_state == STATE_IDLE) {
            m_state = STATE_ARMED;
        }
        break;
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void CityBombBig::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    if (m_state == STATE_ARMED) {
        param.m_result = ATTACK_RESULT_DAMAGED;
        m_health -= param.m_damage;
        param.field_0x40 = param.m_normal;
        if (m_health < 0.0f || IsNearZero(m_health)) {
            param.m_result = ATTACK_RESULT_DESTROYED;
            if (!m_stateFlags.Test(FLAG_TRIGGERED)) {
                boost::shared_ptr<CharInfo> attacker = GetAttacker(param);
                if (attacker.get() != 0) {
                    AddScore(attacker, SCORE_CITY_BIG_BOMB);
                }
                m_stateFlags.Set(FLAG_TRIGGERED);
            }
        }
    }
}
