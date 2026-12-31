/* PopFooting::SetPopFooting (class name from RTTI; the gadget's descriptor is "POP FOOTING"): a
 * footing that slides out of its base, stays out, slides back and stays hidden, over and over
 * (behaviour inferred), with a sound while it moves. POPFOOTING.BIN has the footing number n as
 * model n and its base as model n + 1000 ("popfooting00" and "popfooting00base" in stage 501, "egg"
 * and "eggbase" in stage 602). The base stays in its place; it ends at 8 units along the z axis and
 * the footing reaches from 8 to 88, so the footing is behind the front of the base while it is
 * drawn back by s_hiddenDepth. The parameters are the model number and the waiting times. File name
 * inferred from the class. Method names marked "(name inferred)" are not original. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/System/BitSet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

static const char *s_modelFile = "POPFOOTING.BIN";

/* The distance back along its own z axis at which the footing waits hidden, and the speed at which
 * it moves (names inferred from their uses). */
static const float s_hiddenDepth = MetersToUnits(8.0f);
static const float s_speed = MetersToUnits(1.0f);

namespace PopFooting {

class SetPopFooting : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody). Nothing stores 5. */
    enum State {
        STATE_START = 0,
        STATE_HIDDEN = 1,
        STATE_MOVING_OUT = 2,
        STATE_OUT = 3,
        STATE_MOVING_BACK = 4,
        STATE_UNUSED_5 = 5
    };

    /* m_flags bits (name inferred from UpdateBody). */
    enum Flag {
        /* Set while the footing is moving out or back; UpdateBody then plays
         * SE_Z8058_SCFLDMOVING_LP. */
        FLAG_MOVING = 0
    };

    SetPopFooting(Task *parent, SetAdapter *owner);
    virtual ~SetPopFooting();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests POPFOOTING.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and parameters into the gadget, puts both character
     * infos at the position with the same rotation and restarts the cycle (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the footing and the base at their character infos (name inferred). */
    void UpdateModelMatrices();
    /* Moves the footing's character info to the position, shifted by m_offset along the z axis of
     * its own rotation (name inferred). */
    void UpdateCharInfoPosition();

    static const char *s_name;

    /* The footing and its base (names inferred from the names of the models). */
    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_baseCharInfo;
    /* 0x40 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x48 */ boost::shared_ptr<GadgetModelInfo> m_baseModel;
    /* The parameter block (the "model", "sec_begin" and "sec_wait" entries of the descriptor's
     * table), which SetAdapter::GetParams reads from the owner. */
    /* 0x50 */ s32 m_modelIndex;
    /* 0x54 */ float m_secBegin; /* seconds hidden before moving out (inferred) */
    /* 0x58 */ float m_secWait;  /* seconds waiting out before moving back (inferred) */
    /* 0x5C */ State m_state;
    /* 0x60 */ s32 m_loadedModelIndex; /* the model number the models were loaded with */
    /* 0x64 */ float m_timer;
    /* 0x68 */ Vector3 m_position;
    /* 0x74 */ float m_offset;   /* along the z axis: 0 out, -s_hiddenDepth hidden */
    /* 0x78 */ BitSet32 m_flags; /* Flag bits */
    /* 0x7C */ u32 field_0x7C;   /* never accessed; Create allocates 0x80 bytes */
};
CHECK_SIZEOF(SetPopFooting, 0x80);

const char *SetPopFooting::s_name = "SetPopFooting";

