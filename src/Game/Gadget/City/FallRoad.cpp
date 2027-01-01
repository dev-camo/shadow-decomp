/* FallRoad (class name from RTTI; the gadget's descriptor is "FALL_LARGE"): a road section that
 * starts the parameter Height above its owner's position, waits until the switch of its com id is
 * on (SwitchManager), starts a motion of its model and, once that motion's work flag 3 is set,
 * falls until it reaches the owner's height. On landing it shakes the camera, plays
 * SE_Z1085_STREETDOWN2, makes the pads vibrate for 2 seconds and then bounces about its resting
 * height (behaviour inferred). File name inferred from the class. Method names marked "(name
 * inferred)" in the header are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Gadget/City/FallRoad.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::CharaColliManager;

const char *FallRoad::s_name = "FallRoad";

FallRoad::FallRoad(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_height, sizeof(m_height));
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_FALL_ROAD, CharInfo::CATEGORY_GADGET, "FallRoad");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "FALLROAD.BIN");
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    ReadOwner(m_owner);

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_colli = manager->CreateBox(m_charInfo->m_position, Vector3(200.0f, 25.0f, 80.0f),
                                 Angle3(0.0f, m_charInfo->m_rotation.y, 0.0f), ROTATE_ORDER_XYZ, 1,
                                 CULLING_GROUP_GADGET, 0, m_charInfo, Vector3(0.0f, -25.0f, 0.0f),
                                 g_zeroRotation, ROTATE_ORDER_XYZ);

    m_position = m_charInfo->m_position;
    m_position.y += m_height;
    m_velocity = g_zeroVector;
    //! @bug The first model matrix reads m_bounce before the original constructor clears it.
#ifndef SHADOW_MATCHING
    m_bounce = 0.0f;
#endif
    UpdateModelMatrix();

    if (m_height == 0.0f) {
        m_state = STATE_LANDED;
    } else {
        m_state = STATE_WAIT;
    }
    m_bounce = 0.0f;
    m_prevBounce = 0.0f;
}

FallRoad::~FallRoad() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void FallRoad::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_WAIT:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_model->RequestMotion(0);
            m_state = STATE_SHAKING;
        }
        break;

    case STATE_SHAKING: {
        boost::weak_ptr<_stMtnPlayWork> motion = m_model->GetMotionPlayWork(0);

        if (!motion.expired()) {
            /* The locked pointer is released before the call, as in the original. */
            _stMtnPlayWork *work = motion.lock().get();

            if (stMtnControlWorkFlag(work, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_state = STATE_FALLING;
            }
        }
        break;
    }

    case STATE_FALLING: {
        Vector3 acceleration(0.0f, -320.0f, 0.0f);

        IntegrateMotion(&m_position, &m_velocity, &acceleration, 1.0f, dt);
        if (m_position.y <= m_charInfo->m_position.y) {
            m_position.y = m_charInfo->m_position.y;
            m_state = STATE_LANDED;
            m_bounce = -5.0f;

            m_particleCtrl = CreateGadgetParticleCtrl();
            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->Play(-1);

            CameraManager::Instance()->StartShake(0.35f, 2.2f, 10.0f, 0);
            AudioManager::Instance()->Play(SE_Z1085_STREETDOWN2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            Vibration::StartTimedWithPos(7, 2.0f, &m_charInfo->m_position, Vibration::PAD_ALL);
        }
        break;
    }

    case STATE_LANDED: {
        /* A damped oscillation of the model's height offset (behaviour inferred). */
        const float delta = m_bounce - m_prevBounce;
        const float nextBounce = 0.8f * delta + (-0.2f) * m_bounce;
        m_prevBounce = m_bounce;
        m_bounce = nextBounce;
        break;
    }
    }

    UpdateModelMatrix();
}

void FallRoad::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    m_colli->SetPosition(m_charInfo->m_position);
    m_colli->SetRotation(Angle3(0.0f, m_charInfo->m_rotation.y, 0.0f));

    m_position = m_charInfo->m_position;
    m_position.y += m_height;
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
    }
    if (m_colli) {
        m_colli->DrawDebug();
    }
}

void FallRoad::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_charInfo->m_rotation.x = m_charInfo->m_rotation.z = 0.0f;
    owner->GetParams(&m_height, sizeof(m_height));
    owner->GetComId(&m_comId);
}

void FallRoad::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix(Matrix34::Translation(m_position));
        matrix.RotateY(m_charInfo->m_rotation.y);

        Vector3 offset(0.0f, m_bounce, 0.0f);
        matrix.Translate(offset);
        m_model->SetMatrix(&matrix);
    }
}

void FallRoad::Initialize() {
    RequestResource("FALLROAD.BIN", REQUEST_BIN);
}

void FallRoad::Finalize() {}

void FallRoad::Create(SetAdapter *owner) {
    new FallRoad(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "Height", 0, 0, 0, 150.0f, 0.0f, 1000.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_fallRoadGadgetTypeInfo = {
    "FALL_LARGE", FallRoad::Initialize, FallRoad::Finalize, FallRoad::Create, 0, 0, 0x89C, 1, 0,
    10,           s_paramInfo,
};
