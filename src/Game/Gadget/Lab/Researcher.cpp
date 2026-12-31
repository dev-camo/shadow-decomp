/* Researcher (class name from RTTI; the gadget's descriptor is "Researcher"), with its character
 * info class ResearcherCharInfo. File name inferred from the class. Method names marked "(name
 * inferred)" in the header are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The character info's command handler is a boost::function object built with
 * boost::bind(&Researcher::OnCommand, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/Gadget/Lab/Researcher.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Gadget/Common/MissionClearCollision.h"
#include "Game/GameState/GameState.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

/* The height of the mission target above the character info and the depth beyond which it is not
 * drawn (names inferred). */
static const float s_missionTargetHeight = MetersToUnits(1.0f);
static const float s_missionTargetFarDistance = MetersToUnits(20.0f);

const char *Researcher::s_name = "Researcher";

/* Builds the gadget's character info, as CreateGadgetCharInfo creates a plain GadgetCharInfo (name
 * inferred). */
static boost::shared_ptr<GadgetCharInfo> CreateCharInfo(CharInfo::Id id,
                                                        CharInfo::Category category) {
    boost::shared_ptr<GadgetCharInfo> info =
        boost::shared_ptr<GadgetCharInfo>(new ResearcherCharInfo(id));

    info->SetCategory(category);
    return info;
}

Researcher::Researcher(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(STATE_WAITING) {
    m_name = s_name;
    m_charInfo = CreateCharInfo(CharInfo::ID_RESEARCHER, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Researcher::OnCommand, this, _1));
    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "RESEARCHER.BIN");
    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::LookAt | Target::Status::GroupNone);

    m_missionTarget =
        GiMissionTarget::Create(Mission::Type::Hero, GiMissionTarget::ORIENTATION_UPRIGHT);
    m_missionTarget->SetFarDistance(s_missionTargetFarDistance);
    m_missionTarget->SetVisible(true);

    Vector3 above(0.0f, s_missionTargetHeight, 0.0f);
    const Vector3 &position = m_charInfo->m_position + above;

    m_missionTarget->SetPosition(position);

    SetupModel();
}

Researcher::~Researcher() {}

void Researcher::Initialize() {
    RequestResource("RESEARCHER.BIN", REQUEST_BIN);
}

void Researcher::Finalize() {}

void Researcher::Create(SetAdapter *owner) {
    new Researcher(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void Researcher::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_DELAY_FADE:
        m_timer -= dt;
        if (m_timer < 0.0f) {
            m_timer = 2.0f;
            m_state = STATE_FADING_OUT;
        }
        break;

    case STATE_FADING_OUT:
        m_timer -= dt;
        if (m_timer < 0.0f) {
            m_model->DisableAllCollisionSettings();
            m_model->ReleaseAllMotions();
            m_model->DeleteAllModels();
            m_timer = 0.5f;
            m_state = STATE_WAIT_FINISH;
        } else {
            m_model->SetOpacity(m_timer / 2.0f);
        }
        break;

    case STATE_WAIT_FINISH:
        m_timer -= dt;
        if (m_timer < 0.0f) {
            m_particleCtrl->Stop();
            Finish();
            return;
        }
        break;
    }

    UpdateModelMatrix();
    m_model->Update(dt);
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
}

void Researcher::ResetFromOwner(SetAdapter *owner) {
    ResearcherParams previous = m_params;

    ReadOwner(owner);

    if (m_params.type != previous.type) {
        m_model->DeleteAllModels();
        m_model->DisableAllCollisionSettings();
        m_model->ReleaseAllMotions();
        m_state = STATE_WAITING;
        m_timer = 0.0f;
        SetupModel();
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void Researcher::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_timer = 0.0f;
}

void Researcher::SetupModel() {
    m_model->CreateModel(m_params.type, 1);
    m_model->SetupMotion(m_params.type);
    m_model->EnableMotionYMove();
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo), m_params.type);
    m_model->RequestMotion(m_params.type, MOTION_LIE);
    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();

    WeakGadgetParticleCtrl weakParticleCtrl;
    weakParticleCtrl.ptr = m_particleCtrl;
    m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
}

void Researcher::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);
    m_target->SetPosition(m_charInfo->m_position);
}

void Researcher::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_RECOVER:
        if (m_state == STATE_WAITING) {
            Mission::Type::Id type = Mission::Type::Hero;
            if (g_gameState.sequence.isHardMode) {
                type = Mission::Type::Normal;
            }

            {
                boost::shared_ptr<Mission::Mission> mission =
                    MissionManager::Instance()->GetMission(type).lock();

                if (mission) {
                    mission->AddCount(1, Mission::Counter::Success);
                }
            }

            m_missionTarget.reset();

            {
                boost::shared_ptr<CharInfo> character =
                    PlayerManager::Instance()->GetPlayerByUser(0).lock();

                if (character) {
                    AddScore(character, SCORE_MISSION_OBJ_HERO);
                }
            }

            m_model->RequestMotion(m_params.type, MOTION_RECOVER);
            m_particleCtrl->Play(-1);
            AudioManager::Instance()->Play(SE_Z6052_GOODJOB, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_owner->DeactivateAndKeepState();
            m_timer = 0.5f;
            m_state = STATE_DELAY_FADE;
        }
        break;
    }

    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "Type 0:FaceUp 1:FaceDown", Researcher::TYPE_FACE_UP, Researcher::TYPE_FACE_UP,
     Researcher::TYPE_FACE_DOWN, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_researcherGadgetTypeInfo = {
    "Researcher",
    Researcher::Initialize,
    Researcher::Finalize,
    Researcher::Create,
    0,
    0,
    0x1005,
    1,
    0,
    10,
    s_paramInfo,
};
