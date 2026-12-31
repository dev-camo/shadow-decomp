/* The DarkSpinEntrance gadget (class described in DarkSpinEntrance.h). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Gadget/Common/DarkSpinEntrance.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The rotation of the collision cylinder: a quarter turn about x, which stands it upright (name
 * inferred). */
static const Angle3 s_colliRotation(0.5f * g_pi, 0.0f, 0.0f);

const char *DarkSpinEntrance::s_name = "DarkSpinEntrance";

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

    boost::shared_ptr<CharaColliBase> colli =
        CharaColliManagerSingleton::Instance()->CreateCylinder(
            m_charInfo, 2.5f, m_radius, 0x40000, CULLING_GROUP_TRIGGER, 0, g_zeroVector,
            s_colliRotation, ROTATE_ORDER_XYZ);
    m_charCollision = CreateGadgetCharCollision(colli);
    m_charCollision->EnableCollisionCallbacks();
    ReadOwner(m_owner);
}

DarkSpinEntrance::~DarkSpinEntrance() {}

void DarkSpinEntrance::UpdateBody(float dt) {
    m_charCollision->Update(dt);
}

void DarkSpinEntrance::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateColli();
}

void DarkSpinEntrance::UpdateDebug(float) {
    DrawDebug();
}

void DarkSpinEntrance::UpdateColli() {
    m_charCollision->m_colli->SetSize(m_radius, 0.0f, 2.5f, -2);
}

void DarkSpinEntrance::DrawDebug() {
    if (m_charCollision) {
        m_charCollision->DrawDebug();

        Matrix34 matrix(Matrix34::Translation(m_charInfo->m_position));
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);

        Vector3 position = matrix.TransformPoint(Vector3(0.0f, 0.0f, 0.5f * -m_radius));
        DrawDebugCapsule(position, 0.5f * m_radius, 1.25f, m_charInfo->m_rotation,
                         ROTATE_ORDER_ZXY);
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
    new DarkSpinEntrance(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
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
