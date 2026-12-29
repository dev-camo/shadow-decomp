/* The PoisonGas gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The character info's command handler, m_charCollision's callback and the attack object's callback
 * are boost::function objects built with boost::bind(&PoisonGas::method, this, _1); their managers,
 * invokers and copy functions come from the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetCommand.h"
#include "Game/PoisonGas.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/TaskManager.h"
#include "Game/CharaColliManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* What AddTouchScore receives (name inferred): the gas's character info, which it does not read,
 * and, as output, whether anybody is in the gas. */
struct PoisonGasHitContext {
    PoisonGasHitContext() : m_hit(false) {}

    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ bool m_hit;
};
CHECK_SIZEOF(PoisonGasHitContext, 0xC);

/* Adds the score of a player or NPC in the gas, SCORE_BK_GAS_TOUCH (name inferred). */
static void AddTouchScore(boost::shared_ptr<CharInfo> hit, void *arg) {
    PoisonGasHitContext *context = static_cast<PoisonGasHitContext *>(arg);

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
    m_effect = PlayCommonEffect(&m_charInfo->m_position, 0x8B);

    {
        boost::shared_ptr<CharaColliBase> probe =
            CharaColliManagerSingleton::Instance()->CreateSphere(
                m_charInfo, 10.0f, 0, CULLING_GROUP_TRIGGER, 0, g_zeroVector);

        m_charCollision = CreateGadgetCharCollision(probe);
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&PoisonGas::OnCollision, this, _1));

        boost::weak_ptr<CharaColliAttack> attackWeak =
            CharaColliManagerSingleton::Instance()->CreateAttack(probe);

        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&PoisonGas::OnDamage, this, _1));
        }
    }

    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo), Target::Status::Vacuum);
    m_target->SetRange(s_targetRange);
    UpdatePositions();
}

PoisonGas::~PoisonGas() {
    Target::Release(m_target);
    StopEffect();
}

void PoisonGas::UpdateBody(float dt) {
    m_charCollision->Update(dt);

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAITING;
        break;
    case STATE_WAITING:
        break;
    case STATE_OFF:
        PlayCommonEffect(&m_charInfo->m_position, 0x29F);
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
    m_state = STATE_START;
}

void PoisonGas::UpdatePositions() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->SetBasePosition(m_charInfo->m_position);
    }

    if (m_target.get() != 0) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

void PoisonGas::OnCollision(ColliDetectArgs &args) {
    PoisonGasHitContext context;

    context.m_charInfo = m_charInfo;
    ForEachPlayerOrNpcHit(args, AddTouchScore, &context);

    if (context.m_hit) {
        m_state = STATE_OFF;
    }
}

void PoisonGas::StopEffect() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
}

void PoisonGas::OnCommand(CharCommand &command) {
    if (m_state == STATE_WAITING && command.m_type == CharCommand::TYPE_VACUUM) {
        m_state = STATE_OFF;
    }
}

void PoisonGas::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags & ATTACK_KIND_CHAOS_BLAST) == 0) {
                /* The original stores the result again here (USA (GUPE8P) 0x80110894). */
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }

            param.m_result = ATTACK_RESULT_DESTROYED;
            m_state = STATE_OFF;
        }
    }
}

} // namespace PoisonGas

void PoisonGas::PoisonGas::Initialize() {}

void PoisonGas::PoisonGas::Finalize() {}

void PoisonGas::PoisonGas::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new PoisonGas(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "scale X", 0, 0, 0, 1.0f, 0.5f, 2.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Y", 0, 0, 0, 1.0f, 0.5f, 2.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Z", 0, 0, 0, 1.0f, 0.5f, 2.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_poisonGasGadgetTypeInfo = {
    "POISON_GAS",
    PoisonGas::PoisonGas::Initialize,
    PoisonGas::PoisonGas::Finalize,
    PoisonGas::PoisonGas::Create,
    0,
    0,
    0x35,
    1,
    0,
    10,
    s_paramInfo,
};
