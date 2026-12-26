/* ElecCircuitColli (class name from RTTI; the gadget's descriptor is "ELEC_CIRCUITCOLLI"): a gadget
 * that creates a box probe with the flags 0x40000 around its character info and, while a character
 * touches the box, passes 0x202 and -1 to the probe's UnkSlot20 unless IsPlayerInElectricCircuit is
 * true for that character; once nothing touches it, it passes 0x40000 and -1 (behaviour inferred).
 * File name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to the handle target are boost::function objects built with
 * boost::bind(&ElecCircuitColli::method, this, _1); their manager, invoker and copy functions come
 * from the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h
 * (alphabetical order would reverse them). */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/ElecCircuitColli.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PlayerUtility.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::CharaColliBase;

/* What OnHitChar receives (name inferred): the gadget's character info and the gadget itself. */
struct ElecCircuitColliHitContext {
    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ ElecCircuitColli *m_owner;
};
CHECK_SIZEOF(ElecCircuitColliHitContext, 0xC);

const char *ElecCircuitColli::s_name = "ElecCircuitColli";

/* The half extents of the box probe (fn_800C7C34's halfExtents), built at startup. */
static Vector3 lbl_80585778(100.0f, 100.0f, 45.0f);

/* The touch of a player: when the player is not in an electric circuit (IsPlayerInElectricCircuit),
 * passes 0x202 and -1 to the probe's UnkSlot20 (name inferred). */
static void OnHitChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    ElecCircuitColliHitContext *context = static_cast<ElecCircuitColliHitContext *>(arg);

    if (hit.get() != 0 && context != 0) {
        if (!IsPlayerInElectricCircuit(hit)) {
            context->m_owner->m_handle->m_probe->UnkSlot20(0x202, -1);
        }
    }
}

ElecCircuitColli::ElecCircuitColli(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ELEC_CIRCUIT_COLLI, CharInfo::CATEGORY_GADGET,
                                      "ElecCircuitColli");

    boost::shared_ptr<CharaColliBase> probe = WorldSingleton::Instance()->fn_800C7C34(
        m_charInfo, lbl_80585778, 0x40000, 10, 0, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
    m_handle = fn_8015B8C4(probe);

    m_handle->field_0x0 =
        GadgetColliDetectCallback(boost::bind(&ElecCircuitColli::OnCollision, this, _1));
    m_handle->field_0x18 =
        GadgetColliDetectCallback(boost::bind(&ElecCircuitColli::OnCollisionEnd, this, _1));

    m_handle->ClearFlags(2);
    CopyFromOwner(m_owner);
}

ElecCircuitColli::~ElecCircuitColli() {}

void ElecCircuitColli::UpdateBody(float dt) {
    fn_8015BE9C(m_handle.get(), dt);
}

void ElecCircuitColli::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
}

void ElecCircuitColli::fn_800CBC1C(float) {
    fn_8033BC78();
}

void ElecCircuitColli::fn_8033BC78() {
    if (m_handle.get() != 0) {
        fn_8015BE64(m_handle.get());
    }
}

void ElecCircuitColli::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void ElecCircuitColli::OnCollision(ColliDetectArgs &args) {
    ElecCircuitColliHitContext context;

    context.m_charInfo = m_charInfo;
    context.m_owner = this;
    ForEachPlayerHit(args, OnHitChar, &context);
}

void ElecCircuitColli::OnCollisionEnd(ColliDetectArgs &args) {
    m_handle->m_probe->UnkSlot20(0x40000, -1);
}

void ElecCircuitColli::Initialize() {}

void ElecCircuitColli::Finalize() {}

void ElecCircuitColli::Create(SetAdapter *owner) {
    new ElecCircuitColli(TaskManager::Instance()->GetTaskRoot(11), owner);
}

GadgetTypeInfo g_elecCircuitColliGadgetTypeInfo = {
    "ELEC_CIRCUITCOLLI",
    ElecCircuitColli::Initialize,
    ElecCircuitColli::Finalize,
    ElecCircuitColli::Create,
    0,
    0,
    0x7EC,
    1,
    0,
    10,
    0,
};
