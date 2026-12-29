/* ElecBlock (class name from RTTI; the gadget's descriptor is "ELEC_BIGBLOCK"): a block of the
 * electric circuit area. File name inferred from the class. Method names marked "(name inferred)"
 * are not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/ElecBlock.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetAccelerate.h"
#include "Game/GadgetParamCursor.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/weak_ptr.hpp"
#include <cmath>

const char *ElecBlock::s_name = "ElecBlock";

/* Three factors that ApplyScale multiplies by the "Scale" parameters before passing them to the
 * model (placeholder name; their meaning is unknown). */
static Vector3 lbl_80580150(86.5f, 195.0f, 86.5f);

ElecBlock::ElecBlock(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_BARRIER, CharInfo::CATEGORY_GADGET, "ElecBlock");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "BIGBLOCK.BIN");
    m_loadedBlockType = m_params.blockType;
    m_model->CreateModel(m_loadedBlockType, 0);
    CopyFromOwner(m_owner);

    if (m_params.collisionFlag != 0) {
        m_model->EnableCollisionSetting("col", m_charInfo);
        ApplyScale();
    }

    m_height = m_params.initialY;
    if (m_params.initialY == 0.0f) {
        m_state = STATE_AT_REST;
    } else {
        m_state = STATE_WAITING;
    }
    m_speed = 0.0f;
    UpdateModelMatrix();
}

ElecBlock::~ElecBlock() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void ElecBlock::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_WAITING:
        if (IsCharInfoInRange()) {
            m_state = STATE_MOVING;
            AudioManager::Instance()->Play(SE_Z2061_BLOCK_APPEAR, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        break;

    case STATE_MOVING:
        if (m_params.initialY < 0.0f) {
            Accelerate(&m_height, &m_speed, 200.0f, 2000.0f, dt);
            if (m_height > 0.0f) {
                m_height = 0.0f;
                m_state = STATE_AT_REST;
            }
        } else {
            Accelerate(&m_height, &m_speed, -200.0f, 2000.0f, dt);
            if (m_height < 0.0f) {
                m_height = 0.0f;
                m_state = STATE_AT_REST;
            }
        }
        break;

    case STATE_SETTLING:
        Integrate(&m_height, &m_speed, -1.0f * m_height, 10.0f, dt);
        if (std::fabs(m_speed) < 0.001667f) {
            m_height = 0.0f;
            m_state = STATE_AT_REST;
        }
        break;

    case STATE_AT_REST:
    case STATE_UNUSED_4:
        break;
    }

    UpdateModelMatrix();
}

void ElecBlock::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    m_state = STATE_WAITING;
    m_height = m_params.initialY;
    UpdateModelMatrix();

    if (m_model != 0) {
        m_model->UpdateMotion();

        if (m_params.blockType != m_loadedBlockType) {
            m_model->DisableAllCollisionSettings();
            m_model->ReleaseAllMotions();
            m_model->DeleteAllModels();
            m_loadedBlockType = m_params.blockType;
            m_model->CreateModel(m_loadedBlockType, 0);
            m_model->EnableCollisionSetting(m_loadedBlockType, m_charInfo);
            m_model->SetupMotion(m_loadedBlockType);
            m_params.blockType = m_loadedBlockType;
            owner->SetParams(&m_params, sizeof(m_params));
        }

        if (m_params.collisionFlag != 0) {
            ApplyScale();
            m_model->DrawDebug();
        }

        DrawDebugSphere(m_charInfo->m_position, g_defaultDebugColor, m_params.searchRange);
    }
}

void ElecBlock::ApplyScale() {
    float scaledY = lbl_80580150.y * m_params.scaleY;

    m_model->SetCollisionSize(0, -2, lbl_80580150.x * m_params.scaleX, scaledY,
                              lbl_80580150.z * m_params.scaleZ);

    Vector3 offset(0.0f, -scaledY, 0.0f);

    m_model->SetCollisionOffset(0, &offset, -2);
}

bool ElecBlock::IsCharInfoInRange() {
    boost::shared_ptr<CharInfo> nearest;

    nearest = PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

    if (nearest.get() != 0) {
        float rangeSquared = m_params.searchRange * m_params.searchRange;

        const Vector3 &offset = m_charInfo->m_position - nearest->m_position;
        return offset.LengthSquared() <= rangeSquared;
    }

    return false;
}

void ElecBlock::Integrate(float *position, float *velocity, float acceleration, float drag,
                          float duration) {
    if (drag <= 0.0f) {
        float accelerationStep = acceleration * duration;

        *position = *position + *velocity * duration + duration * accelerationStep / 2.0f;
        *velocity = *velocity + accelerationStep;
    } else {
        float growth = powf(2.7182817f, drag * duration);
        float decay = 1.0f / growth;
        float inverseDrag = 1.0f / drag;

        *position =
            *position + duration * (acceleration * inverseDrag) +
            (1.0f - decay) * (inverseDrag * (inverseDrag * (drag * *velocity - acceleration)));
        *velocity = acceleration * inverseDrag + decay * (*velocity - acceleration * inverseDrag);
    }
}

void ElecBlock::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
}

void ElecBlock::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);

        Vector3 offset(0.0f, m_height, 0.0f);

        matrix.Translate(offset);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.Scale(m_params.scaleX, m_params.scaleY, m_params.scaleZ);
        m_model->SetMatrix(&matrix);
    }
}

void ElecBlock::Initialize() {
    RequestResource("BIGBLOCK.BIN", REQUEST_BIN);
}

void ElecBlock::Finalize() {}

void ElecBlock::Create(SetAdapter *owner) {
    new ElecBlock(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

/* The names of the values of the "BlockType" and "CollisionFlag" parameters. */
static const char *s_blockTypeLabels[10] = {
    "BlockType0", "BlockType1", "BlockType2", "BlockType3", "BlockType4",
    "BlockType5", "BlockType6", "BlockType7", "BlockType8", "BlockType9",
};
static const char *s_collisionFlagLabels[2] = {"CollisionFlag< FALSE >", "CollisionFlag< TRUE  >"};

/* The label callback of the descriptor's "BlockType" and "CollisionFlag" entries (name
 * inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    switch (cursor->m_index) {
    case 0:
        return s_blockTypeLabels[cursor->m_value];
    case 6:
        return s_collisionFlagLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "BlockType", 0, 0, 9, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "Scale X", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Scale Y", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Scale Z", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Initial Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "CollisionFlag", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecBlockGadgetTypeInfo = {
    "ELEC_BIGBLOCK",
    ElecBlock::Initialize,
    ElecBlock::Finalize,
    ElecBlock::Create,
    0,
    0,
    0x7D5,
    1,
    0,
    10,
    s_paramInfo,
};
