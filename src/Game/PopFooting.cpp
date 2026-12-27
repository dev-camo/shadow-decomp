/* PopFooting::SetPopFooting (class name from RTTI; the gadget's descriptor is "POP FOOTING"): a
 * footing that moves from -s_hiddenDepth along its own z axis up to its position, waits, moves
 * back and waits, over and over (behaviour inferred). It shows the model POPFOOTING.BIN twice,
 * each copy with a character info of its own, and plays a sound while it is in motion. The
 * parameters are the model number and the waiting times. File name inferred from the class.
 * Method names marked "(name inferred)" are not original. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CharInfo.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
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
    /* Places the first model at the first character info and the second at the second (name
     * inferred). */
    void UpdateModelMatrices();
    /* Moves the first character info to the position, shifted by the current height along the
     * z axis of its own rotation (name inferred). */
    void UpdateCharInfoPosition();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_charInfo2;
    /* 0x40 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x48 */ boost::shared_ptr<GadgetModelInfo> m_model2;
    /* The parameter block (the "model", "sec_begin" and "sec_wait" entries of the descriptor's
     * table), which SetAdapter::GetParams reads from the owner. */
    /* 0x50 */ s32 m_modelIndex;
    /* 0x54 */ float m_secBegin; /* seconds hidden before moving out (inferred) */
    /* 0x58 */ float m_secWait;  /* seconds waiting out before moving back (inferred) */
    /* The state (inferred from the update): 0 start, 1 hidden, 2 moving out, 3 out, 4 moving
     * back. */
    /* 0x5C */ s32 m_state;
    /* 0x60 */ s32 m_loadedModelIndex; /* the model number the models were loaded with */
    /* 0x64 */ float m_timer;
    /* 0x68 */ Vector3 m_position;
    /* 0x74 */ float m_height; /* offset from m_position: 0 out, -s_hiddenDepth hidden */
    /* Bit 0 is set while the footing is in motion and plays the sound. */
    /* 0x78 */ UnkBitFlags_80014E04 m_flags;
    /* 0x7C */ u32 field_0x7C; /* never accessed; Create allocates 0x80 bytes */
};
CHECK_SIZEOF(SetPopFooting, 0x80);

const char *SetPopFooting::s_name = "SetPopFooting";

SetPopFooting::SetPopFooting(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_modelIndex(0), m_secBegin(0.0f), m_secWait(0.0f) {
    m_name = s_name;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_POP_FOOTING, CharInfo::CATEGORY_GADGET);
    m_charInfo2 = CreateGadgetCharInfo(CharInfo::ID_POP_FOOTING, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_loadedModelIndex = m_modelIndex;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(m_loadedModelIndex, 0);
    m_model2 = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model2->CreateModel(m_loadedModelIndex + 1000, 0);

    m_model->EnableCollisionSetting(m_loadedModelIndex, boost::weak_ptr<CharInfo>(m_charInfo));
    m_model2->EnableCollisionSetting(m_loadedModelIndex + 1000,
                                     boost::weak_ptr<CharInfo>(m_charInfo2));

    UpdateModelMatrices();
}

SetPopFooting::~SetPopFooting() {}

void SetPopFooting::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_model2.get() != 0) {
        m_model2->Update(dt);
    }

    if (m_flags.Test(0)) {
        AudioManager::Instance()->Play(0x783A, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
    }

    switch (m_state) {
    case 0:
        m_timer = m_secBegin;
        m_height = -s_hiddenDepth;
        m_state = 1;
        break;

    case 1:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = 2;
            m_flags.Set(0);
        }
        break;

    case 2:
        m_height += s_speed * dt;
        if (m_height > 0.0f) {
            m_height = 0.0f;
            m_state = 3;
            m_timer = m_secWait;
            m_flags.Reset(0);
        }
        break;

    case 3:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = 4;
            m_flags.Set(0);
        }
        break;

    case 4:
        m_height -= s_speed * dt;
        if (m_height < -s_hiddenDepth) {
            m_height = -s_hiddenDepth;
            m_state = 1;
            m_timer = m_secBegin;
            m_flags.Reset(0);
        }
        break;

    case 5:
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
        m_model2->DeleteAllModels();

        m_loadedModelIndex = m_modelIndex;
        m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
        m_model->CreateModel(m_loadedModelIndex, 0);
        m_model2 = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
        m_model2->CreateModel(m_loadedModelIndex + 1000, 0);

        m_model->EnableCollisionSetting(m_loadedModelIndex, boost::weak_ptr<CharInfo>(m_charInfo));
        m_model2->EnableCollisionSetting(m_loadedModelIndex + 1000,
                                         boost::weak_ptr<CharInfo>(m_charInfo2));
    }
}

void SetPopFooting::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_modelIndex, 0xC);

    m_charInfo->m_position = m_position;
    m_charInfo2->m_position = m_charInfo->m_position;
    m_charInfo2->m_rotation = m_charInfo->m_rotation;

    m_state = 0;
    m_timer = 0.0f;
    m_height = 0.0f;
    m_flags.Clear();
}

void SetPopFooting::UpdateModelMatrices() {
    Matrix34 matrix;
    Matrix34 matrix2;

    if (m_model.get() != 0) {
        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
    if (m_model2.get() != 0) {
        m_charInfo2->GetMatrix(&matrix2);
        m_model2->SetMatrix(&matrix2);
    }
}

void SetPopFooting::UpdateCharInfoPosition() {
    Vector3 offset(0.0f, 0.0f, m_height);
    Matrix34 rotation;

    rotation.SetIdentity();
    rotation.RotateY(m_charInfo->m_rotation.y);
    rotation.RotateX(m_charInfo->m_rotation.x);
    rotation.RotateZ(m_charInfo->m_rotation.z);
    offset = rotation * offset;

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
