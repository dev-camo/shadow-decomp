/* The Boss Sonic restart control. The file name and the class's unnamed namespace come from the
 * RTTI name "@unnamed@BossSonicControlRestart_cpp@::ControlRestart" (USA (GUPE8P) 0x80510ACC),
 * with Player::Control::ControlBase as its only direct base. Member and non-virtual method names
 * are inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/BossSonic/BossSonicControlRestart.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerControl.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Math/Geometry.h"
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
 * control Restart of Boss Sonic, 0x1C bytes. It lets Boss Sonic disappear, warps it to the restart
 * position that is farthest from m_work->m_target, lets it appear there and changes back to the
 * control Npc.
 *
 * Preconditions (unchecked in the bytes): m_work is non-null, and m_work->m_npc locks to a live
 * Player::Npc::Npc whose controller (0x224) is non-null; whenever npc->m_self resolves to a
 * Player::PlayerBase, that player's m_executer must be non-null, because WarpCharacter uses its
 * behaviour. */
class ControlRestart : public ControlBase {
  public:
    ControlRestart(const boost::shared_ptr<BossSonicWork> &work);
    virtual ~ControlRestart();
    /* Lets the NPC disappear. Neither argument is read. */
    virtual void Initialize(Player::Control::Type::Id previousId, const InitializeArgs &args);
    /* No-op. */
    virtual void Finalize(Player::Control::Type::Id nextId);
    /* Once the NPC is gone: warps it to SelectRestartPosition with zero rotation, lets it appear
     * and changes to the control Npc. The argument is not read. */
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
    npc->Disappear();
}

void ControlRestart::Finalize(Player::Control::Type::Id) {}

void ControlRestart::Update(float) {
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    if (npc->GetDisappearRatio() >= 1.0f) {
        WarpCharacter(npc->m_self, SelectRestartPosition(), Angle3(0.0f, 0.0f, 0.0f));
        npc->Appear();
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
