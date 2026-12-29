/* The Fire gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The character info's command handler and the attack object's two callbacks are boost::function
 * objects built with boost::bind(&Fire::method, this, _1); their managers, invokers and copy
 * functions come from the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/Fire.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCommand.h"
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

namespace Fire {

const char *Fire::s_name = "Fire";

/* The range of the target (name inferred). */
static const float s_targetRange = MetersToUnits(4.0f);

Fire::Fire(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_scale(1.0f, 1.0f, 1.0f) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FIRE, CharInfo::CATEGORY_GADGET, "Fire");
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Fire::OnCommand, this, _1));
    ReadOwner(owner);
    m_effect = PlayCommonEffect(&m_charInfo->m_position, 0xA6);

    {
        boost::shared_ptr<CharaColliBase> probe =
            CharaColliManagerSingleton::Instance()->CreateSphere(
                m_charInfo, 10.0f, 0, CULLING_GROUP_TRIGGER, 0, g_zeroVector);

        m_charCollision = CreateGadgetCharCollision(probe);

        boost::weak_ptr<CharaColliAttack> attackWeak =
            CharaColliManagerSingleton::Instance()->CreateAttack(probe);

        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->m_attackEnabled = true;
            attack->m_strength = ATTACK_LEVEL_1;
            attack->m_damage = 1.0f;
            attack->m_hitBeforeCallback = AttackCallback(boost::bind(&Fire::OnHitBefore, this, _1));
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&Fire::OnDamage, this, _1));
        }
    }

    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo), Target::Status::Vacuum);
    m_target->SetRange(s_targetRange);
    UpdatePositions();
}

Fire::~Fire() {
    Target::Release(m_target);
    StopEffect();
}

void Fire::UpdateBody(float dt) {
    m_charCollision->Update(dt);

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAITING;
        break;
    case STATE_WAITING:
        break;
    case STATE_OFF:
        PlayCommonEffect(&m_charInfo->m_position, 0x29C);
        Deactivate();
        Finish();
        break;
    }
}

void Fire::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdatePositions();
}

void Fire::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_scale, sizeof(m_scale));
    m_state = STATE_START;
}

void Fire::UpdatePositions() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->SetBasePosition(m_charInfo->m_position);
    }

    if (m_target.get() != 0) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

void Fire::StopEffect() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
}

void Fire::OnCommand(CharCommand &command) {
    if (m_state == STATE_WAITING && command.m_type == CharCommand::TYPE_VACUUM) {
        m_state = STATE_OFF;
    }
}

void Fire::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags & (ATTACK_KIND_BODY | ATTACK_KIND_DASH |
                                        ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_STICK)) == 0) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }

            if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                AddScore(attacker, SCORE_FIRE);
            }

            param.m_result = ATTACK_RESULT_DESTROYED;
            m_state = STATE_OFF;
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

void Fire::OnHitBefore(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        m_state = STATE_OFF;
    }
}

} // namespace Fire

void Fire::Fire::Initialize() {}

void Fire::Fire::Finalize() {}

void Fire::Fire::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new Fire(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "scale X", 0, 0, 0, 1.0f, 0.5f, 2.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Y", 0, 0, 0, 1.0f, 0.5f, 2.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Z", 0, 0, 0, 1.0f, 0.5f, 2.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_fireGadgetTypeInfo = {
    "FIRE",
    Fire::Fire::Initialize,
    Fire::Fire::Finalize,
    Fire::Fire::Create,
    0,
    0,
    0x34,
    1,
    0,
    10,
    s_paramInfo,
};
