/* GravityChangeCollision (class name from RTTI): a gadget with a box-shaped collision object
 * (parameters SIZE X m, SIZE Y m and SIZE Z m, and GRAVITY) that sets the stage's gravity direction
 * to the index in GRAVITY when a character touches the box (behaviour inferred), and then finishes.
 * File name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/System/BitSet.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Stage/StageGravity.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The gadget parameters in the order of the descriptor's table below. CopyFromOwner converts the
 * three sizes from metres to the game's units and halves them after reading them, so from then on
 * they hold the half extents of the box. */
struct GravityChangeCollisionParams {
    GravityChangeCollisionParams() : sizeX(10.0f), sizeY(10.0f), sizeZ(10.0f), gravity(0) {}

    /* 0x0 */ float sizeX; /* SIZE X m */
    /* 0x4 */ float sizeY; /* SIZE Y m */
    /* 0x8 */ float sizeZ; /* SIZE Z m */
    /* 0xC */ s32 gravity; /* GRAVITY: the index of the gravity direction to set */
};
CHECK_SIZEOF(GravityChangeCollisionParams, 0x10);

class GravityChangeCollision : public Gadget {
  public:
    /* m_hitFlags bits (name inferred from UpdateBody). */
    enum Flag {
        /* Set by UpdateBody when a player touches the box, and cleared in the same update. */
        FLAG_TOUCHED = 0
    };

    GravityChangeCollision(Task *parent, SetAdapter *owner);
    virtual ~GravityChangeCollision();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize and Finalize set up and tear down the gravity
     * state (CreateStageGravityState / DestroyStageGravityState); Create spawns the gadget under
     * the Gadget root. */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and parameters into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);

    static const char *s_name;

    /* 0x30 */ GravityChangeCollisionParams m_params;
    /* 0x40 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x48 */ boost::shared_ptr<CharaColliBase> m_colli;
    /* 0x50 */ BitSet32 m_hitFlags; /* Flag bits */
    /* 0x54 */ u32 field_0x54;
};
CHECK_SIZEOF(GravityChangeCollision, 0x58);

const char *GravityChangeCollision::s_name = "GravityChangeCollision";

GravityChangeCollision::GravityChangeCollision(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_hitFlags(0) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_GRAVITY_CHANGE_COLLISION, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);

    Vector3 halfExtents(m_params.sizeX, m_params.sizeY, m_params.sizeZ);

    m_colli = CharaColliManagerSingleton::Instance()->CreateBox(
        m_charInfo, halfExtents, 0x140100, CULLING_GROUP_GADGET, 0, g_zeroVector, g_zeroRotation,
        ROTATE_ORDER_XYZ);
}

GravityChangeCollision::~GravityChangeCollision() {}

void GravityChangeCollision::Initialize() {
    CreateStageGravityState();
}

void GravityChangeCollision::Finalize() {
    DestroyStageGravityState();
}

void GravityChangeCollision::Create(SetAdapter *owner) {
    new GravityChangeCollision(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void GravityChangeCollision::UpdateBody(float dt) {
    if (IsTouchedByPlayerCharacter(m_colli->GetHits())) {
        m_hitFlags.Set(FLAG_TOUCHED);
    }
    if (m_hitFlags.Test(FLAG_TOUCHED)) {
        if (m_params.gravity != GetStageGravityDirection()) {
            SetStageGravityDirection(m_params.gravity);
        }
        m_hitFlags.Reset(FLAG_TOUCHED);
        m_owner->DeactivateUntilOutOfRange();
        Finish();
    }
}

void GravityChangeCollision::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    if (m_colli) {
        m_colli->SetSize(m_params.sizeX, m_params.sizeY, m_params.sizeZ, -2);
        m_colli->DrawDebug();
    }

    /* Draws a debug line from the character info's position to the point 50 times the gravity
     * table's vector for the GRAVITY index away in the opposite direction. */

    Vector3 direction = *Gravity::Utility::GetVector(m_params.gravity);
    direction *= -50.0f;
    Line segment(m_charInfo->m_position, m_charInfo->m_position + direction);

    DrawDebugLine(segment, 1.0f, ColorARGB(0xC0, 0xFF, 0xFF, 0));
}

void GravityChangeCollision::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_params.sizeX = 0.5f * MetersToUnits(m_params.sizeX);
    m_params.sizeY = 0.5f * MetersToUnits(m_params.sizeY);
    m_params.sizeZ = 0.5f * MetersToUnits(m_params.sizeZ);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "SIZE X m", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SIZE Y m", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SIZE Z m", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "GRAVITY", 0, 0, 5, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_gravityChangeCollisionGadgetTypeInfo = {
    "GravityChangeCollision",
    GravityChangeCollision::Initialize,
    GravityChangeCollision::Finalize,
    GravityChangeCollision::Create,
    0,
    0,
    0x14B6,
    1,
    0,
    10,
    s_paramInfo,
};
