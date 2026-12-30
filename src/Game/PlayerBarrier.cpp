/* Player::Barrier (class name and Task base from RTTI at USA (GUPE8P) 0x80510B48) and its
 * 0x18-byte implementation object (Player::BarrierImpl, class name inferred): manages the player's
 * normal/heat/magnet barriers and invincibility effect/timer. File name inferred from
 * Player::Barrier and sibling files PlayerBarrierHeatEffect.cpp and PlayerBarrierMagnetEffect.cpp.
 * Member, enum and method names are inferred. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/PlayerBarrier.h"
#include "Game/CommonEffectId.h"
#include "Game/PlayerJingle.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerBarrierHeatEffect.h"
#include "Game/PlayerBarrierMagnetEffect.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerMotion.h"
#include "Game/Task.h"
#include "Game/BitSet.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Player {

namespace {

struct BarrierEffectEntry {
    int effectId;
    Task *(*createTask)(Task *parent, const boost::shared_ptr<PlayerBase> &player);
};

/* Table indexed by BarrierImpl::Kind (0 = none, 1 = normal, 2 = heat, 3 = magnet); names
 * inferred. */
static const BarrierEffectEntry s_barrierEntries[4] = {
    {-1, 0},
    {COMMON_EFFECT_BARRIER_NORMAL, 0},
    {COMMON_EFFECT_BARRIER_FIRE, CreateBarrierHeatEffect},
    {COMMON_EFFECT_BARRIER_THUNDER, CreateBarrierMagnetEffect},
};

} // namespace

/* The 0x18-byte implementation owned by Player::Barrier via boost::scoped_ptr (class name
 * inferred). Preconditions (unchecked in the bytes): m_player must be non-null; when
 * m_player->m_motion is non-null, m_player->m_effect must also be non-null on effect-start paths
 * (StartInvincibility and SetBarrierKind), and the effects in the slots EFFECT_SLOT_BARRIER and
 * EFFECT_SLOT_INVINCIBLE of m_motion->m_effects must remain live until lock(). Any non-null
 * m_barrierTask must stay live until EndBarrier() clears it on clear or replacement (destruction
 * clears m_barrierTask first). Sound manager / jingle audio must stay live across barrier
 * activation (AudioManager::Play) and when PLAYER_JINGLE_INVINCIBLE starts and stops (including
 * expiry in Update and teardown in ~BarrierImpl). Heat/magnet task creation inherits the
 * preconditions of CreateBarrierHeatEffect / CreateBarrierMagnetEffect. */
class BarrierImpl {
  public:
    /* Active barrier kinds, indexing s_barrierEntries (stored and passed as one byte in the PS2
     * release SLUS-21261 at 0x646F6C and 0x646F90, so it is an enumeration; the item boxes and
     * balloons in ItemBox.cpp and Balloon.cpp label them "Barrier", "Heatbarrier" and
     * "Magnetbarrier"). */
    enum Kind { KIND_NONE = 0, KIND_NORMAL = 1, KIND_HEAT = 2, KIND_MAGNET = 3 };

    BarrierImpl(const boost::shared_ptr<PlayerBase> &player);
    ~BarrierImpl();

    void Update(float dt);
    void HandleItem(Task *parent, ItemKind item);
    void ClearBarrier();
    void ClearBarrierImmediate();
    void SetBarrierKind(Task *parent, Kind kind);
    void EndBarrier();
    void EndBarrierImmediate();
    void StartInvincibility();
    void EndInvincibility();

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ Task *m_barrierTask;
    /* 0x0C */ BitSet32 m_flags;
    /* 0x10 */ Kind m_barrierKind;
    /* 0x14 */ float m_invincibleTimer;
};
CHECK_SIZEOF(BarrierImpl, 0x18);

BarrierImpl::BarrierImpl(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), m_flags() {
    m_barrierTask = 0;
    m_barrierKind = KIND_NONE;
    m_invincibleTimer = 0.0f;
}

/* Clears m_barrierTask before EndBarrierImmediate() so destruction does not touch child tasks (the
 * Task tree owns and destroys them separately). */
BarrierImpl::~BarrierImpl() {
    m_barrierTask = 0;
    EndBarrierImmediate();
    EndInvincibility();
}

void BarrierImpl::Update(float dt) {
    if (m_flags.Test(0)) {
        m_invincibleTimer -= dt;
        if (m_invincibleTimer <= 0.0f) {
            EndInvincibility();
        }
        /* As in the original, the true branch tests bit 1 and discards the result; bit 1 is never
         * set in this TU. */
        if (m_player->m_status.Test(PlayerStatus::HeroAwake) ||
            m_player->m_status.Test(PlayerStatus::DarkAwake)) {
            m_flags.Test(1);
        } else if (m_flags.Test(1)) {
            EndInvincibility();
        }
    }

    if (m_player->m_motion != 0) {
        boost::weak_ptr< ::Effect::System::EffectElement> &effect =
            m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_BARRIER];
        if (!effect.expired()) {
            if (m_player->IsHidden()) {
                effect.lock()->SetFlags(::Effect::System::ELEMENT_HIDDEN);
            } else {
                effect.lock()->ClearFlags(::Effect::System::ELEMENT_HIDDEN);
            }
        }
    }
}

