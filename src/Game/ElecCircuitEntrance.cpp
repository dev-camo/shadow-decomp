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
#include "Game/PlayerCommands.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PathCtrl.h"
#include "Game/SharedConstants.h"
#include "Game/GadgetCharCollision.h"
#include "Game/UnkHandle_800ABCE8.h"
#include "Game/Player.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkWorld_80021B08.h"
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

/* What the contact callback receives: the gadget's character info and the gadget itself
 * (name inferred). */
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
    virtual void fn_800CBC1C(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize and Finalize are empty; Create spawns the
     * entrance gadget under task root 11. */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and byte setting into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);

    /* The two collision callbacks, bound in the constructor (names inferred). */
    void OnCollision(ColliDetectArgs &args);
    void OnCollisionEnd(ColliDetectArgs &args);
    /* Calls fn_8015BE64 on the handle target, then passes fn_802E0D6C the entrance's position
     * offset in x and z by -10 times the sine and cosine of its y rotation, a rotation of
     * (0, y rotation, 0), 0, 10.0 and 3.75 (name inferred). */
    void DrawDebug();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ u8 field_0x38; /* copied from the owner; the id passed to fn_8016904C (inferred) */
    /* 0x3C */ boost::shared_ptr<GadgetCharCollision> field_0x3C;
    /* 0x44 */ boost::weak_ptr<CharInfo> field_0x44;
    /* 0x4C */ u32 field_0x4C;
};
CHECK_SIZEOF(ElecCircuitEntrance, 0x50);

const char *ElecCircuitEntrance::s_name = "ElecCircuitEntrance";

/* Three angles (in radians) built at startup; the constructor passes them to fn_800C7A84 (name
 * inferred). */
static UnkRotation3 s_probeRotation(0.5f * lbl_805FAD38, 0.0f, 0.0f);

/* The callback that fn_8015AA84 calls for each character info in the collision results (name
 * inferred). */
static void OnHitChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    ElecCircuitEntranceHitContext *context = static_cast<ElecCircuitEntranceHitContext *>(arg);

    if (hit.get() != 0 && context != 0 && hit->field_0x50 == 1) {
        if (!context->m_owner->field_0x44.expired()) {
            boost::shared_ptr<CharInfo> current(context->m_owner->field_0x44);

            if (current == hit) {
                return;
            }
        }

        if (fn_800B78B0(hit)) {
            context->m_owner->field_0x44 = hit;
            return;
        }

        SonicteamUSA::System::PathCtrl path;
        int result;

        Vector3 direction = lbl_805E07A0;
        fn_801F8040(&direction.x, &direction.z, context->m_owner->m_charInfo->m_rotation.y, -1.0f);

        if (UnkPathManager_8001B494::Instance()->fn_8001CDA0(
                &path, 0.0f, &context->m_owner->m_charInfo->m_position, &direction, &result, 0,
                0)) {
            UnkHandle_800ABCE8 handle(boost::weak_ptr<CharInfo>(hit), &path, result);
            Player::ElectricCircuitCommand *command =
                new Player::ElectricCircuitCommand(handle, 4, false);

            hit->ReceiveCommand(command);

            if (fn_8016904C(UnkManager_800CB69C::Instance(), context->m_owner->field_0x38) != 1) {
                fn_801690D0(UnkManager_800CB69C::Instance(), context->m_owner->field_0x38, 1);
            }
        }
    }
}

ElecCircuitEntrance::ElecCircuitEntrance(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = fn_8015CB88(0x59, 4, "ElecCircuitEntrance");

    boost::shared_ptr<CharaColliBase> probe = WorldSingleton::Instance()->fn_800C7A84(
        m_charInfo, 7.5f, 20.0f, 0x40000, 10, 0, lbl_805E07A0, s_probeRotation, 0);
    field_0x3C = fn_8015B8C4(probe);

    field_0x3C->field_0x0 =
        GadgetColliDetectCallback(boost::bind(&ElecCircuitEntrance::OnCollision, this, _1));
    field_0x3C->field_0x18 =
        GadgetColliDetectCallback(boost::bind(&ElecCircuitEntrance::OnCollisionEnd, this, _1));

    field_0x3C->ClearFlags(2);
    CopyFromOwner(m_owner);
}

ElecCircuitEntrance::~ElecCircuitEntrance() {}

void ElecCircuitEntrance::UpdateBody(float dt) {
    fn_8015BE9C(field_0x3C.get(), dt);
}

void ElecCircuitEntrance::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
}

void ElecCircuitEntrance::fn_800CBC1C(float) {
    DrawDebug();
}

void ElecCircuitEntrance::DrawDebug() {
    if (field_0x3C.get() != 0) {
        fn_8015BE64(field_0x3C.get());

        Vector3 position = lbl_805E07A0;
        fn_801F8040(&position.x, &position.z, m_charInfo->m_rotation.y, -10.0f);
        position += m_charInfo->m_position;

        /* Matching workaround: read into a local first. Written inside the constructor call,
         * operator-> is called out of line, which the original does not do. Revisit if the
         * original's expression form is found. */
        float angle = m_charInfo->m_rotation.y;
        UnkRotation3 rotation(0.0f, angle, 0.0f);

        fn_802E0D6C(&position, &rotation, 0, 10.0f, 3.75f);
    }
}

void ElecCircuitEntrance::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&field_0x38);
}

void ElecCircuitEntrance::OnCollision(ColliDetectArgs &args) {
    ElecCircuitEntranceHitContext context;

    context.m_charInfo = m_charInfo;
    context.m_owner = this;
    fn_8015AA84(&args, OnHitChar, &context);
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

GadgetTypeInfo lbl_80542370 = {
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
