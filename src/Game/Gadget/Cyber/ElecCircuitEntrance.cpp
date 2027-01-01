/* ElecCircuitEntrance (class name from RTTI): the entrance gadget of the electric circuit puzzle.
 * It watches collisions of its character info and, when a character touches it, sends that
 * character a command and sets a circuit state (behaviour inferred).
 * File name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to the collision object are boost::function objects built with
 * boost::bind(&ElecCircuitEntrance::method, this, _1); their manager, invoker and copy functions
 * come from the boost headers. */
#include <cmath>
#include "Game/Common/CharCommand.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Path/PathCtrl.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Player/PlayerPath.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Math/ScaledSinCos.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::CharaColliBase;

class ElecCircuitEntrance;

/* What OnHitChar receives (name inferred): the gadget's character info and the gadget itself. */
struct ElecCircuitEntranceHitContext {
    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ ElecCircuitEntrance *m_owner;
};
CHECK_SIZEOF(ElecCircuitEntranceHitContext, 0xC);

class ElecCircuitEntrance : public Gadget {
  public:
    ElecCircuitEntrance(Task *parent, SetAdapter *owner);
    virtual ~ElecCircuitEntrance();
    virtual void UpdateBody(float dt);
    virtual void UpdateDebug(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize and Finalize are empty; Create spawns the
     * entrance gadget under the Gadget root. */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and com id into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);

    /* The two collision callbacks, bound in the constructor (names inferred). */
    void OnCollision(ColliDetectArgs &args);
    void OnCollisionEnd(ColliDetectArgs &args);
    /* Calls m_charCollision's DrawDebug, then draws a debug capsule of half length 10 and radius
     * 3.75 whose centre lies 10 units behind the entrance (name inferred). */
    void DrawDebug();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x3C */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* Last qualifying player stored when touching the entrance while already in an electric
     * circuit (name inferred): OnHitChar ignores the currently stored player, overwrites it when
     * another qualifying player hits, and OnCollisionEnd clears the last live pointer. */
    /* 0x44 */ boost::weak_ptr<CharInfo> m_ignoredPlayer;
    /* 0x4C */ u32 field_0x4C;
};
CHECK_SIZEOF(ElecCircuitEntrance, 0x50);

/* The rotation of the collision cylinder: a quarter turn about x, which stands it upright (name
 * inferred). */
static const Angle3 s_colliRotation(0.5f * g_pi, 0.0f, 0.0f);

const char *ElecCircuitEntrance::s_name = "ElecCircuitEntrance";

/* The touch of a player itself (ID_PLAYER), not of its option or vehicle (name inferred). A player
 * that m_ignoredPlayer holds is ignored, and one that is in an electric circuit is only stored
 * there. Any other player is sent into the circuit along the path nearest to the gadget
 * (Player::ElectricCircuitCommand), and the switch of the gadget's com id is turned on; without a
 * path nothing happens. */
static void OnHitChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    ElecCircuitEntranceHitContext *context = static_cast<ElecCircuitEntranceHitContext *>(arg);

    if (hit && context && hit->GetId() == CharInfo::ID_PLAYER) {
        if (!context->m_owner->m_ignoredPlayer.expired()) {
            boost::shared_ptr<CharInfo> current(context->m_owner->m_ignoredPlayer);

            if (current == hit) {
                return;
            }
        }

        if (IsPlayerInElectricCircuit(hit)) {
            context->m_owner->m_ignoredPlayer = hit;
            return;
        }

        SonicteamUSA::System::PathCtrl pathCtrl;
        PathDirection direction;

        Vector3 forward = g_zeroVector;
        ScaledSinCos(&forward.x, &forward.z, context->m_owner->m_charInfo->m_rotation.y, -1.0f);

        if (PathManager::Instance()->FindNearestPath(&pathCtrl,
                                                     &context->m_owner->m_charInfo->m_position,
                                                     0.0f, &forward, &direction, 0, 0)) {
            Player::Path path(boost::weak_ptr<CharInfo>(hit), &pathCtrl, direction);
            Player::ElectricCircuitCommand *command =
                new Player::ElectricCircuitCommand(path, 4, false);

            hit->ReceiveCommand(command);

            if (SwitchManager::Instance()->GetState(context->m_owner->m_comId) != 1) {
                SwitchManager::Instance()->SetState(context->m_owner->m_comId, 1);
            }
        }
    }
}

ElecCircuitEntrance::ElecCircuitEntrance(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ELEC_ACCESS_PANEL, CharInfo::CATEGORY_GADGET,
                                      "ElecCircuitEntrance");

    boost::shared_ptr<CharaColliBase> colli =
        CharaColliManagerSingleton::Instance()->CreateCylinder(
            m_charInfo, 7.5f, 20.0f, 0x40000, CULLING_GROUP_TRIGGER, 0, g_zeroVector,
            s_colliRotation, ROTATE_ORDER_XYZ);
    m_charCollision = CreateGadgetCharCollision(colli);

    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&ElecCircuitEntrance::OnCollision, this, _1));
    m_charCollision->m_collisionEndCallback =
        GadgetColliDetectCallback(boost::bind(&ElecCircuitEntrance::OnCollisionEnd, this, _1));

    m_charCollision->EnableCollisionCallbacks();
    CopyFromOwner(m_owner);
}

ElecCircuitEntrance::~ElecCircuitEntrance() {}

void ElecCircuitEntrance::UpdateBody(float dt) {
    m_charCollision->Update(dt);
}

void ElecCircuitEntrance::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
}

void ElecCircuitEntrance::UpdateDebug(float) {
    DrawDebug();
}

void ElecCircuitEntrance::DrawDebug() {
    if (m_charCollision) {
        m_charCollision->DrawDebug();

        Vector3 position = g_zeroVector;
        ScaledSinCos(&position.x, &position.z, m_charInfo->m_rotation.y, -10.0f);
        position += m_charInfo->m_position;

        DrawDebugCapsule(position, 10.0f, 3.75f, Angle3(0.0f, m_charInfo->m_rotation.y, 0.0f),
                         ROTATE_ORDER_XYZ);
    }
}

void ElecCircuitEntrance::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
}

void ElecCircuitEntrance::OnCollision(ColliDetectArgs &args) {
    ElecCircuitEntranceHitContext context;

    context.m_charInfo = m_charInfo;
    context.m_owner = this;
    ForEachPlayerHit(args, OnHitChar, &context);
}

void ElecCircuitEntrance::OnCollisionEnd(ColliDetectArgs &args) {
    if (!m_ignoredPlayer.expired()) {
        boost::shared_ptr<CharInfo> current(m_ignoredPlayer);

        if (current) {
            m_ignoredPlayer.reset();
        }
    }
}

void ElecCircuitEntrance::Initialize() {}

void ElecCircuitEntrance::Finalize() {}

void ElecCircuitEntrance::Create(SetAdapter *owner) {
    new ElecCircuitEntrance(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_elecCircuitEntranceGadgetTypeInfo = {
    "ELEC_ENTRANCE",
    ElecCircuitEntrance::Initialize,
    ElecCircuitEntrance::Finalize,
    ElecCircuitEntrance::Create,
    0,
    0,
    0x7E0,
    1,
    0,
    10,
    0,
};
