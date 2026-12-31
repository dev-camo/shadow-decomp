/* The Boss Sonic AI control. The file name and the class's unnamed namespace come from the RTTI
 * name "@unnamed@BossSonicControlAI_cpp@::ControlAI" (USA (GUPE8P) 0x804FA38C), with
 * Player::Control::ControlBase as its only direct base. Member and non-virtual method names are
 * inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/BossSonic/BossSonicControlAI.h"
#include "Game/Player/BossSonic/BossSonic.h"
#include "Game/Player/BossSonic/BossSonicControlRestart.h"
#include "Game/Player/BossSonic/BossSonicDesireBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerControl.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerTargetBase.h"
#include "Game/Boss/BossDesireManager.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;
using Player::Npc::BossSonic::BossSonicWork;
using Player::Npc::BossSonic::CreateSubControlDodge;
using Player::Npc::BossSonic::CreateSubControlJump;
using Player::Npc::BossSonic::SubControlDodge;
using Player::Npc::BossSonic::SubControlJump;
using Player::Npc::BossSonic::WorkState;
using Player::Npc::BossSonic::Desire::CreateAttack;
using Player::Npc::BossSonic::Desire::CreateCounterAttack;
using Player::Npc::BossSonic::Desire::CreateDodge;
using Player::Npc::BossSonic::Desire::CreateMove;

namespace {

/* ControlAI (class name from RTTI, with Player::Control::ControlBase as its only base): the control
 * Npc of Boss Sonic, 0x30 bytes. The constructor registers the Move, Attack, CounterAttack and
 * Dodge desires (slots 0 to 3) in the work's desire manager. While active (Update), unless play is
 * stopped (CurrentStage::IsStopped), it picks the work's target and, while both the target and
 * m_partner are live, runs the desires and acts on the state they leave in m_state: ACTION_IDLE
 * turns towards the target, ACTION_MOVE runs to m_moveGoal, ACTION_ATTACK jumps at the target
 * player's own target, ACTION_COUNTER_ATTACK jumps without one and ACTION_DODGE dodges.
 * ACTION_COUNTER_ATTACK and ACTION_DODGE set the state back to ACTION_IDLE; ACTION_ATTACK does so
 * only when the target is a PlayerBase. In the same live case, when the character is at y -100 or
 * lower it requests the control Restart.
 *
 * Unchecked contract: m_npc and m_work are never null, m_work->m_params is set, a target
 * PlayerBase's m_target is live (ACTION_ATTACK), and the character's controller is live (the
 * restart request). */
class ControlAI : public ControlBase {
  public:
    ControlAI(const boost::shared_ptr<Npc> &npc, const boost::shared_ptr<BossSonicWork> &work);
    virtual ~ControlAI();
    /* No-op. */
    virtual void Initialize(Player::Control::Type::Id previousId, const InitializeArgs &args);
    /* No-op. */
    virtual void Finalize(Player::Control::Type::Id nextId);
    virtual void Update(float dt);

    /* Turns towards the work's target (ACTION_IDLE; name inferred): when the horizontal direction
     * to the target is more than about 20 degrees from the character's facing (dot product below
     * 0.94), sends an AccelerateInputCommand of a tenth of that direction. The argument is not
     * read. */
    void FaceTarget(float dt);
    /* Runs towards m_moveGoal (ACTION_MOVE; name inferred) with an AccelerateInputCommand along
     * the horizontal direction, scaled down within 40 units; once closer than
     * m_params->sonicMoveGoalStopDist it sets the state to ACTION_IDLE. */
    void MoveToGoal();
    /* Updates the work's desires (DesireManager::Update; name inferred). */
    void UpdateDesires(float dt);
    /* Gives the work's desire manager four slots and registers the Move, Attack, CounterAttack
     * and Dodge desires in slots 0 to 3 (name inferred). */
    void RegisterDesires();

    /* "BossSonicAI", passed to ControlBase (name inferred). */
    static const char *s_name;

    /* 0x14 */ boost::shared_ptr<Npc> m_npc;
    /* Cleared by the constructor and whenever Update takes a new state from the work (meaning
     * unknown; nothing in this file reads it). */
    /* 0x1C */ s32 field_0x1C;
    /* 0x20 */ boost::shared_ptr<BossSonicWork> m_work;
    /* The running SubControlJump task, set and cleared by the task (CreateSubControlJump). */
    /* 0x28 */ SubControlJump *m_jump;
    /* The running SubControlDodge task, set and cleared by the task (CreateSubControlDodge),
     * which tests it first. The original constructor does not initialise it (see the
     * constructor). */
    /* 0x2C */ SubControlDodge *m_dodge;
};
CHECK_SIZEOF(ControlAI, 0x30);

