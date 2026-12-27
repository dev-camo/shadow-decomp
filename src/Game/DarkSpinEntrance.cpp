/* The DarkSpinEntrance gadget (class described in Game/DarkSpinEntrance.h). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/DarkSpinEntrance.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SharedConstants.h"
#include "Game/CharaColliManager.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;

const char *DarkSpinEntrance::s_name = "DarkSpinEntrance";

/* The rotation of the probe's cylinder: a quarter turn about x, which stands it upright (name
 * inferred). */
static UnkRotation3 s_probeRotation(0.5f * g_pi, 0.0f, 0.0f);

DarkSpinEntrance::DarkSpinEntrance(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_radius, sizeof(m_radius));

    /* The original calls CreateGadgetCharInfo twice with the same arguments. It keeps the first
     * result in this local until the constructor returns, and nothing reads it. */
    boost::shared_ptr<GadgetCharInfo> charInfo = CreateGadgetCharInfo(
        CharInfo::ID_DARK_SPIN_ENTRANCE, CharInfo::CATEGORY_GADGET, "DarkSpinEntrance");
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_DARK_SPIN_ENTRANCE, CharInfo::CATEGORY_GADGET,
                                      "DarkSpinEntrance");
    m_charInfo->m_rotateOrder = ROTATE_ORDER_ZXY;

    boost::shared_ptr<CharaColliBase> probe =
        CharaColliManagerSingleton::Instance()->CreateCylinder(m_charInfo, 2.5f, m_radius, 0x40000,
                                                               10, 0, g_zeroVector, s_probeRotation,
                                                               ROTATE_ORDER_XYZ);
    m_charCollision = CreateGadgetCharCollision(probe);
    m_charCollision->EnableCollisionCallbacks();
    ReadOwner(m_owner);
}

DarkSpinEntrance::~DarkSpinEntrance() {}

void DarkSpinEntrance::UpdateBody(float dt) {
    m_charCollision->Update(dt);
}

void DarkSpinEntrance::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateProbe();
}

void DarkSpinEntrance::UpdateDebug(float) {
    DrawDebug();
}

void DarkSpinEntrance::UpdateProbe() {
    m_charCollision->m_probe->SetSize(m_radius, -2, 0.0f, 2.5f);
}

void DarkSpinEntrance::DrawDebug() {
    if (m_charCollision.get() != 0) {
        m_charCollision->DrawDebug();

        Matrix34 matrix(Matrix34::Translation(m_charInfo->m_position));
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);

        Vector3 position = matrix * Vector3(0.0f, 0.0f, 0.5f * -m_radius);
        DrawDebugCapsule(position, m_charInfo->m_rotation, ROTATE_ORDER_ZXY, 0.5f * m_radius,
                         1.25f);
    }
}

void DarkSpinEntrance::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_radius, sizeof(m_radius));
}

void DarkSpinEntrance::Initialize() {}

void DarkSpinEntrance::Finalize() {}

void DarkSpinEntrance::Create(SetAdapter *owner) {
    new DarkSpinEntrance(TaskManager::Instance()->GetTaskRoot(11), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "radius", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_darkSpinEntranceGadgetTypeInfo = {
    "DARKSPINENTRANCE",
    DarkSpinEntrance::Initialize,
    DarkSpinEntrance::Finalize,
    DarkSpinEntrance::Create,
    0,
    0,
    0x61,
    1,
    0,
    10,
    s_paramInfo,
};
