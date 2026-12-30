/* The GiantLantern gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The three callbacks of the probe's attack object are boost::function objects built with
 * boost::bind(&GiantLantern::..., this, _1); their manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/GadgetCollision.h"
#include "Game/GadgetStageData.h"
#include "Game/GiantLantern.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/SetAdapterState.h"
#include "Game/SetAdapter.h"
#include "Game/StageEffectId.h"
#include "Game/SwitchManager.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/Geometry.h"
#include "Game/MissionManager.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The direction passed to PlayStageEffect with the effect's position (0, 0, -1), copied from a
 * temporary as the original's start-up function does. */
static Vector3 s_effectDirection = Vector3(0.0f, 0.0f, -1.0f);

/* The height of the mission target above the character info's position and the depth beyond which
 * it is not drawn (names inferred from their uses). */
static const float s_missionTargetHeight = MetersToUnits(1.3f);
static const float s_missionTargetFarDistance = MetersToUnits(40.0f);

/* The state that the owner remembers between the creations of a giant lantern (class name from
 * RTTI, derived from SetAdapterState): FLAG_LIT is set once the lantern has been lit (behaviour
 * inferred). */
class GiantLanternSetState : public SetAdapterState {
  public:
    /* Bit indices in m_flags (name inferred from GiantLantern). */
    enum Flag { FLAG_LIT = 0 };

    GiantLanternSetState() {
        m_flags.Clear();
    }

    virtual ~GiantLanternSetState() {}

    /* 0x4 */ BitSet32 m_flags;
};
CHECK_SIZEOF(GiantLanternSetState, 0x8);

const char *GiantLantern::s_name = "GiantLantern";

GiantLantern::GiantLantern(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_flags(0) {
    m_name = s_name;
    m_effect.reset();

    if (owner->m_adapterState == 0) {
        owner->SetState(new GiantLanternSetState);
    }

    m_data = dynamic_cast<GiantLanternSetState *>(owner->m_adapterState);
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_GIANT_LANTERN, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_probe = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, 30.0f, 0x40100, CULLING_GROUP_GADGET, 0, g_zeroVector);

    {
        boost::shared_ptr<CharaColliAttack> attack(
            CharaColliManagerSingleton::Instance()->CreateAttack(m_probe).lock());

        if (attack.get() != 0) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&GiantLantern::OnDamage, this, _1)));
            attack->SetAttack(ATTACK_LEVEL_1, 1.0f, ATTACK_KIND_BODY | ATTACK_KIND_FIRE,
                              AttackCallback(boost::bind(&GiantLantern::OnHitBefore, this, _1)),
                              AttackCallback(boost::bind(&GiantLantern::OnHitAfter, this, _1)));
        }
    }

    if (m_data->m_flags.Test(GiantLanternSetState::FLAG_LIT)) {
        m_effect = PlayStageEffect(&m_charInfo->m_position, &s_effectDirection,
                                   STAGE_EFFECT_BLUE_FIRE_LARGE);
        m_sound = PlayLoopAt(SE_Z4048_TORCHFIRE, &m_charInfo->m_position, this);

        boost::shared_ptr<CharaColliAttack> attack(
            CharaColliManagerSingleton::Instance()->GetAttack(m_probe).lock());

        if (attack.get() != 0) {
            attack->m_damageEnabled = false;
        }
    } else {
        m_missionTarget =
            GiMissionTarget::Create(Mission::Type::Dark, GiMissionTarget::ORIENTATION_UPRIGHT);
        m_missionTarget->SetFarDistance(s_missionTargetFarDistance);
        m_missionTarget->SetVisible(true);

        Vector3 above(0.0f, s_missionTargetHeight, 0.0f);

        const Vector3 &missionTargetPosition = above + m_charInfo->m_position;
        m_missionTarget->SetPosition(missionTargetPosition);

        boost::shared_ptr<CharaColliAttack> attack(
            CharaColliManagerSingleton::Instance()->GetAttack(m_probe).lock());

        if (attack.get() != 0) {
            attack->m_attackEnabled = false;
        }
    }
}

GiantLantern::~GiantLantern() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect.get() != 0) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        }

        m_effect.reset();
    }

    m_sound.Stop();
}

void GiantLantern::Initialize() {}

void GiantLantern::Finalize() {}

void GiantLantern::Create(SetAdapter *owner) {
    new GiantLantern(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void GiantLantern::UpdateBody(float dt) {
    if (m_flags.Test(FLAG_IGNITE_PENDING)) {
        if (m_effect.expired()) {
            m_effect = PlayStageEffect(&m_charInfo->m_position, &s_effectDirection,
                                       STAGE_EFFECT_BLUE_FIRE_LARGE);
        }

        AudioManager::Instance()->Play(SE_Z4049_IGNITE, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        m_sound = PlayLoopAt(SE_Z4048_TORCHFIRE, &m_charInfo->m_position, this);

        {
            boost::shared_ptr<CharaColliAttack> attack(
                CharaColliManagerSingleton::Instance()->GetAttack(m_probe).lock());

            if (attack.get() != 0) {
                attack->m_damageEnabled = false;
                attack->m_attackEnabled = true;
            }
        }

        SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);
        m_data->m_flags.Set(GiantLanternSetState::FLAG_LIT);

        {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();

            if (mission.get() != 0) {
                mission->AddCount(1, Mission::Counter::Success);
            }
        }

        m_owner->KeepState();
        m_missionTarget.reset();
        m_flags.Reset(FLAG_IGNITE_PENDING);
    }
}

void GiantLantern::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdatePositions();

    if (m_probe.get() != 0) {
        m_probe->DrawDebug();
    }
}

void GiantLantern::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
}

void GiantLantern::UpdatePositions() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect.get() != 0) {
            effect->SetBasePosition(m_charInfo->m_position);
        }
    }

    if (m_missionTarget.get() != 0) {
        Vector3 above(0.0f, s_missionTargetHeight, 0.0f);

        const Vector3 &missionTargetPosition = above + m_charInfo->m_position;
        m_missionTarget->SetPosition(missionTargetPosition);
    }
}

void GiantLantern::OnDamage(AttackCallbackParam &param) {
    if (!m_data->m_flags.Test(GiantLanternSetState::FLAG_LIT) && IsAttackedByPlayerOrNpc(param)) {
        boost::shared_ptr<CharaColliAttack> attack(param.m_attacker.lock());

        if (attack.get() != 0 && (attack->m_kindFlags & ATTACK_KIND_FIRE) != 0) {
            m_flags.Set(FLAG_IGNITE_PENDING);
            param.m_result = ATTACK_RESULT_DAMAGED;
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

void GiantLantern::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = param.m_point - m_charInfo->m_position;
    param.m_direction.Normalize();
    param.m_speed = 10.0f;
    param.m_damage = 1.0f;
}

void GiantLantern::OnHitAfter(AttackCallbackParam &param) {}

GadgetTypeInfo g_giantLanternGadgetTypeInfo = {
    "GiantLantern",
    GiantLantern::Initialize,
    GiantLantern::Finalize,
    GiantLantern::Create,
    0,
    0,
    0xBC9,
    1,
    0,
    10,
    0,
};
