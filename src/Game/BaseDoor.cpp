/* The BASE DOOR gadget: Door::SetBaseDoor (behaviour in the class comment). File name inferred from
 * the class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The constructor binds OnCollision to m_charCollision with boost::bind(&SetBaseDoor::OnCollision,
 * this, _1); its manager, invoker and copy functions come from the boost headers. */
#include "Game/BaseDoor.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliBase.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/SwitchManager.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/MotionControl.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The model file of both models (name inferred). */
static const char *s_modelFile = "BASEDOOR.BIN";
/* The motion model's entry is the "model" parameter's entry plus this (name inferred). */
enum { MOTION_MODEL_OFFSET = 1000 };

namespace Door {

const char *SetBaseDoor::s_name = "SetBaseDoor";

SetBaseDoor::SetBaseDoor(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_DOOR, CharInfo::CATEGORY_GADGET);
    m_modelIndex = m_params.model;
    LoadModels(m_modelIndex);
    ShowModels(MODEL_CLOSED);

    /* The collision object's local reference ends before ReadOwner, as in the original
     * (0x8025773C). */
    {
        Vector3 center(m_params.x, m_params.y + m_params.height, m_params.z);
        Vector3 size(m_params.width, m_params.height, m_params.depth);
        boost::shared_ptr<CharaColliBase> colli = CharaColliManagerSingleton::Instance()->CreateBox(
            m_charInfo, size, 0x40000, CULLING_GROUP_TRIGGER, 0, center, g_zeroRotation,
            ROTATE_ORDER_XYZ);

        m_charCollision = CreateGadgetCharCollision(colli);
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&SetBaseDoor::OnCollision, this, _1));
    }

    ReadOwner(owner);
    UpdateModelMatrix();
}

SetBaseDoor::~SetBaseDoor() {}

