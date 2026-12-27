/* ElecFireWall (class name from RTTI; the gadget's descriptor is "ELEC_FIREWALL"): a fire wall of
 * the electric circuit area. File name inferred from the class. Method names marked "(name
 * inferred)" are not original. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
/* CharaColliBaseCharInfo.h comes before TNumEdit.h, in the order their names appear in the unit's
 * .rodata. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TNumEdit.h"
#include "Game/ElecFireWall.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetAccelerate.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkEffectParams_8015F0B8.h"
#include "Game/UnkPartFrameSearch.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include <cmath>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The part callback (placeholder name): stores the frame of the clump of the part whose word at
 * 0x8 equals the searched id and stops the walk once a frame is found (behaviour inferred). */
static GadgetModelPart *fn_801F7778(GadgetModelPart *part, void *userData) {
    UnkPartFrameSearch *search = static_cast<UnkPartFrameSearch *>(userData);

    if (search != 0 && part->clump != 0 && part->id == search->id) {
        search->frame = static_cast<RwFrame *>(part->clump->object.parent);
        if (search->frame != 0) {
            return 0;
        }
    }
    return part;
}

const char *ElecFireWall::s_name = "ElecFireWall";

/* Three factors that ApplyScale multiplies by the "Scale" parameters before passing them to the
 * model (placeholder name; their meaning is unknown). */
static Vector3 lbl_80583B68(86.5f, 195.0f, 86.5f);

ElecFireWall::ElecFireWall(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_BARRIER, CharInfo::CATEGORY_GADGET, "ElecFireWall");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "FIREWALL.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", m_charInfo);
    m_attack = m_model->CreateAttack(0);

    if (boost::shared_ptr<CharaColliAttack> attack = m_attack.lock()) {
        attack->fn_80054DD0(1, 1.0f, 1,
                            AttackCallback(boost::bind(&ElecFireWall::OnHitBefore, this, _1)),
                            AttackCallback(boost::bind(&ElecFireWall::OnHitAfter, this, _1)));
    }

    CopyFromOwner(m_owner);

    m_height = m_params.initialY;
    if (m_height > -100.0f * m_params.scaleY) {
        m_height = -100.0f * m_params.scaleY;
    }
    ApplyScale();

    if (m_params.initialY == 0.0f) {
        m_state = 3;
    } else {
        m_state = 0;
    }
    m_speed = 0.0f;
    m_partScaleY = 1.0f;
    UpdateModelMatrix();
}

ElecFireWall::~ElecFireWall() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void ElecFireWall::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case 0:
        if (IsCharInfoInRange()) {
            m_state = 1;
            AudioManager::Instance()->Play(0x723D, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
        }
        break;

    case 1:
        Accelerate(&m_height, &m_speed, 200.0f, 2000.0f, dt);
        if (m_height > -100.0f * m_params.scaleY) {
            m_height = -97.0f * m_params.scaleY;
            m_speed *= 0.333f;
            m_state = 2;
        }
        break;

    case 2:
        Integrate(&m_height, &m_speed, -1.0f * (m_height - -100.0f * m_params.scaleY), 25.0f, dt);
        if (std::fabs(m_speed) < 0.001667f) {
            m_height = -100.0f * m_params.scaleY;
            m_state = 3;
        }
        break;

    case 4:
        ShowBreakEffect();
        Deactivate();
        Finish();
        return;
    }

    UpdateModelMatrix();
    ApplyScale();

    /* State 4 returned above; this test sees it only if the attack callback (OnHitBefore) sets
     * it during the two calls above, which is not known to happen. The original makes the test. */
    if (m_state != 4) {
        if (m_height < -370.0f * m_params.scaleY) {
            m_partScaleY = 1.0f;
        } else {
            float lowest = -370.0f * m_params.scaleY;

            m_partScaleY = 1.0f - (lowest - m_height) / lowest;
        }
        UpdatePartFrame();
    }
}

