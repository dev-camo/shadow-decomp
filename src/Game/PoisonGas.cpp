/* The PoisonGas gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The character info's command handler, the handle target's callback and the attack object's
 * callback are boost::function objects built with boost::bind(&PoisonGas::method, this, _1); their
 * managers, invokers and copy functions come from the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCommand.h"
#include "Game/PoisonGas.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/TaskManager.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* What the hit callback receives (placeholder name): the gas's character info, which the callback
 * does not read, and, as output, whether the callback ran for any character info. */
struct UnkHitContext_80110974 {
    UnkHitContext_80110974() : m_hit(false) {}

    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ bool m_hit;
};
CHECK_SIZEOF(UnkHitContext_80110974, 0xC);

/* The callback that fn_8015B004 calls for the character infos in the collision results that pass
 * its filter (their IsPlayerOrNpc, vtable offset 0x18, returns true): when the context is not null,
 * passes the character info to AddScore with SCORE_BK_GAS_TOUCH and records the hit. */
static void fn_80111E10(boost::shared_ptr<CharInfo> hit, void *arg) {
    UnkHitContext_80110974 *context = static_cast<UnkHitContext_80110974 *>(arg);

    if (context != 0) {
        AddScore(hit, SCORE_BK_GAS_TOUCH);
        context->m_hit = true;
    }
}

namespace PoisonGas {

const char *PoisonGas::s_name = "PoisonGas";

/* The range of the target (name inferred). */
static const float s_targetRange = MetersToUnits(4.0f);

PoisonGas::PoisonGas(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_scale(1.0f, 1.0f, 1.0f) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_POISON_GAS, CharInfo::CATEGORY_GADGET, "PoisonGas");
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&PoisonGas::OnCommand, this, _1));
    ReadOwner(owner);
    m_effect = fn_8015D794(&m_charInfo->m_position, 0x8B);

    {
        boost::shared_ptr<CharaColliBase> probe =
            WorldSingleton::Instance()->fn_800C7DEC(m_charInfo, 10.0f, 0, 10, 0, lbl_805E07A0);

        m_handle = fn_8015B8C4(probe);
        m_handle->field_0x0 =
            GadgetColliDetectCallback(boost::bind(&PoisonGas::OnCollision, this, _1));

        boost::weak_ptr<CharaColliAttack> attackWeak =
            WorldSingleton::Instance()->fn_800C4374(probe);

        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->field_0x54 = 0;
            attack->field_0x55 = 1;
            attack->field_0x1C = AttackCallback(boost::bind(&PoisonGas::OnAttack, this, _1));
        }
    }

    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), Target::Status::Vacuum);
    m_target->SetRange(s_targetRange);
    UpdatePositions();
}

PoisonGas::~PoisonGas() {
    fn_801E7108(m_target);
    StopEffect();
}

void PoisonGas::UpdateBody(float dt) {
    fn_8015BE9C(m_handle.get(), dt);

    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 2:
        fn_8015D794(&m_charInfo->m_position, 0x29F);
        Deactivate();
        Finish();
        break;
    }
}

void PoisonGas::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdatePositions();
}

void PoisonGas::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_scale, sizeof(m_scale));
    m_state = 0;
}

void PoisonGas::UpdatePositions() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->SetBasePosition(m_charInfo->m_position);
    }

    if (m_target.get() != 0) {
        fn_800CCE38(m_target.get(), m_charInfo->m_position);
    }
}

void PoisonGas::OnCollision(ColliDetectArgs &args) {
    UnkHitContext_80110974 context;

    context.m_charInfo = m_charInfo;
    fn_8015B004(&args, fn_80111E10, &context);

    if (context.m_hit) {
        m_state = 2;
    }
}

void PoisonGas::StopEffect() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
}

void PoisonGas::OnCommand(CharCommand &command) {
    if (m_state == 1 && command.m_type == 0x14) {
        m_state = 2;
    }
}

void PoisonGas::OnAttack(AttackCallbackParam &param) {
    param.field_0x54 = 5;

    if (m_state == 1) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock()) {
            if ((attack->field_0x40 & 0x10) == 0) {
                /* Matching workaround: 5 is stored again although it was stored on entry, because
                 * the original's bytes contain this second store (USA (GUPE8P) 0x80110894); without
                 * it OnAttack is 44 words instead of 46. Revisit if the original form of this test
                 * is found. */
                param.field_0x54 = 5;
                return;
            }

            param.field_0x54 = 3;
            m_state = 2;
        }
    }
}

} // namespace PoisonGas

extern "C" void fn_80110818(void) {}

extern "C" void fn_80110814(void) {}

void PoisonGas::PoisonGas::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new PoisonGas(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {4, "scale X", 0, 0, 0, 1.0f, 0.5f, 2.0f, fn_800CBC20, 0},
    {4, "scale Y", 0, 0, 0, 1.0f, 0.5f, 2.0f, fn_800CBC20, 0},
    {4, "scale Z", 0, 0, 0, 1.0f, 0.5f, 2.0f, fn_800CBC20, 0},
    {0},
};

GadgetTypeInfo lbl_805269C4 = {
    "POISON_GAS", fn_80110818, fn_80110814, PoisonGas::PoisonGas::Create, 0, 0, 0x35, 1, 0,
    10,           s_paramInfo,
};