void BarrierImpl::HandleItem(Task *parent, ItemKind item) {
    switch (item) {
    case ITEM_BARRIER:
        SetBarrierKind(parent, KIND_NORMAL);
        break;
    case ITEM_HEAT_BARRIER:
        SetBarrierKind(parent, KIND_HEAT);
        break;
    case ITEM_MAGNET_BARRIER:
        SetBarrierKind(parent, KIND_MAGNET);
        break;
    case ITEM_UNBEATEN:
        StartInvincibility();
        break;
    }
}

void BarrierImpl::ClearBarrier() {
    if (m_player->m_status.Test(PlayerStatus::Barrier)) {
        EndBarrier();
    }
}

void BarrierImpl::ClearBarrierImmediate() {
    if (m_player->m_status.Test(PlayerStatus::Barrier)) {
        EndBarrierImmediate();
    }
}

void BarrierImpl::SetBarrierKind(Task *parent, Kind kind) {
    if (m_player->m_motion == 0) {
        return;
    }

    if (m_barrierKind != kind) {
        EndBarrier();
        m_barrierKind = kind;
        m_player->m_status.Set(PlayerStatus::Barrier);

        if (s_barrierEntries[m_barrierKind].effectId >= 0) {
            if (m_player->m_motion != 0) {
                boost::weak_ptr< ::Effect::System::EffectElement> &effect =
                    m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_BARRIER];
                if (!effect.expired()) {
                    effect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
                }
                effect = m_player->m_effect->LaunchEffectFollowingNode(
                    PlayerMotion::NODE_PLAYER, s_barrierEntries[m_barrierKind].effectId);
            }
        }

        if (s_barrierEntries[m_barrierKind].createTask != 0) {
            m_barrierTask = s_barrierEntries[m_barrierKind].createTask(parent, m_player);
        }
    }

    AudioManager::Instance()->Play(SE_SY30_BARRIER, 0, 0);
}

void BarrierImpl::EndBarrier() {
    if (m_player->m_motion != 0) {
        boost::weak_ptr< ::Effect::System::EffectElement> &effect =
            m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_BARRIER];
        if (!effect.expired()) {
            effect.lock()->SetFlags(::Effect::System::ELEMENT_STOP_REQUESTED);
        }
    }

    if (m_barrierTask != 0) {
        m_barrierTask->Finish();
        m_barrierTask = 0;
    }

    m_player->m_status.Reset(PlayerStatus::Barrier);
    m_barrierKind = KIND_NONE;
}

void BarrierImpl::EndBarrierImmediate() {
    if (m_player->m_motion != 0) {
        boost::weak_ptr< ::Effect::System::EffectElement> &effect =
            m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_BARRIER];
        if (!effect.expired()) {
            effect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
        }
    }
    EndBarrier();
}

void BarrierImpl::StartInvincibility() {
    if (m_player->m_motion != 0 && !m_flags.Test(0)) {
        m_flags.Set(0);
        m_player->SetInvincible(true);
        m_player->SetUnlimitedBullet(true);

        if (!m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_INVINCIBLE].expired()) {
            m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_INVINCIBLE].lock()->ClearFlags(
                ::Effect::System::ELEMENT_ACTIVE);
        }
        m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_INVINCIBLE] =
            m_player->m_effect->LaunchEffectFollowingNode(PlayerMotion::NODE_PLAYER,
                                                          COMMON_EFFECT_INVINCIBLE);

        if (!m_player->m_status.Test(PlayerStatus::HeroAwake) &&
            !m_player->m_status.Test(PlayerStatus::DarkAwake)) {
            PlayPlayerJingle(PLAYER_JINGLE_INVINCIBLE);
        }
    }

    m_invincibleTimer = 15.0f;
}

void BarrierImpl::EndInvincibility() {
    if (m_player->m_motion != 0 &&
        !m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_INVINCIBLE].expired()) {
        m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_INVINCIBLE].lock()->SetFlags(
            ::Effect::System::ELEMENT_STOP_REQUESTED);
    }

    if (m_flags.Test(0)) {
        m_flags.Reset(0);
        m_flags.Reset(1);
        m_invincibleTimer = 0.0f;
        m_player->SetInvincible(false);
        m_player->SetUnlimitedBullet(false);
        StopPlayerJingle(PLAYER_JINGLE_INVINCIBLE);
    }
}

Barrier::Barrier(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_impl(new BarrierImpl(player)) {
    m_name = "Barrier";
}

Barrier::~Barrier() {}

void Barrier::Update(float dt) {
    m_impl->Update(dt);
}

void Barrier::HandleItem(ItemKind item) {
    m_impl->HandleItem(this, item);
}

void Barrier::ClearBarrier() {
    m_impl->ClearBarrier();
}

void Barrier::ClearBarrierImmediate() {
    m_impl->ClearBarrierImmediate();
}

} // namespace Player
