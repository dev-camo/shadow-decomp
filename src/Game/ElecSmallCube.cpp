/* ElecSmallCube (class name from RTTI); original filename unknown. */
#include "Game/ElecSmallCube.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkEffectParams_8015F0B8.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/SharedConstants.h"
#include "Game/fn_8040_random.h"
#include "Game/ResourceRequest.h"
#include "Game/TaskManager.h"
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
        attack->fn_80096B64(1, AttackCallback(boost::bind(&ElecSmallCube::OnAttack, this, _1)));
    }

    CopyFromOwner(m_owner);
    switch (fn_8040EA90(3)) {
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

    field_0x3C = 0;
    m_timer = 0.0f;
    m_rotationFrom.x = fn_8040EC80(-lbl_805FAD38, lbl_805FAD38);
    m_rotationFrom.y = fn_8040EC80(-lbl_805FAD38, lbl_805FAD38);
    m_rotationFrom.z = fn_8040EC80(-lbl_805FAD38, lbl_805FAD38);
    PickNextRotation();
    UpdateModelMatrix();
}

ElecSmallCube::~ElecSmallCube() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void ElecSmallCube::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }
    switch (field_0x3C) {
    case 0:
        UpdateRotation(dt);
        break;
    case 1:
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
    if (m_model != 0) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void ElecSmallCube::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void ElecSmallCube::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;
        matrix = lbl_805E0720;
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

    m_charInfo->m_rotation.x = InterpolateByRatio(m_rotationFrom.x, m_rotationTo.x, t, 1.0f - t);
    m_charInfo->m_rotation.y = InterpolateByRatio(m_rotationFrom.y, m_rotationTo.y, t, 1.0f - t);
    m_charInfo->m_rotation.z = InterpolateByRatio(m_rotationFrom.z, m_rotationTo.z, t, 1.0f - t);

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
    m_rotationTo.x = fn_8040EC80(0.1f * -lbl_805FAD38, 0.1f * lbl_805FAD38);
    m_rotationTo.y = fn_8040EC80(0.1f * -lbl_805FAD38, 0.1f * lbl_805FAD38);
    m_rotationTo.z = fn_8040EC80(0.1f * -lbl_805FAD38, 0.1f * lbl_805FAD38);
    switch (fn_8040EA90(3)) {
    case 0:
        m_rotationTo.x +=
            m_rotationTo.x < 0.0f ? 0.66667f * -lbl_805FAD38 : 0.66667f * lbl_805FAD38;
        break;
    case 1:
        m_rotationTo.y +=
            m_rotationTo.y < 0.0f ? 0.66667f * -lbl_805FAD38 : 0.66667f * lbl_805FAD38;
        break;
    case 2:
        m_rotationTo.z +=
            m_rotationTo.z < 0.0f ? 0.66667f * -lbl_805FAD38 : 0.66667f * lbl_805FAD38;
        break;
    }
    m_rotationTo.x += m_rotationFrom.x;
    m_rotationTo.y += m_rotationFrom.y;
    m_rotationTo.z += m_rotationFrom.z;
}

void ElecSmallCube::OnAttack(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.field_0x54 = 3;
    field_0x3C = 1;
}

void ElecSmallCube::StartCrashEffect() {
    if (m_model != 0) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(1);
        if (partInfo != 0) {
            ResourceManager *resources = ResourceManager::Instance();
            UnkEffectParams_8015F0B8 parameters(m_charInfo, 0);
            parameters.field_0x34 = 1.5f;
            parameters.field_0x44 = static_cast<RpClump *>(
                resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.field_0x54 = 0;
            parameters.field_0x4C = 150;
            fn_8015D93C(&parameters);
        }
    }
}

void ElecSmallCube::Initialize() {
    RequestResource("SMALLROLLCUBE.BIN", REQUEST_BIN);
}

void ElecSmallCube::Finalize() {}

void ElecSmallCube::Create(SetAdapter *owner) {
    new ElecSmallCube(TaskManager::Instance()->GetTaskRoot(11), owner);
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
