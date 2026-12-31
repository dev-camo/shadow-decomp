/* The SecretDisk gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&SecretDisk::OnCollision, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Common/SecretDisk.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetStageData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Stage/StageEffectId.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

static const char *s_modelFile = "SECRETDISK.BIN";

/* The height of the mission target above the character info's position (name inferred). */
static const float s_missionTargetHeight = MetersToUnits(1.0f);

namespace SecretDisk {

const char *SecretDisk::s_name = "SecretDisk";

SecretDisk::SecretDisk(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SECRET_DISK, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&SecretDisk::OnCollision, this, _1));
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    m_model->RequestMotion(0, 1);
    m_missionTarget =
        GiMissionTarget::Create(Mission::Type::Hero, GiMissionTarget::ORIENTATION_UPRIGHT);
    m_missionTarget->SetVisible(true);
    UpdateModelMatrix();
}

SecretDisk::~SecretDisk() {}

void SecretDisk::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        if (m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl) {
            m_particleCtrl->PlayRefExternal(-1);
        }
        m_state = STATE_WAITING;
        break;
    case STATE_WAITING:
        break;
    case STATE_COLLECTED: {
        boost::shared_ptr<Mission::Mission> mission =
            MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

        if (mission) {
            mission->AddCount(1, Mission::Counter::Success);
        }

        Vector3 effectPosition = m_charInfo->m_position;
        effectPosition.y += -6.0f;
        PlayStageEffect(&effectPosition, &m_charInfo->m_rotation, STAGE_EFFECT_SPORE_SERV_ONESHOT);
        AudioManager::Instance()->Play(SE_SY23_GETKEY, 0, 0);
        DeactivateAndKeepState();
        Finish();
        break;
    }
    }

    UpdateModelMatrix();
}

void SecretDisk::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
    }
}

void SecretDisk::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_state = STATE_START;
}

void SecretDisk::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
    if (m_missionTarget) {
        Vector3 missionTargetPosition = m_charInfo->m_position;
        missionTargetPosition.y += s_missionTargetHeight;
        m_missionTarget->SetPosition(missionTargetPosition);
    }
}

void SecretDisk::OnCollision(ColliDetectArgs &args) {
    if (m_state == STATE_WAITING && IsTouchedByPlayer(args)) {
        m_state = STATE_COLLECTED;
    }
}

} // namespace SecretDisk

void SecretDisk::SecretDisk::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void SecretDisk::SecretDisk::Finalize() {}

void SecretDisk::SecretDisk::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SecretDisk(parent, owner);
}

GadgetTypeInfo g_secretDiskGadgetTypeInfo = {
    "SECRET DISK",
    SecretDisk::SecretDisk::Initialize,
    SecretDisk::SecretDisk::Finalize,
    SecretDisk::SecretDisk::Create,
    0,
    0,
    0x1453,
    1,
    0,
    10,
    0,
};