void SetBaseDoor::UpdateBody(float dt) {
    m_flags.Reset(FLAG_TOUCHED);
    if (m_charCollision.get() != 0) {
        m_charCollision->Update(dt);
    }
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_motionModel.get() != 0) {
        m_motionModel->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }
    if (m_flags.Test(FLAG_MOVING)) {
        AudioManager::Instance()->Play(SE_Z8073_MOVINGWALL_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
    }

    switch (m_state) {
    case STATE_START:
        if (m_params.type == SetDoorParams::TYPE_KEY) {
            m_state = STATE_LOCKED;
        } else {
            m_state = STATE_CLOSED;
        }

        if (m_model.get() != 0) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayRefExternal(-1);
        }
        if (m_motionModel.get() != 0) {
            m_motionParticleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_motionParticleCtrl;
            m_motionModel->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        break;

    case STATE_LOCKED:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_UNLOCKED;
            ShowModels(MODEL_OPEN);
            if (m_motionModel.get() != 0) {
                m_motionModel->RequestMotion(m_modelIndex + MOTION_MODEL_OFFSET, MOTION_OPEN);
            }
            if (m_motionParticleCtrl.get() != 0) {
                m_motionParticleCtrl->Play(-1);
            }
            if (m_particleCtrl.get() != 0) {
                m_particleCtrl->Hide();
            }
            AudioManager::Instance()->Play(SE_Z8060_DOORUNLOCKED, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        break;

    case STATE_CLOSED:
        if (m_flags.Test(FLAG_TOUCHED)) {
            ShowModels(MODEL_OPEN);
            if (m_motionModel.get() != 0) {
                m_motionModel->RequestMotion(m_modelIndex + MOTION_MODEL_OFFSET, MOTION_OPEN);
            }
            if (m_motionParticleCtrl.get() != 0) {
                m_motionParticleCtrl->Play(-1);
            }
            if (m_particleCtrl.get() != 0) {
                m_particleCtrl->Hide();
            }
            m_state = STATE_OPENING;
            m_flags.Set(FLAG_MOVING);
        }
        break;

    case STATE_OPENING:
        if (m_motionModel->IsMotionEnd(m_modelIndex + MOTION_MODEL_OFFSET)) {
            m_state = STATE_OPEN;
            m_flags.Reset(FLAG_MOVING);
            AudioManager::Instance()->Play(SE_Z8071_METALDOOR2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        break;

    case STATE_OPEN:
        if (!m_flags.Test(FLAG_TOUCHED)) {
            if (m_motionModel.get() != 0) {
                m_motionModel->RequestMotion(m_modelIndex + MOTION_MODEL_OFFSET, MOTION_CLOSE);
            }
            m_state = STATE_CLOSING;
            m_flags.Set(FLAG_MOVING);
        }
        break;

    case STATE_CLOSING:
        if (m_motionModel->IsMotionEnd(m_modelIndex + MOTION_MODEL_OFFSET)) {
            m_state = STATE_CLOSED;
            ShowModels(MODEL_CLOSED);

            boost::weak_ptr<_stMtnPlayWork> motion = m_model->GetMotionPlayWork(m_modelIndex);

            if (!motion.expired()) {
                if (boost::shared_ptr<_stMtnPlayWork> work = motion.lock()) {
                    stMtnRequestStartFrame(work.get(), 0, -1.0f);
                }
            }
            if (m_particleCtrl.get() != 0) {
                m_particleCtrl->Show();
            }
            m_flags.Reset(FLAG_MOVING);
            AudioManager::Instance()->Play(SE_Z8071_METALDOOR2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        break;
    }

    UpdateModelMatrix();
}

void SetBaseDoor::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_params.model != m_modelIndex) {
        m_modelIndex = m_params.model;
        m_particleCtrl.reset();
        ReleaseModels();
        LoadModels(m_modelIndex);
        ShowModels(MODEL_CLOSED);
        UpdateModelMatrix();
    }

    if (m_model.get() != 0) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }

    if (m_charCollision.get() != 0) {
        Vector3 center(m_params.x, m_params.y + m_params.height, m_params.z);

        m_charCollision->m_colli->SetRangeCenter(&center, -2);
        m_charCollision->m_colli->SetSize(m_params.width, m_params.height, m_params.depth, -2);
        m_charCollision->DrawDebug();
    }
}

void SetBaseDoor::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_START;
    m_flags.Clear();
}

void SetBaseDoor::UpdateModelMatrix() {
    if (m_model.get() != 0 && m_motionModel.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
        m_motionModel->SetMatrix(&matrix);
    }
}

void SetBaseDoor::OnCollision(ColliDetectArgs &args) {
    if (IsTouchedByPlayer(args)) {
        m_flags.Set(FLAG_TOUCHED);
    }
}

void SetBaseDoor::LoadModels(int index) {
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(index, 0);
    if (m_model->SetupMotion(index)) {
        m_model->EnableMotionYMove();
        m_model->RequestMotion(index, 1);
    }
    m_model->EnableCollisionSetting(index, boost::weak_ptr<CharInfo>(m_charInfo));

    int motionIndex = index + MOTION_MODEL_OFFSET;

    m_motionModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_motionModel->CreateModel(motionIndex, 0);
    m_motionModel->SetupMotion(motionIndex);
    m_model->EnableMotionYMove();
    m_motionModel->EnableCollisionSetting(motionIndex, boost::weak_ptr<CharInfo>(m_charInfo),
                                          motionIndex);
    m_motion = m_motionModel->GetMotionPlayWork(motionIndex);
}

void SetBaseDoor::ReleaseModels() {
    if (m_motionModel.get() != 0) {
        m_motionModel.reset();
    }
    if (m_model.get() != 0) {
        m_model.reset();
    }
    m_motion.reset();
}

void SetBaseDoor::ShowModels(ModelState state) {
    switch (state) {
    case MODEL_CLOSED:
        if (m_model.get() != 0) {
            m_model->Show();
            m_model->EnableCollision(m_modelIndex, -1);
        }
        if (m_motionModel.get() != 0) {
            m_motionModel->Hide();
            m_motionModel->DisableCollision(m_modelIndex + MOTION_MODEL_OFFSET, -1);
        }
        break;
    case MODEL_OPEN:
        if (m_model.get() != 0) {
            m_model->Hide();
            m_model->DisableCollision(m_modelIndex, -1);
        }
        if (m_motionModel.get() != 0) {
            m_motionModel->Show();
            m_motionModel->EnableCollision(m_modelIndex + MOTION_MODEL_OFFSET, -1);
        }
        break;
    }
}

} // namespace Door

/* The names of the values of the "type" parameter. */
static const char *s_typeLabels[Door::SetDoorParams::TYPE_COUNT] = {"type : normal", "type : key"};

/* The label callback of the descriptor's first parameter (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 0) {
        return s_typeLabels[cursor->m_value];
    }

    return 0;
}

/* The descriptor's first hook: requests BASEDOOR.BIN (RequestResource). Its signature is
 * inferred from the descriptor's hook type (GadgetTypeInfo::initialize). */
void Door::SetBaseDoor::Initialize() {
    RequestResource("BASEDOOR.BIN", REQUEST_BIN);
}

/* The descriptor's second hook, an empty function (only blr). Its signature is inferred: an empty
 * body cannot show the parameters or the result. */
void Door::SetBaseDoor::Finalize() {}

void Door::SetBaseDoor::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetBaseDoor(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "type", Door::SetDoorParams::TYPE_NORMAL, Door::SetDoorParams::TYPE_NORMAL,
     Door::SetDoorParams::TYPE_KEY, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "model", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "width", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "height", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "depth", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_baseDoorGadgetTypeInfo = {
    "BASE DOOR",
    Door::SetBaseDoor::Initialize,
    Door::SetBaseDoor::Finalize,
    Door::SetBaseDoor::Create,
    0,
    0,
    0x13F1,
    1,
    0,
    10,
    s_paramInfo,
};
