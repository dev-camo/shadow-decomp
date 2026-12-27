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
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h
 * (alphabetical order would reverse them). */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharCommand.h"
#include "Game/GadgetCallback.h"
#include "Game/PlayerCommands.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PathCtrl.h"
#include "Game/PlayerUtility.h"
#include "Game/SharedConstants.h"
#include "Game/GadgetCharCollision.h"
#include "Game/PlayerPath.h"
#include "Game/SwitchManager.h"
#include "Game/CharaColliManager.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/fn_801F8040.h"
#include "Game/TaskManager.h"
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
     * entrance gadget under task root 11. */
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
    /* 0x44 */ boost::weak_ptr<CharInfo> field_0x44;
    /* 0x4C */ u32 field_0x4C;
};
CHECK_SIZEOF(ElecCircuitEntrance, 0x50);

const char *ElecCircuitEntrance::s_name = "ElecCircuitEntrance";

/* The rotation of the probe's cylinder: a quarter turn about x, which stands it upright (name
 * inferred). */
static UnkRotation3 s_probeRotation(0.5f * g_pi, 0.0f, 0.0f);

/* The touch of a player itself (ID_PLAYER), not of its option or vehicle (name inferred). A player
 * that field_0x44 holds is ignored, and one that is in an electric circuit is only stored there.
 * Any other player is sent into the circuit along the path nearest to the gadget
 * (Player::ElectricCircuitCommand), and the switch of the gadget's com id is turned on; without a
 * path nothing happens. */
static void OnHitChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    ElecCircuitEntranceHitContext *context = static_cast<ElecCircuitEntranceHitContext *>(arg);

    if (hit.get() != 0 && context != 0 && hit->GetId() == CharInfo::ID_PLAYER) {
        if (!context->m_owner->field_0x44.expired()) {
            boost::shared_ptr<CharInfo> current(context->m_owner->field_0x44);

            if (current == hit) {
                return;
            }
        }

        if (IsPlayerInElectricCircuit(hit)) {
            context->m_owner->field_0x44 = hit;
            return;
        }

        SonicteamUSA::System::PathCtrl pathCtrl;
        int direction;

        Vector3 forward = g_zeroVector;
        fn_801F8040(&forward.x, &forward.z, context->m_owner->m_charInfo->m_rotation.y, -1.0f);

        if (UnkPathManager_8001B494::Instance()->FindNearestPath(
                &pathCtrl, &context->m_owner->m_charInfo->m_position, 0.0f, &forward, &direction, 0,
                0)) {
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

    boost::shared_ptr<CharaColliBase> probe =
        CharaColliManagerSingleton::Instance()->CreateCylinder(m_charInfo, 7.5f, 20.0f, 0x40000, 10,
                                                               0, g_zeroVector, s_probeRotation,
                                                               ROTATE_ORDER_XYZ);
    m_charCollision = CreateGadgetCharCollision(probe);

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
    if (m_charCollision.get() != 0) {
        m_charCollision->DrawDebug();

        Vector3 position = g_zeroVector;
        fn_801F8040(&position.x, &position.z, m_charInfo->m_rotation.y, -10.0f);
        position += m_charInfo->m_position;

        DrawDebugCapsule(position, UnkRotation3(0.0f, m_charInfo->m_rotation.y, 0.0f),
                         ROTATE_ORDER_XYZ, 10.0f, 3.75f);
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
    if (!field_0x44.expired()) {
        boost::shared_ptr<CharInfo> current(field_0x44);

        if (current.get() != 0) {
            field_0x44.reset();
        }
    }
}

void ElecCircuitEntrance::Initialize() {}

void ElecCircuitEntrance::Finalize() {}

void ElecCircuitEntrance::Create(SetAdapter *owner) {
    new ElecCircuitEntrance(TaskManager::Instance()->GetTaskRoot(11), owner);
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
