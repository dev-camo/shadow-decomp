/* Player::Behavior::ChaosBlast (class name from RTTI): Chaos Blast behaviour. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorChaosBlast.h"
#include "Game/MetersToUnits.h"
#include "Game/PlayerBehaviorChaosControl.h"
#include "Game/PlayerCharaColli.h"
#include "Game/fn_801D3838.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkManager_80009548.h"
#include "Game/StageStatus.h"
#include "Game/fn_80169BB0.h"
#include "boost/bind.hpp"
#include <cmath>

namespace {

/* The blast's radius grows from the first to the second (names inferred). */
const float s_minRadius = MetersToUnits(1.0f);
const float s_maxRadius = MetersToUnits(20.0f);

} // namespace

namespace Player {
namespace Behavior {

/* Matching workaround: local stand-in for the out-of-line float wrapper around pow at USA (GUPE8P)
 * 0x8007AF10, which is probably the compiler's out-of-line copy of std::pow(float, float). This
 * project's <cmath> defines std::pow(float, float) to call ::pow directly and inlines it into
 * Update; revisit if <cmath>'s float overloads or inline-level nesting are updated to emit
 * pow__3stdFff out of line without affecting existing callers. */
static inline float fn_8007AF10(float base, float exponent) {
    return std::pow(base, exponent);
}

static const char *s_name = "ChaosBlast";

ChaosBlast::ChaosBlast(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::ChaosBlast) {}

ChaosBlast::~ChaosBlast() {}

bool ChaosBlast::CanInitialize(Type::Id, const InitializeArgs &) {
    if (!m_player->m_status.Test(PlayerStatus::NoChaosPower)) {
        return true;
    }
    m_player->m_sound->PlaySound(0x1B);
    return false;
}

void ChaosBlast::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::ChaosBlast);
    m_player->SetInvincible(true);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_CHAOS_BLAST, 0.0f);
    m_player->m_motionEventHandler = boost::bind(&ChaosBlast::fn_8007ACA8, this, _1);
    m_player->m_effect->StartCameraDemo(Effect::CAMERA_DEMO_CHAOS_BLAST);
    m_player->field_0x18.Clear();
    m_state = 0;
    m_flags.Clear();
    fn_801D3888(0);
    fn_8034DE74(7, m_player->field_0x54, 3.0f);
    m_player->SetIgnoreCameraTranparent(m_player->field_0x54, true);
}

void ChaosBlast::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::ChaosBlast);
    m_player->SetInvincible(false);
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
    m_player->m_motionEventHandler.Clear();
    UnkManager_80009548::Instance()->StopShake(0);
    fn_801D3838(0);
    m_player->SetIgnoreCameraTranparent(m_player->field_0x54, false);
}

void ChaosBlast::OnCommand(CharCommand *command) {
    fn_8007C810(command);
}

void ChaosBlast::Update(float dt) {
    switch (m_state) {
    case 0:
        m_player->m_effect->LaunchEffectAtDirection(&m_player->m_position, &m_player->field_0x18,
                                                    0x25);
        m_state = 1;
        break;
    case 1:
        if (m_flags.Test(0)) {
            m_player->field_0x18.Clear();
            m_player->m_effect->LaunchEffectAtDirection(&m_player->m_position,
                                                        &m_player->field_0x18, 0x45);
            m_player->m_status.Set(PlayerStatus::BehaviorAttack);
            m_player->m_attack->Start(Attack::KIND_CHAOS_BLAST);
            m_radius = s_minRadius;
            m_timer = 0.0f;
            UnkManager_80009548::Instance()->StartShake(-1.0f, 2.0f, 15.0f, 0);
            StageStatus::Instance()->m_gauges.Add(HeroDarkGauges::DARK, -10000);
            m_state = 2;
        } else {
            /* Matching workaround: calls m_player.operator->() explicitly instead of m_player.get()
             * so the out-of-line boost::shared_ptr<PlayerBase>::operator->() call before
             * PlayerBase::GetUp matches USA (GUPE8P) 0x8007ADFC (.get() inlines to lwz). Revisit if
             * PlayerBase::GetUp becomes a member function on PlayerBase. */
            m_player->field_0x24 += m_player->GetUp() * 12.5f;
        }
        break;
    case 2:
        m_timer += dt;
        if (m_timer >= 1.5f) {
            m_timer = 1.5f;
        }
        {
            float t = fn_8007AF10(m_timer / 1.5f, 0.75f);
            m_radius = t * (s_maxRadius - s_minRadius) + s_minRadius;
        }
        m_player->m_attack->SetRadius(m_radius);
        break;
    case 3:
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (IsMotionEnd(m_player)) {
        m_state = 3;
    }
}

void ChaosBlast::fn_8007ACA8(MotionEventArgs &event) {
    if (event.eventId == 0x5000) {
        m_flags.Set(0);
    }
}

Behavior *ChaosBlast::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new ChaosBlast(player);
}

void ChaosBlast::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_chaosBlastBehaviorDesc = {ChaosBlast::Create, ChaosBlast::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
