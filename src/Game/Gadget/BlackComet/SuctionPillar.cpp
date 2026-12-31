/* SuctionPillar::SuctionPillar (class name from RTTI; the gadget's descriptor is "SUCTION
 * PILLAR"). File name inferred from the class. Method names marked "(name inferred)" in the header
 * are not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Gadget/BlackComet/SuctionPillar.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;

static const char *s_modelFile = "SUCTIONPILLAR.BIN";

/* The range that the constructor gives each target, and the height at which the pillar stops rising
 * (names inferred). */
static const float s_targetRange = MetersToUnits(4.0f);
static const float s_riseLimit = MetersToUnits(8.0f);

namespace SuctionPillar {

const char *SuctionPillar::s_name = "SuctionPillar";

SuctionPillar::SuctionPillar(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SUCTION_PILLAR, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&SuctionPillar::OnCommand, this, _1));
    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, m_charInfo);

    for (int i = 0; i < 2; i++) {
        m_targets[i] =
            Target::Create(boost::weak_ptr<CharInfo>(m_charInfo), Target::Status::Vacuum);
        m_targets[i]->SetRange(s_targetRange);
    }

    if (m_model) {
        m_particleCtrl = CreateGadgetParticleCtrl();

        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }
    if (m_particleCtrl) {
        m_particleCtrl->PlayRefExternal(-1);
    }
    UpdateModelMatrix();
}

SuctionPillar::~SuctionPillar() {
    for (int i = 0; i < 2; i++) {
        Target::Release(m_targets[i]);
    }
    Vibration::Stop(m_vibration);
}

void SuctionPillar::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_ACTIVE;
        break;

    case STATE_ACTIVE:
        if (m_flags.Test(FLAG_TRIGGERED)) {
            m_rise += 25.0f * dt;
            if (m_rise > s_riseLimit) {
                m_rise = s_riseLimit;
                m_state = STATE_STOPPED;
                Vibration::Stop(m_vibration);
                AudioManager::Instance()->Play(SE_Z9063_POLESTOP, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                AudioManager::Instance()->Play(SE_Z9062_POLEMOVING_LP, &m_charInfo->m_position,
                                               this, SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
            }

            Vector3 offset(0.0f, 0.0f, m_rise);
            Matrix34 matrix;

            matrix.SetIdentity();
            matrix.RotateY(m_charInfo->m_rotation.y);
            matrix.RotateX(m_charInfo->m_rotation.x);
            matrix.RotateZ(m_charInfo->m_rotation.z);
            m_charInfo->m_position = m_basePosition + matrix.TransformPoint(offset);
            UpdateModelMatrix();
        }
        break;

    case STATE_STOPPED:
        break;
    }
}

void SuctionPillar::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    if (m_model) {
        /* Draws a debug line between two points in the pillar's frame, the second at the rise
         * limit along z (behaviour inferred). */
        Vector3 start(0.0f, 60.0f, 40.0f);
        Vector3 end(0.0f, 60.0f, s_riseLimit);
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);

        start = matrix.TransformPoint(start);

        end = matrix.TransformPoint(end);

        DrawDebugLine(Line(start, end), g_defaultDebugColor);
        m_model->DrawDebug();
    }
}

void SuctionPillar::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    m_state = STATE_START;
    m_basePosition = m_charInfo->m_position;
    m_flags.Clear();
    m_rise = 0.0f;
}

void SuctionPillar::UpdateModelMatrix() {
    /* The original also compares the address of the m_targets array with null (always true). */
    if (m_model && m_targets != 0) {
        Matrix34 matrix;
        Vector3 offset;
        Vector3 offset2;

        matrix.SetIdentity();
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);

        offset.Set(0.0f, 40.0f, 40.0f);

        offset = matrix.TransformPoint(offset);
        m_targets[0]->SetPosition(offset);

        offset2.Set(0.0f, 40.0f, -40.0f);

        offset2 = matrix.TransformPoint(offset2);
        m_targets[1]->SetPosition(offset2);
    }
}

void SuctionPillar::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_VACUUM:
        if (!m_flags.Test(FLAG_TRIGGERED)) {
            m_flags.Set(FLAG_TRIGGERED);
            if (m_comId > 0) {
                SwitchManager::Instance()->SetState(m_comId, 1);
            }
            m_vibration = GadgetUtility::StartLoopVibrationWithPos(8, &m_charInfo->m_position);
        }
        break;
    }
}

} // namespace SuctionPillar

void SuctionPillar::SuctionPillar::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void SuctionPillar::SuctionPillar::Finalize() {}

void SuctionPillar::SuctionPillar::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SuctionPillar(parent, owner);
}

GadgetTypeInfo g_suctionPillarGadgetTypeInfo = {
    "SUCTION PILLAR",
    SuctionPillar::SuctionPillar::Initialize,
    SuctionPillar::SuctionPillar::Finalize,
    SuctionPillar::SuctionPillar::Create,
    0,
    0,
    0x1902,
    1,
    0,
    10,
    0,
};
