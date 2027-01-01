/* ElecSmallCube (class name from RTTI); original filename unknown. */
#include "Game/Gadget/Cyber/ElecSmallCube.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Math/Random.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"

using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *ElecSmallCube::s_name = "ElecSmallCube";

ElecSmallCube::ElecSmallCube(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_CIRCUIT, CharInfo::CATEGORY_GADGET, "ElecSmallCube");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "SMALLROLLCUBE.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", m_charInfo);
    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->SetDamageCallback(ATTACK_LEVEL_1,
                                  AttackCallback(boost::bind(&ElecSmallCube::OnDamage, this, _1)));
    }

    CopyFromOwner(m_owner);
    switch (RandomInt(3)) {
    case 0:
        m_charInfo->m_rotateOrder = ROTATE_ORDER_XYZ;
        break;
    case 1:
        m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;
        break;
    case 2:
        m_charInfo->m_rotateOrder = ROTATE_ORDER_ZXY;
        break;
    }

    m_state = STATE_IDLE;
    m_timer = 0.0f;
    m_rotationFrom.x = RandomRange(-g_pi, g_pi);
    m_rotationFrom.y = RandomRange(-g_pi, g_pi);
    m_rotationFrom.z = RandomRange(-g_pi, g_pi);
    PickNextRotation();
    UpdateModelMatrix();
}

ElecSmallCube::~ElecSmallCube() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void ElecSmallCube::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    switch (m_state) {
    case STATE_IDLE:
        UpdateRotation(dt);
        break;
    case STATE_BREAKING:
        StartCrashEffect();
        Deactivate();
        Finish();
        return;
    }
    UpdateModelMatrix();
}

void ElecSmallCube::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void ElecSmallCube::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void ElecSmallCube::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;
        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        RotateMatrix(&matrix, &m_charInfo->m_rotation, m_charInfo->m_rotateOrder);
        m_model->SetMatrix(&matrix);
    }
}

void ElecSmallCube::UpdateRotation(float dt) {
    float t;
    m_timer += dt;
    if (m_timer < 0.25f) {
        t = 0.75f * (m_timer / 0.25f);
    } else {
        t = 0.25f * ((m_timer - 0.25f) / 0.85f) + 0.75f;
        if (t > 1.0f) {
            t = 1.0f;
        }
    }

    m_charInfo->m_rotation.x = InterDivPosF(m_rotationFrom.x, m_rotationTo.x, t, 1.0f - t);
    m_charInfo->m_rotation.y = InterDivPosF(m_rotationFrom.y, m_rotationTo.y, t, 1.0f - t);
    m_charInfo->m_rotation.z = InterDivPosF(m_rotationFrom.z, m_rotationTo.z, t, 1.0f - t);

    if (m_timer > 1.1f) {
        m_timer = 0.0f;
        m_rotationFrom = m_rotationTo;
        PickNextRotation();
    }
}

/* Picks the next target rotation, for the constructor and UpdateRotation (name inferred). The
 * compiler expands it there; the North American Xbox release has it as a function of its own
 * (0x204800). Its place here is inferred from the order of the float literals: before
 * UpdateRotation, or marked inline, eight of them move. */
void ElecSmallCube::PickNextRotation() {
    m_rotationTo.x = RandomRange(0.1f * -g_pi, 0.1f * g_pi);
    m_rotationTo.y = RandomRange(0.1f * -g_pi, 0.1f * g_pi);
    m_rotationTo.z = RandomRange(0.1f * -g_pi, 0.1f * g_pi);
    switch (RandomInt(3)) {
    case 0:
        m_rotationTo.x += m_rotationTo.x < 0.0f ? 0.66667f * -g_pi : 0.66667f * g_pi;
        break;
    case 1:
        m_rotationTo.y += m_rotationTo.y < 0.0f ? 0.66667f * -g_pi : 0.66667f * g_pi;
        break;
    case 2:
        m_rotationTo.z += m_rotationTo.z < 0.0f ? 0.66667f * -g_pi : 0.66667f * g_pi;
        break;
    }
    m_rotationTo.x += m_rotationFrom.x;
    m_rotationTo.y += m_rotationFrom.y;
    m_rotationTo.z += m_rotationFrom.z;
}

void ElecSmallCube::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DESTROYED;
    m_state = STATE_BREAKING;
}

void ElecSmallCube::StartCrashEffect() {
    if (m_model) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(1);
        if (partInfo) {
            ResourceManager *resources = ResourceManager::Instance();
            EffectCrash3DRParams parameters(m_charInfo, 0);
            parameters.speed = 1.5f;
            parameters.clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.playsEffects = 0;
            parameters.time = 150;
            SetEffectCrash3D_R(&parameters);
        }
    }
}

void ElecSmallCube::Initialize() {
    RequestResource("SMALLROLLCUBE.BIN", REQUEST_BIN);
}

void ElecSmallCube::Finalize() {}

void ElecSmallCube::Create(SetAdapter *owner) {
    new ElecSmallCube(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_elecSmallCubeGadgetTypeInfo = {
    "ELEC_SMALLCUBE",
    ElecSmallCube::Initialize,
    ElecSmallCube::Finalize,
    ElecSmallCube::Create,
    0,
    0,
    0x7E4,
    1,
    0,
    10,
    0,
};
