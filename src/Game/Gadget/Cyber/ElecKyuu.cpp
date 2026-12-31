/* ElecKyuu (class name from RTTI; the gadget's descriptor is "ELEC_KYUU"): a gadget of the electric
 * circuit area. It loads the clump of DE0403KYUU1.DFF, turns about its y axis and, through the
 * callback it hands to a draw layer, draws that clump 16 times around its y axis when it is in
 * view. It also creates a collision sphere around its character info (behaviour inferred). File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget/Cyber/ElecKyuu.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "rw/rpworld.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;

const char *ElecKyuu::s_name = "ElecKyuu";

ElecKyuu::ElecKyuu(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_CIRCUIT, CharInfo::CATEGORY_GADGET, "ElecKyuu");
    m_clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "DE0403KYUU1.DFF"));
    m_layer =
        CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq), "ElecKyuu");
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&ElecKyuu::OnDraw, this, _1));

    boost::shared_ptr<CharaColliBase> colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, 302.5f, 0x20202, CULLING_GROUP_TRIGGER, 0, g_zeroVector);
    m_charCollision = CreateGadgetCharCollision(colli);
    CopyFromOwner(m_owner);
}

ElecKyuu::~ElecKyuu() {}

void ElecKyuu::OnDraw(RednerDrawArgs &args) {
    RwV3d position = {m_charInfo->m_position.x, m_charInfo->m_position.y, m_charInfo->m_position.z};
    RwSphere sphere;

    sphere.radius = 302.5f;
    sphere.center = position;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);
        float angleStep = 2.0f * g_pi / 16.0f;

        for (int i = 0; i < 16; i++) {
            RotateY(frame, rwCOMBINEREPLACE, i * angleStep + m_charInfo->m_rotation.y);
            RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
            RpClumpRender(m_clump);
        }
    }
}

void ElecKyuu::UpdateBody(float dt) {
    Rotate(dt);
}

void ElecKyuu::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
}

void ElecKyuu::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void ElecKyuu::Rotate(float dt) {
    m_charInfo->m_rotation.y += dt * (2.0f * g_pi / 3.0f);
}

void ElecKyuu::Initialize() {
    RequestResource("DE0403KYUU1.DFF", REQUEST_FILE);
}

void ElecKyuu::Finalize() {}

void ElecKyuu::Create(SetAdapter *owner) {
    new ElecKyuu(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_elecKyuuGadgetTypeInfo = {
    "ELEC_KYUU", ElecKyuu::Initialize, ElecKyuu::Finalize, ElecKyuu::Create, 0, 0, 0x84A, 1, 0, 10,
    0,
};
