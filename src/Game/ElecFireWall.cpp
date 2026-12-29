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
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PartFrameSearch.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include <cmath>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The part callback (name inferred; ElecCoreProgram's and ElecSecurityCode's have the same body):
 * stores the frame of the clump of the part whose id equals the searched id and stops the walk once
 * a frame is found. */
static GadgetModelPart *FindPartFrame(GadgetModelPart *part, void *userData) {
    PartFrameSearch *search = static_cast<PartFrameSearch *>(userData);

    if (search != 0 && part->clump != 0 && part->id == search->id) {
        search->frame = static_cast<RwFrame *>(part->clump->object.parent);
        if (search->frame != 0) {
            return 0;
        }
    }
    return part;
}

const char *ElecFireWall::s_name = "ElecFireWall";

/* Base collision size whose components ApplyScale multiplies by the "Scale" parameters before
 * passing them to m_model->SetCollisionSize (name inferred). */
static Vector3 s_baseCollisionSize(86.5f, 195.0f, 86.5f);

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
        attack->SetAttack(ATTACK_LEVEL_1, 1.0f, ATTACK_KIND_BODY,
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
        m_state = STATE_AT_REST;
    } else {
        m_state = STATE_WAITING;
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
    case STATE_WAITING:
        if (IsCharInfoInRange()) {
            m_state = STATE_RISING;
            AudioManager::Instance()->Play(SE_Z2061_BLOCK_APPEAR, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        break;

    case STATE_RISING:
        Accelerate(&m_height, &m_speed, 200.0f, 2000.0f, dt);
        if (m_height > -100.0f * m_params.scaleY) {
            m_height = -97.0f * m_params.scaleY;
            m_speed *= 0.333f;
            m_state = STATE_SETTLING;
        }
        break;

    case STATE_SETTLING:
        Integrate(&m_height, &m_speed, -1.0f * (m_height - -100.0f * m_params.scaleY), 25.0f, dt);
        if (std::fabs(m_speed) < 0.001667f) {
            m_height = -100.0f * m_params.scaleY;
            m_state = STATE_AT_REST;
        }
        break;

    case STATE_AT_REST:
        break;

    case STATE_BREAKING:
        ShowBreakEffect();
        Deactivate();
        Finish();
        return;
    }

    UpdateModelMatrix();
    ApplyScale();

    /* STATE_BREAKING returned above; this test sees it only if OnHitBefore sets it during the two
     * calls above, which is not known to happen. The original makes the test. */
    if (m_state != STATE_BREAKING) {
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
        PartFrameSearch search;

        /* The original stores 0 to both words (the constructor), then 1 to the id and 0 to the
         * frame again; without the second store to the frame the function is one word shorter. */
        search.id = 1;
        search.frame = 0;
        m_model->ForAllParts(FindPartFrame, &search);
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
    m_state = STATE_WAITING;
    m_height = m_params.initialY;
    UpdateModelMatrix();

    if (m_model != 0) {
        m_model->UpdateMotion();
        ApplyScale();
        m_model->DrawDebug();
        DrawDebugSphere(m_charInfo->m_position, m_params.searchRange, g_defaultDebugColor);
    }
}

void ElecFireWall::ApplyScale() {
    float scaledY = s_baseCollisionSize.y * m_params.scaleY;

    m_model->SetCollisionSize(0, s_baseCollisionSize.x * m_params.scaleX, scaledY,
                              s_baseCollisionSize.z * m_params.scaleZ, -2);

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
    param.m_direction = m_charInfo->m_velocity;
    param.m_speed = param.m_direction.Length();
    param.m_direction.Normalize();

    if (param.m_speed == 0.0f) {
        Vector3 up(0.0f, 1.0f, 0.0f);

        param.m_direction = up;
        param.m_speed = 1.0f;
    }

    m_state = STATE_BREAKING;
}

void ElecFireWall::OnHitAfter(AttackCallbackParam &param) {}

void ElecFireWall::ShowBreakEffect() {
    if (m_model != 0) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(3);

        if (partInfo != 0) {
            ResourceManager *resources = ResourceManager::Instance();
            EffectCrash3DRParams parameters(m_charInfo, 0);

            parameters.speed = 1.3f;
            parameters.clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.playsEffects = 0;
            parameters.time = 150;
            SetEffectCrash3D_R(&parameters);
        }
    }

    AudioManager::Instance()->Play(SE_Z2062_BLOCK_BREAK, 0, 0);
}

void ElecFireWall::Initialize() {
    RequestResource("FIREWALL.BIN", REQUEST_BIN);
}

void ElecFireWall::Finalize() {}

void ElecFireWall::Create(SetAdapter *owner) {
    new ElecFireWall(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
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
