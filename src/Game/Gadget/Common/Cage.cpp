/* The Cage gadget (behaviour in the class comment). File name inferred from the class. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&Cage::OnCollision, this, _1); its manager, invoker and copy functions come from the
 * boost headers. */
#include "Game/Gadget/Common/Cage.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"

/* The size of the loaded entry's collision, before the constructor and ResetFromOwner multiply it
 * by the scale parameters (name inferred). */
static const Vector3 s_size(10.0f, 12.5f, 10.0f);

/* The same for the collision of the open cage, which the update creates once the switch is on:
 * "bk_open" for entry 0 and "gun_open" for entry 1 (name inferred). */
static const Vector3 s_openSizes[2] = {Vector3(10.0f, 4.0f, 10.0f), Vector3(10.0f, 3.0f, 10.0f)};

/* What BindOrRelease needs (name inferred): the cage's character info and which command to send. */
struct CageHitContext {
    /* The values of m_command (names inferred): a BindCommand or a ReleaseCommand. */
    enum Command { COMMAND_BIND = 0, COMMAND_RELEASE = 1 };

    CageHitContext() : m_command(COMMAND_BIND) {}

    /* 0x0 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x8 */ s32 m_command; /* Command */
};
CHECK_SIZEOF(CageHitContext, 0xC);

/* Sends a gadget that touches the cage a BindCommand or a ReleaseCommand, as the context says, with
 * the cage's character info (name inferred). */
static void BindOrRelease(boost::shared_ptr<CharInfo> hit, void *arg) {
    CageHitContext *context = static_cast<CageHitContext *>(arg);

    if (context) {
        if (context->m_command == CageHitContext::COMMAND_BIND) {
            hit->ReceiveCommand(new BindCommand(boost::weak_ptr<CharInfo>(context->m_charInfo)));
        } else if (context->m_command == CageHitContext::COMMAND_RELEASE) {
            hit->ReceiveCommand(new ReleaseCommand(boost::weak_ptr<CharInfo>(context->m_charInfo)));
        }
    }
}

/* Multiplies the atomic's bounding sphere radius by the float that data points to, after updating
 * the sphere when the atomic's interpolator marks it dirty; does nothing when atomic or data is
 * null. Returns atomic, so the walk goes on (name inferred). */
static RpAtomic *ScaleAtomicBoundingSphere(RpAtomic *atomic, void *data) {
    if (atomic && data) {
        RpAtomicGetBoundingSphere(atomic)->radius *= *static_cast<float *>(data);
    }
    return atomic;
}

/* Passes each atomic of the part's clump to ScaleAtomicBoundingSphere with data; returns part, so
 * the walk goes on (name inferred). */
static GadgetModelPart *ScalePartBoundingSpheres(GadgetModelPart *part, void *data) {
    RpClumpForAllAtomics(part->clump, ScaleAtomicBoundingSphere, data);
    return part;
}

namespace Cage {

const char *Cage::s_name = "Cage";

Cage::Cage(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CAGE, CharInfo::CATEGORY_GADGET, "Cage");
    CopyFromOwner(m_owner);
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "CASE.BIN");
    m_loadedModel = m_params.model;
    m_model->CreateModel(m_loadedModel, 0);
    m_model->EnableCollisionSetting(m_loadedModel, m_charInfo);
    m_model->m_collisionCallback = ColliDetectCallback(boost::bind(&Cage::OnCollision, this, _1));
    m_model->SetupMotion(m_loadedModel);
    m_model->EnableMotionYMove();

    /* The same steps as in ResetFromOwner. */
    float scaledY = s_size.y * m_params.scaleY;

    m_model->SetCollisionSize(m_loadedModel, s_size.x * m_params.scaleX, scaledY,
                              s_size.z * m_params.scaleZ, -2);

    Vector3 offset(0.0f, scaledY, 0.0f);

    m_model->SetCollisionOffset(m_loadedModel, &offset, -2);
    ScaleBoundingSpheres();
    UpdateModelMatrix();
}

Cage::~Cage() {}