const char *ControlAI::s_name = "BossSonicAI";

ControlAI::ControlAI(const boost::shared_ptr<Npc> &npc,
                     const boost::shared_ptr<BossSonicWork> &work)
    : ControlBase(npc, s_name, Player::Control::Type::Npc), m_npc(npc), m_work(work) {
    RegisterDesires();
    field_0x1C = 0;
    m_jump = NULL;
#ifndef SHADOW_MATCHING
    //! @bug The original never initialises m_dodge.
    /* USA (GUPE8P) 0x80295148-0x80295154 store only field_0x1C and m_jump, and
     * CreateSubControlDodge only stores the dodge task when the slot is null. Portable builds
     * clear it. */
    m_dodge = NULL;
#endif
}

ControlAI::~ControlAI() {}

void ControlAI::Initialize(Player::Control::Type::Id, const InitializeArgs &) {}

void ControlAI::Finalize(Player::Control::Type::Id) {}

void ControlAI::Update(float dt) {
    if (!g_gameState.currentStage.IsStopped()) {
        m_work->UpdateTarget(dt);
        if (!m_work->m_target.expired() && !m_work->m_partner.expired()) {
            UpdateDesires(dt);
            if (m_work->m_state.HasPending()) {
                m_work->m_state.ApplyPending();
                field_0x1C = 0;
            }
            switch (m_work->m_state.GetCurrent()) {
            case WorkState::ACTION_IDLE:
                FaceTarget(dt);
                break;
            case WorkState::ACTION_MOVE:
                MoveToGoal();
                break;
            case WorkState::ACTION_ATTACK: {
                boost::shared_ptr<PlayerBase> player =
                    boost::dynamic_pointer_cast<PlayerBase>(m_work->m_target.lock());
                if (player) {
                    CreateSubControlJump(&m_jump, m_work, player->m_target->GetTarget());
                    m_work->m_state.SetCurrent(WorkState::ACTION_IDLE);
                }
                break;
            }
            case WorkState::ACTION_COUNTER_ATTACK:
                CreateSubControlJump(&m_jump, m_work);
                m_work->m_state.SetCurrent(WorkState::ACTION_IDLE);
                break;
            case WorkState::ACTION_DODGE:
                CreateSubControlDodge(&m_dodge, m_work);
                m_work->m_state.SetCurrent(WorkState::ACTION_IDLE);
                break;
            }
            if (m_npc->m_position.y <= -100.0f) {
                m_npc->m_controller->ChangeControl(InitializeArgs(Player::Control::Type::Restart));
            }
        }
    }
}

void ControlAI::RegisterDesires() {
    m_work->m_desires.CreateSlots(4);
    m_work->m_desires.SetDesire(0, CreateMove(m_work));
    m_work->m_desires.SetDesire(1, CreateAttack(m_work));
    m_work->m_desires.SetDesire(2, CreateCounterAttack(m_work));
    m_work->m_desires.SetDesire(3, CreateDodge(m_work));
}

void ControlAI::UpdateDesires(float dt) {
    m_work->m_desires.Update(dt);
}

void ControlAI::FaceTarget(float) {
    if (!m_work->m_target.expired()) {
        boost::shared_ptr<CharInfo> target = m_work->m_target.lock();
        Vector3 toTarget(target->m_position - m_npc->m_position);
        Vector3 forward(m_npc->GetForward());
        toTarget.y = 0.0f;
        toTarget.Normalize();
        if (Dot(forward, toTarget) < 0.94f) {
            m_npc->ReceiveCommand(new AccelerateInputCommand(toTarget * 0.1f, 4));
        }
    }
}

void ControlAI::MoveToGoal() {
    Vector3 direction(m_work->m_moveGoal - m_npc->m_position);
    direction.y = 0.0f;
    float distance = direction.Length();
    direction.Normalize();
    if (distance < 40.0f) {
        direction *= distance / 40.0f;
    }
    if (distance < m_work->m_params->sonicMoveGoalStopDist) {
        m_work->m_state.SetCurrent(WorkState::ACTION_IDLE);
    }
    m_npc->ReceiveCommand(new AccelerateInputCommand(direction, 4));
}

} // namespace

namespace Player {
namespace Npc {
namespace BossSonic {

ControlBase *CreateControlAI(const boost::shared_ptr<Npc> &npc,
                             const boost::shared_ptr<BossSonicWork> &work) {
    return new ControlAI(npc, work);
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player