SetPopFooting::SetPopFooting(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_modelIndex(0), m_secBegin(0.0f), m_secWait(0.0f) {
    m_name = s_name;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_POP_FOOTING, CharInfo::CATEGORY_GADGET);
    m_baseCharInfo = CreateGadgetCharInfo(CharInfo::ID_POP_FOOTING, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_loadedModelIndex = m_modelIndex;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(m_loadedModelIndex, 0);
    m_baseModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_baseModel->CreateModel(m_loadedModelIndex + 1000, 0);

    m_model->EnableCollisionSetting(m_loadedModelIndex, boost::weak_ptr<CharInfo>(m_charInfo));
    m_baseModel->EnableCollisionSetting(m_loadedModelIndex + 1000,
                                        boost::weak_ptr<CharInfo>(m_baseCharInfo));

    UpdateModelMatrices();
}

SetPopFooting::~SetPopFooting() {}

void SetPopFooting::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    if (m_baseModel) {
        m_baseModel->Update(dt);
    }

    if (m_flags.Test(FLAG_MOVING)) {
        AudioManager::Instance()->Play(SE_Z8058_SCFLDMOVING_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
    }

    switch (m_state) {
    case STATE_START:
        m_timer = m_secBegin;
        m_offset = -s_hiddenDepth;
        m_state = STATE_HIDDEN;
        break;

    case STATE_HIDDEN:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = STATE_MOVING_OUT;
            m_flags.Set(FLAG_MOVING);
        }
        break;

    case STATE_MOVING_OUT:
        m_offset += s_speed * dt;
        if (m_offset > 0.0f) {
            m_offset = 0.0f;
            m_state = STATE_OUT;
            m_timer = m_secWait;
            m_flags.Reset(FLAG_MOVING);
        }
        break;

    case STATE_OUT:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = STATE_MOVING_BACK;
            m_flags.Set(FLAG_MOVING);
        }
        break;

    case STATE_MOVING_BACK:
        m_offset -= s_speed * dt;
        if (m_offset < -s_hiddenDepth) {
            m_offset = -s_hiddenDepth;
            m_state = STATE_HIDDEN;
            m_timer = m_secBegin;
            m_flags.Reset(FLAG_MOVING);
        }
        break;

    case STATE_UNUSED_5:
        break;
    }

    UpdateCharInfoPosition();
    UpdateModelMatrices();
}

void SetPopFooting::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrices();

    if (m_modelIndex != m_loadedModelIndex) {
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_baseModel->DeleteAllModels();

        m_loadedModelIndex = m_modelIndex;
        m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
        m_model->CreateModel(m_loadedModelIndex, 0);
        m_baseModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
        m_baseModel->CreateModel(m_loadedModelIndex + 1000, 0);

        m_model->EnableCollisionSetting(m_loadedModelIndex, boost::weak_ptr<CharInfo>(m_charInfo));
        m_baseModel->EnableCollisionSetting(m_loadedModelIndex + 1000,
                                            boost::weak_ptr<CharInfo>(m_baseCharInfo));
    }
}

void SetPopFooting::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_modelIndex, 0xC);

    m_charInfo->m_position = m_position;
    m_baseCharInfo->m_position = m_charInfo->m_position;
    m_baseCharInfo->m_rotation = m_charInfo->m_rotation;

    m_state = STATE_START;
    m_timer = 0.0f;
    m_offset = 0.0f;
    m_flags.Clear();
}

void SetPopFooting::UpdateModelMatrices() {
    Matrix34 matrix;
    Matrix34 baseMatrix;

    if (m_model) {
        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
    if (m_baseModel) {
        m_baseCharInfo->GetMatrix(&baseMatrix);
        m_baseModel->SetMatrix(&baseMatrix);
    }
}

void SetPopFooting::UpdateCharInfoPosition() {
    Vector3 offset(0.0f, 0.0f, m_offset);
    Matrix34 rotation;

    rotation.SetIdentity();
    rotation.RotateY(m_charInfo->m_rotation.y);
    rotation.RotateX(m_charInfo->m_rotation.x);
    rotation.RotateZ(m_charInfo->m_rotation.z);
    offset = rotation.TransformPoint(offset);

    m_charInfo->m_position = m_position + offset;
}

} // namespace PopFooting

void PopFooting::SetPopFooting::Initialize() {
    RequestResource("POPFOOTING.BIN", REQUEST_BIN);
}

void PopFooting::SetPopFooting::Finalize() {}

void PopFooting::SetPopFooting::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetPopFooting(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "sec_begin", 0, 0, 0, 1.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "sec_wait", 0, 0, 0, 1.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_popFootingGadgetTypeInfo = {
    "POP FOOTING",
    PopFooting::SetPopFooting::Initialize,
    PopFooting::SetPopFooting::Finalize,
    PopFooting::SetPopFooting::Create,
    0,
    0,
    0x13F0,
    1,
    0,
    10,
    s_paramInfo,
};