void Cage::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_CLOSED:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_OPEN;

            if (m_model) {
                m_model->RequestMotion(m_loadedModel);
                m_model->DisableAllCollisionSettings();

                /* The ids of "bk_open" and "gun_open". */
                int openCollisionId = m_loadedModel + 2;

                m_model->EnableCollisionSetting(openCollisionId, m_charInfo);

                float scaledY = m_params.scaleY * s_openSizes[m_loadedModel].y;

                m_model->SetCollisionSize(openCollisionId,
                                          m_params.scaleX * s_openSizes[m_loadedModel].x, scaledY,
                                          m_params.scaleZ * s_openSizes[m_loadedModel].z, -2);

                Vector3 offset(0.0f, scaledY, 0.0f);

                m_model->SetCollisionOffset(openCollisionId, &offset, -2);
            }

            switch (m_params.model) {
            case CageParams::MODEL_BK:
                AudioManager::Instance()->Play(SE_CN02_BKCAGE, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                break;
            case CageParams::MODEL_GUN:
                AudioManager::Instance()->Play(SE_CN01_GUNCAGE, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                break;
            }
        }
        break;
    case STATE_UNUSED_1:
    case STATE_OPEN:
    case STATE_UNUSED_3:
        break;
    }

    UpdateModelMatrix();
}

void Cage::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();

        if (m_params.model != m_loadedModel) {
            m_model->DisableAllCollisionSettings();
            m_model->ReleaseAllMotions();
            m_model->DeleteAllModels();
            m_loadedModel = m_params.model;
            m_model->CreateModel(m_loadedModel, 0);
            m_model->EnableCollisionSetting(m_loadedModel, m_charInfo);
            m_model->SetupMotion(m_loadedModel);
            m_model->EnableMotionYMove();
            m_params.model = m_loadedModel;
            owner->SetParams(&m_params, sizeof(m_params));
        }

        /* The constructor's size block (see the note there). */
        float scaledY = s_size.y * m_params.scaleY;

        m_model->SetCollisionSize(m_loadedModel, s_size.x * m_params.scaleX, scaledY,
                                  s_size.z * m_params.scaleZ, -2);

        Vector3 offset(0.0f, scaledY, 0.0f);

        m_model->SetCollisionOffset(m_loadedModel, &offset, -2);
        ScaleBoundingSpheres();
        m_model->DrawDebug();
    }
}

void Cage::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_CLOSED;
}

void Cage::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix.Scale(Vector3(m_params.scaleX, m_params.scaleY, m_params.scaleZ));
        m_model->SetMatrix(&matrix);
    }
}

/* The original builds a context and calls ForEachHitOfCategory separately in each branch (two stack
 * contexts, two calls); one shared context compiles 15 words shorter. */
void Cage::OnCollision(ColliDetectArgs &args) {
    if (SwitchManager::Instance()->GetState(m_comId) != 1) {
        CageHitContext context;

        context.m_charInfo = m_charInfo;
        ForEachHitOfCategory(args, BindOrRelease, &context, CharInfo::CATEGORY_GADGET);
    } else {
        CageHitContext context;

        context.m_charInfo = m_charInfo;
        context.m_command = CageHitContext::COMMAND_RELEASE;
        ForEachHitOfCategory(args, BindOrRelease, &context, CharInfo::CATEGORY_GADGET);
    }
}

void Cage::ScaleBoundingSpheres() {
    if (m_model) {
        float scale = m_params.scaleX;

        if (scale < m_params.scaleY) {
            scale = m_params.scaleY;
        }
        if (scale < m_params.scaleZ) {
            scale = m_params.scaleZ;
        }

        m_model->ForAllParts(ScalePartBoundingSpheres, &scale);
    }
}

} // namespace Cage

void Cage::Cage::Initialize() {
    RequestResource("CASE.BIN", REQUEST_BIN);
}

void Cage::Cage::Finalize() {}

void Cage::Cage::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new Cage(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale X", 0, 0, 0, 1.0f, 1.0f, 10.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Y", 0, 0, 0, 1.0f, 1.0f, 10.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Z", 0, 0, 0, 1.0f, 1.0f, 10.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_cageGadgetTypeInfo = {
    "CAGE",
    Cage::Cage::Initialize,
    Cage::Cage::Finalize,
    Cage::Cage::Create,
    0,
    0,
    7,
    1,
    0,
    10,
    s_paramInfo,
};
