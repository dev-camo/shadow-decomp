/* Player::Barrier (class name and Task base from RTTI at USA (GUPE8P) 0x80510B48) and its
 * 0x18-byte implementation object (Player::UnkBarrierObject_8033E5F8, placeholder name): manages
 * the player's normal/heat/magnet barriers and invincibility effect/timer. File name inferred
 * from Player::Barrier and sibling files PlayerBarrierHeatEffect.cpp and
 * PlayerBarrierMagnetEffect.cpp. Member and non-placeholder method names are inferred. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerBarrier.h"
#include "Game/ActStageController.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerBarrierHeatEffect.h"
#include "Game/PlayerBarrierMagnetEffect.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerMotion.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkSoundManager_80053164.h"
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

/* Table indexed by barrier kind (0 = none, 1 = normal, 2 = heat, 3 = magnet); names inferred. */
static const BarrierEffectEntry s_barrierEntries[4] = {
    {-1, 0},
    {0x22E, 0},
    {0x238, fn_8033FBA0},
    {0x231, fn_8034064C},
};

} // namespace

/* The 0x18-byte implementation owned by Player::Barrier via boost::scoped_ptr (placeholder class
 * name; original name is unknown). Preconditions (unchecked in the bytes): m_player must be
 * non-null; when m_player->field_0x230 is non-null, m_player->field_0x23C must also be non-null
 * on effect-start paths (StartInvincibility and SetBarrierKind), and non-expired EffectElement
 * weak pointers in field_0x230->field_0x28[1..2] must remain live until lock(). Any non-null
 * m_barrierTask must stay live until EndBarrier() clears it on clear or replacement (destruction
 * clears m_barrierTask first). Sound manager / jingle audio must stay live across barrier
 * activation (fn_801D560C) and invincibility jingle start/stop (fn_801D3888 / fn_801D3838,
 * including expiry in Update and teardown in ~UnkBarrierObject_8033E5F8). Heat/magnet task
 * creation inherits the preconditions of fn_8033FBA0 / fn_8034064C. */
class UnkBarrierObject_8033E5F8 {
  public:
    UnkBarrierObject_8033E5F8(const boost::shared_ptr<PlayerBase> &player);
    ~UnkBarrierObject_8033E5F8();

    void Update(float dt);
    void HandleItem(Task *parent, int itemKind);
    void ClearBarrier();
    void ClearBarrierImmediate();
    void SetBarrierKind(Task *parent, int kind);
    void EndBarrier();
    void EndBarrierImmediate();
    void StartInvincibility();
    void EndInvincibility();

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ Task *m_barrierTask;
    /* 0x0C */ UnkBitFlags_80014E04 m_flags;
    /* 0x10 */ int m_barrierKind;
    /* 0x14 */ float m_invincibleTimer;
};
CHECK_SIZEOF(UnkBarrierObject_8033E5F8, 0x18);

UnkBarrierObject_8033E5F8::UnkBarrierObject_8033E5F8(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), m_flags() {
    m_barrierTask = 0;
    m_barrierKind = 0;
    m_invincibleTimer = 0.0f;
}

/* Clears m_barrierTask before EndBarrierImmediate() so destruction does not touch child tasks
 * (the Task tree owns and destroys them separately).
 * Matching workaround: #pragma auto_inline on keeps boost::checked_delete<UnkBarrierObject_8033E5F8>
 * out of line in boost::scoped_ptr<UnkBarrierObject_8033E5F8>::~scoped_ptr under -inline noauto
 * (without it, ~scoped_ptr expands checked_delete inline; same pattern as PlayerManage.cpp and
 * PlayerShadowMotionEye.cpp). Revisit if a global flag or cleaner compiler setting reproduces it. */
#pragma auto_inline on
UnkBarrierObject_8033E5F8::~UnkBarrierObject_8033E5F8() {
    m_barrierTask = 0;
    EndBarrierImmediate();
    EndInvincibility();
}
#pragma auto_inline reset

void UnkBarrierObject_8033E5F8::Update(float dt) {
    if (m_flags.Test(0)) {
        m_invincibleTimer -= dt;
        if (m_invincibleTimer <= 0.0f) {
            EndInvincibility();
        }
        /* As in the original, the true branch tests bit 1 and discards the result; bit 1 is never
         * set in this TU. */
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x22) ||
            fn_8006CD78(m_player->field_0xA8.field_0x0, 0x23)) {
            m_flags.Test(1);
        } else if (m_flags.Test(1)) {
            EndInvincibility();
        }
    }

    if (m_player->field_0x230 != 0) {
        boost::weak_ptr< ::Effect::System::EffectElement> &effect =
            m_player->field_0x230->field_0x28[1];
        if (!effect.expired()) {
            if (m_player->fn_80073A20()) {
                effect.lock()->SetFlags(::Effect::System::ELEMENT_FLAG_8);
            } else {
                effect.lock()->ClearFlags(::Effect::System::ELEMENT_FLAG_8);
            }
        }
    }
}