void ElecFireWall::UpdatePartFrame() {
    if (m_model != 0) {
        UnkPartFrameSearch search;

        /* The original stores 0 to both words (the constructor), then 1 to the id and 0 to the
         * frame again; without the second store to the frame the function is one word shorter. */
        search.id = 1;
        search.frame = 0;
        m_model->ForAllParts(fn_801F7778, &search);
        m_partFrame = search.frame;
        /* The original copies the frame's matrix before it tests whether a frame was found. */
        m_partMatrix = search.frame->modelling;

        if (m_partFrame != 0) {
            RwV3d scale = {1.0f, m_partScaleY, 1.0f};

            RwFrameScale(m_partFrame, &scale, rwCOMBINEREPLACE);
            RwFrameTransform(m_partFrame, &m_partMatrix, rwCOMBINEPOSTCONCAT);
        }
    }
}

void ElecFireWall::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    m_state = 0;
    m_height = m_params.initialY;
    UpdateModelMatrix();

    if (m_model != 0) {
        m_model->UpdateMotion();
        ApplyScale();
        m_model->DrawDebug();
        DrawDebugSphere(m_charInfo->m_position, g_defaultDebugColor, m_params.searchRange);
    }
}

void ElecFireWall::ApplyScale() {
    float scaledY = lbl_80583B68.y * m_params.scaleY;

    m_model->SetCollisionSize(0, -2, lbl_80583B68.x * m_params.scaleX, scaledY,
                              lbl_80583B68.z * m_params.scaleZ);

    Vector3 offset(0.0f, scaledY + m_height, 0.0f);

    m_model->SetCollisionOffset(0, &offset, -2);
}

bool ElecFireWall::IsCharInfoInRange() {
    boost::shared_ptr<CharInfo> nearest;

    nearest = PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

    if (nearest.get() != 0) {
        float rangeSquared = m_params.searchRange * m_params.searchRange;

        const Vector3 &offset = m_charInfo->m_position - nearest->m_position;
        return offset.LengthSquared() <= rangeSquared;
    }

    return false;
}

void ElecFireWall::Integrate(float *position, float *velocity, float acceleration, float drag,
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

void ElecFireWall::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
}

void ElecFireWall::UpdateModelMatrix() {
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

void ElecFireWall::OnHitBefore(AttackCallbackParam &param) {
    param.field_0x34 = m_charInfo->m_velocity;
    param.field_0x4C = param.field_0x34.Length();
    param.field_0x34.Normalize();

    if (param.field_0x4C == 0.0f) {
        Vector3 up(0.0f, 1.0f, 0.0f);

        param.field_0x34 = up;
        param.field_0x4C = 1.0f;
    }

    m_state = 4;
}

void ElecFireWall::OnHitAfter(AttackCallbackParam &param) {}

void ElecFireWall::ShowBreakEffect() {
    if (m_model != 0) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(3);

        if (partInfo != 0) {
            ResourceManager *resources = ResourceManager::Instance();
            UnkEffectParams_8015F0B8 parameters(m_charInfo, 0);

            parameters.field_0x34 = 1.3f;
            parameters.field_0x44 = static_cast<RpClump *>(
                resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.field_0x54 = 0;
            parameters.field_0x4C = 150;
            fn_8015D93C(&parameters);
        }
    }

    AudioManager::Instance()->Play(0x723E, 0, 0);
}

void ElecFireWall::Initialize() {
    RequestResource("FIREWALL.BIN", REQUEST_BIN);
}

void ElecFireWall::Finalize() {}

void ElecFireWall::Create(SetAdapter *owner) {
    new ElecFireWall(TaskManager::Instance()->GetTaskRoot(11), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "Scale X", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Scale Y", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Scale Z", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Initial Y", 0, 0, 0, -370.0f, -65536.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecFireWallGadgetTypeInfo = {
    "ELEC_FIREWALL",
    ElecFireWall::Initialize,
    ElecFireWall::Finalize,
    ElecFireWall::Create,
    0,
    0,
    0x7DF,
    1,
    0,
    10,
    s_paramInfo,
};
