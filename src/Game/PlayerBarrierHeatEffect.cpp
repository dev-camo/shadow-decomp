/* Heat barrier effect task (USA (GUPE8P) 0x8033FBA0..0x8034064C; file name and anonymous
 * HeatEffect class name from RTTI at 0x80510D70). */
#include "Game/PlayerBarrierHeatEffect.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerOption.h"
#include "Game/Task.h"
#include "Game/AttackHitList.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace {

/* The radius of the attack sphere (name inferred). */
static const float s_radius = MetersToUnits(2.0f);

/* HeatEffect (class name from RTTI): a 0x50-byte Task subclass that sets the status bit
 * HeatBarrier, creates an attack collision sphere of radius s_radius around the player, tracks
 * recent attack hits in m_hitList (setting param.field_0x30 = 1 when an already-tracked attack hits
 * again), and clears the status bit and releases the probe on destruction. */
class HeatEffect : public Task {
  public:
    /* Requires player, player->m_options, and WorldSingleton::Instance() to be non-null;
     * fn_800C7EA8 must return a non-null probe (m_collision->SetField0x2C(1) dereferences it
     * immediately without a null check). When m_attack.lock() is non-null, also requires
     * player->m_charaColli to be non-null. Binds raw `this` pointers into CharaColliAttack's
     * callbacks, so attack dispatch must stop before teardown starts (resetting m_collision leaves
     * any externally retained attack alive while ~HeatEffect() destroys m_hitList and this
     * task). */
    HeatEffect(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
    /* Requires m_player non-null (clears the status bit without a null check). Attack dispatch must
     * stop before ~HeatEffect() runs, since DestroyCollision() only releases this task's probe
     * reference and ~HeatEffect() then destroys m_hitList accessed by OnAttack(). */
    virtual ~HeatEffect();

    /* Updates the probe position from m_player->m_motion->fn_800AA760(1) if both motion and probe
     * are non-null (dereferences fn_800AA760(1) without a null check), then steps and prunes
     * m_hitList. Requires m_player non-null. */
    virtual void Update(float /*dt*/);

  private:
    /* Callback invoked on attack contact (name inferred): marks param.field_0x30 = 1 if
     * param.field_0x8 is already tracked in m_hitList, then records param.field_0x8. */
    void OnAttack(AttackCallbackParam &param);
    /* Second attack callback (name inferred); no-op. */
    void OnHit(AttackCallbackParam &param);
    /* Creates the attack probe and registers callbacks (name inferred). */
    void CreateCollision();
    /* Releases m_collision if non-null (name inferred). */
    void DestroyCollision();
    /* Copies motion record 1's position into m_collision if both are non-null (name inferred). */
    void UpdateCollisionPosition();

    /* 0x28 */ boost::shared_ptr<Player::PlayerBase> m_player;
    /* 0x30 */ boost::shared_ptr<CharaColliBase> m_collision;
    /* 0x38 */ boost::weak_ptr<CharaColliAttack> m_attack;

  public:
    /* 0x40 */ AttackHitList m_hitList;
};
CHECK_SIZEOF(HeatEffect, 0x50);
CHECK_OFFSETOF(HeatEffect, m_hitList, 0x40);

HeatEffect::HeatEffect(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player)
    : Task(parent), m_player(player), m_collision(), m_attack() {
    m_name = "HeatEffect";
    CreateCollision();
    m_player->m_status.Set(Player::PlayerStatus::HeatBarrier);
}

HeatEffect::~HeatEffect() {
    m_player->m_status.Reset(Player::PlayerStatus::HeatBarrier);
    DestroyCollision();
}

void HeatEffect::Update(float /*dt*/) {
    UpdateCollisionPosition();
    m_hitList.Decrement(1);
    m_hitList.RemoveExpired();
}

void HeatEffect::OnAttack(AttackCallbackParam &param) {
    if (!param.field_0x8.expired()) {
        if (m_hitList.Contains(param.field_0x8)) {
            param.field_0x30 = 1;
        }
        m_hitList.Add(param.field_0x8);
    }
}

void HeatEffect::OnHit(AttackCallbackParam & /*param*/) {}

void HeatEffect::CreateCollision() {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    m_collision = world->fn_800C7EA8(
        lbl_805E07A0, s_radius, 0x40000, 3, 0,
        m_player->m_options->GetOption(Player::PlayerOptions::OPTION_EXTERNAL), lbl_805E07A0);
    m_collision->SetField0x2C(1);
    m_attack = world->fn_800C4374(m_collision).lock();
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();
    if (attack.get() != 0) {
        attack->fn_80054DD0(3, 1.0f, 0x200, boost::bind(&HeatEffect::OnAttack, this, _1),
                            boost::bind(&HeatEffect::OnHit, this, _1));
        attack->fn_800532F8(m_player->m_charaColli->GetAttack());
    }
}

void HeatEffect::DestroyCollision() {
    if (m_collision.get() != 0) {
        m_collision.reset();
    }
}

void HeatEffect::UpdateCollisionPosition() {
    Player::PlayerMotion *motion = m_player->m_motion;
    if (motion != 0 && m_collision.get() != 0) {
        Player::UnkMotionRecord_800AAB74 *rec = motion->fn_800AA760(1);
        m_collision->SetPosition(rec->field_0x4);
    }
}

} // namespace

/* Factory for HeatEffect (name inferred; USA (GUPE8P) 0x8033FBA0). Allocates and attaches a new
 * HeatEffect task to parent via Task(parent); caller owns the task via the Task tree (returns null
 * on outer task allocation failure). When allocation succeeds, requires player, player->m_options,
 * and WorldSingleton::Instance() to be non-null, requires probe creation via fn_800C7EA8 to succeed
 * (the constructor dereferences the returned probe immediately), and requires player->m_charaColli
 * to be non-null whenever m_attack.lock() succeeds. */
namespace Player {
Task *CreateBarrierHeatEffect(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return new HeatEffect(parent, player);
}
} // namespace Player