void UnkBarrierObject_8033E5F8::HandleItem(Task *parent, int itemKind) {
    switch (itemKind) {
    case 1:
        SetBarrierKind(parent, 1);
        break;
    case 2:
        SetBarrierKind(parent, 2);
        break;
    case 3:
        SetBarrierKind(parent, 3);
        break;
    case 4:
        StartInvincibility();
        break;
    }
}

void UnkBarrierObject_8033E5F8::ClearBarrier() {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x20)) {
        EndBarrier();
    }
}

void UnkBarrierObject_8033E5F8::ClearBarrierImmediate() {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x20)) {
        EndBarrierImmediate();
    }
}

void UnkBarrierObject_8033E5F8::SetBarrierKind(Task *parent, int kind) {
    if (m_player->field_0x230 == 0) {
        return;
    }

    if (m_barrierKind != kind) {
        EndBarrier();
        m_barrierKind = kind;
        fn_80076CA8(m_player->field_0xA8.field_0x0, 0x20);

        if (s_barrierEntries[m_barrierKind].effectId >= 0) {
            if (m_player->field_0x230 != 0) {
                boost::weak_ptr< ::Effect::System::EffectElement> &effect =
                    m_player->field_0x230->field_0x28[1];
                if (!effect.expired()) {
                    effect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
                }
                effect =
                    fn_800A2854(m_player->field_0x23C, 1, s_barrierEntries[m_barrierKind].effectId);
            }
        }

        if (s_barrierEntries[m_barrierKind].createTask != 0) {
            m_barrierTask = s_barrierEntries[m_barrierKind].createTask(parent, m_player);
        }
    }

    fn_801D560C(fn_80053164(), 0xE01E, 0, 0);
}

void UnkBarrierObject_8033E5F8::EndBarrier() {
    if (m_player->field_0x230 != 0) {
        boost::weak_ptr< ::Effect::System::EffectElement> &effect =
            m_player->field_0x230->field_0x28[1];
        if (!effect.expired()) {
            effect.lock()->SetFlags(::Effect::System::ELEMENT_STOP_REQUESTED);
        }
    }

    if (m_barrierTask != 0) {
        m_barrierTask->m_flags |= 1;
        m_barrierTask = 0;
    }

    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x20);
    m_barrierKind = 0;
}

void UnkBarrierObject_8033E5F8::EndBarrierImmediate() {
    if (m_player->field_0x230 != 0) {
        boost::weak_ptr< ::Effect::System::EffectElement> &effect =
            m_player->field_0x230->field_0x28[1];
        if (!effect.expired()) {
            effect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
        }
    }
    EndBarrier();
}

void UnkBarrierObject_8033E5F8::StartInvincibility() {
    if (m_player->field_0x230 != 0 && !m_flags.Test(0)) {
        m_flags.Set(0);
        fn_8007939C(m_player.get(), true);
        fn_80079334(m_player.get(), true);

        if (!m_player->field_0x230->field_0x28[2].expired()) {
            m_player->field_0x230->field_0x28[2].lock()->ClearFlags(
                ::Effect::System::ELEMENT_ACTIVE);
        }
        m_player->field_0x230->field_0x28[2] = fn_800A2854(m_player->field_0x23C, 1, 0x26D);

        if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x22) &&
            !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x23)) {
            fn_801D3888(5);
        }
    }

    m_invincibleTimer = 15.0f;
}

void UnkBarrierObject_8033E5F8::EndInvincibility() {
    if (m_player->field_0x230 != 0 && !m_player->field_0x230->field_0x28[2].expired()) {
        m_player->field_0x230->field_0x28[2].lock()->SetFlags(
            ::Effect::System::ELEMENT_STOP_REQUESTED);
    }

    if (m_flags.Test(0)) {
        m_flags.Reset(0);
        m_flags.Reset(1);
        m_invincibleTimer = 0.0f;
        fn_8007939C(m_player.get(), false);
        fn_80079334(m_player.get(), false);
        fn_801D3838(5);
    }
}

Barrier::Barrier(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), field_0x28(new UnkBarrierObject_8033E5F8(player)) {
    m_name = "Barrier";
}

Barrier::~Barrier() {}

void Barrier::Update(float dt) {
    field_0x28->Update(dt);
}

void Barrier::fn_8033DD04(int arg0) {
    field_0x28->HandleItem(this, arg0);
}

void Barrier::fn_8033DCE0() {
    field_0x28->ClearBarrier();
}

void Barrier::fn_8033DCBC() {
    field_0x28->ClearBarrierImmediate();
}

} // namespace Player
