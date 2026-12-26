/* The Boss Sonic restart control. The file name and the class's unnamed namespace come from the
 * RTTI name "@unnamed@BossSonicControlRestart_cpp@::ControlRestart" (USA (GUPE8P) 0x80510ACC),
 * with Player::Control::ControlBase as its only direct base. Member and non-virtual method names
 * are inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/BossSonicControlRestart.h"
#include "Game/CharInfo.h"
#include "Game/Npc.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerController.h"
#include "Game/fn_800B8000.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;
using Player::Npc::BossSonic::BossSonicWork;

/* The four arena restart positions (name inferred), initialized at startup by
 * __sinit_BossSonicControlRestart_cpp. */
static const Vector3 s_restartPositions[4] = {
    Vector3(400.0f, 20.0f, 0.0f),
    Vector3(-400.0f, 20.0f, 0.0f),
    Vector3(0.0f, 20.0f, 400.0f),
    Vector3(0.0f, 20.0f, -400.0f),
};

namespace {

/* ControlRestart (class name from RTTI, with Player::Control::ControlBase as its only base): the
 * control with id 4 and name "BossSonicRestart", 0x1C bytes. On entry (Initialize) it sets bit 2 of
 * the NPC's state flags (fn_80073964). While active (Update), once the NPC's fn_80073908() reaches
 * 1.0f it passes npc->m_self, the restart position farthest from m_work->m_target (or
 * s_restartPositions[0] when m_target has expired), and zero rotation to fn_800B8000 (which
 * operates on the character reached through m_self, skips command dispatch if that weak pointer
 * cannot resolve to a Player::PlayerBase, and requires a live m_executer behavior object when it
 * does). Regardless of whether fn_800B8000 dispatches, Update then clears bit 2 (fn_8007393C) and
 * requests control id 2 through the NPC's controller (m_controller), ignoring the controller's
 * return value.
 *
 * Preconditions (unchecked in the bytes): m_work is non-null, and m_work->m_npc locks to a live
 * Player::Npc::Npc whose state (0x290) and controller (0x224) are non-null; whenever npc->m_self
 * resolves to a Player::PlayerBase, that resolved player's m_executer must be non-null. */
class ControlRestart : public ControlBase {
  public:
    ControlRestart(const boost::shared_ptr<BossSonicWork> &work);
    virtual ~ControlRestart();
    /* Sets bit 2 on the NPC via fn_80073964. Neither argument is read. */
    virtual void Initialize(Player::Control::Type::Id previousId, const InitializeArgs &args);
    /* No-op. */
    virtual void Finalize(Player::Control::Type::Id nextId);
    /* When npc->fn_80073908() >= 1.0f, calls fn_800B8000(npc->m_self, SelectRestartPosition(), zero
     * rotation) (skipped internally if m_self does not resolve to a Player::PlayerBase; requires a
     * live m_executer when it does), then unconditionally clears bit 2 (fn_8007393C) and calls
     * npc->m_controller->ChangeControl(InitializeArgs(2)) (ignoring its return value). The argument
     * is not read. */
    virtual void Update(float dt);

    /* Returns the entry of s_restartPositions with the largest squared distance (DistanceSquared)
     * from m_work->m_target->m_position, or s_restartPositions[0] if m_target has expired (name
     * inferred). When m_target is not expired, it must remain live until lock() (the locked
     * CharInfo pointer is dereferenced without a null check). */
    Vector3 SelectRestartPosition();

    /* "BossSonicRestart", passed to ControlBase (name inferred). */
    static const char *s_name;

    /* 0x14 */ boost::shared_ptr<BossSonicWork> m_work;
};
CHECK_SIZEOF(ControlRestart, 0x1C);

const char *ControlRestart::s_name = "BossSonicRestart";

ControlRestart::ControlRestart(const boost::shared_ptr<BossSonicWork> &work)
    : ControlBase(work->m_npc.lock(), s_name, Player::Control::Type::Restart), m_work(work) {}

ControlRestart::~ControlRestart() {}

void ControlRestart::Initialize(Player::Control::Type::Id, const InitializeArgs &) {
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    npc->fn_80073964();
}

void ControlRestart::Finalize(Player::Control::Type::Id) {}

void ControlRestart::Update(float) {
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    if (npc->fn_80073908() >= 1.0f) {
        fn_800B8000(npc->m_self, SelectRestartPosition(), UnkRotation3(0.0f, 0.0f, 0.0f));
        npc->fn_8007393C();
        npc->m_controller->ChangeControl(InitializeArgs(Player::Control::Type::Npc));
    }
}

Vector3 ControlRestart::SelectRestartPosition() {
    if (m_work->m_target.expired()) {
        return s_restartPositions[0];
    }

    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    boost::shared_ptr<CharInfo> target = m_work->m_target.lock();

    float bestDist = -1.0f;
    int bestIndex = 0;
    for (int i = 0; i < 4; ++i) {
        float dist = DistanceSquared(target->m_position, s_restartPositions[i]);
        if (bestDist < dist) {
            bestDist = dist;
            bestIndex = i;
        }
    }
    return s_restartPositions[bestIndex];
}

} // namespace

namespace Player {
namespace Npc {
namespace BossSonic {

ControlBase *CreateControlRestart(const boost::shared_ptr<BossSonicWork> &work) {
    return new ControlRestart(work);
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player
