/* Player::Npc::BossSonic::BossSonicWork (class name from RTTI) and the members of the objects it
 * holds. The file name is inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Player/BossSonic/BossSonicControlRestart.h"
#include "Game/Common/CharInfo.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/GameState/GameState.h"
#include "Game/Player/PlayerManager.h"

namespace Player {
namespace Npc {
namespace BossSonic {

/* Only this file needs the complete type. No recovered code reads the object; its constructor
 * is empty and not inlined. */
struct UnkObject_8033A8B4 {
    UnkObject_8033A8B4();
    /* Matching workaround: the empty user-declared destructor is inferred. With it,
     * boost::checked_delete<UnkObject_8033A8B4> stays out of line in ~scoped_ptr (USA 0x8033A768,
     * called from 0x8033A73C: null check, then operator delete). An implicit destructor lets
     * ~scoped_ptr expand checked_delete in place. Revisit if the object's real members or
     * destructor are found. */
    ~UnkObject_8033A8B4() {}
};

void WorkState::Request(Action action) {
    if (!m_locked) {
        m_next = action;
    }
}

bool WorkState::HasPending() const {
    return m_next != ACTION_NONE;
}

void WorkState::ApplyPending() {
    m_current = m_next;
    m_next = ACTION_NONE;
}

UnkObject_8033A8B4::UnkObject_8033A8B4() {}

/* Stage 611 takes Diablon's first parameter table, 613 the second and every other stage the
 * third, as DiablonSet::CreateDiablon does. */
BossSonicWork::BossSonicWork(const boost::weak_ptr<Npc> &npc)
    : m_npc(npc), field_0x3C(new UnkObject_8033A8B4) {
    switch (g_gameState.currentStage.stageNumber) {
    case 611:
        m_params = &g_diablonStage611Params;
        break;
    case 613:
        m_params = &g_diablonStage613Params;
        break;
    default:
        m_params = &g_diablonDefaultParams;
        break;
    }
}

BossSonicWork::~BossSonicWork() {}

/* Unchecked contract: m_npc is live. The character pointer is not checked here;
 * PlayerManager::GetNearestPlayer reads its position (offset 0). */
void BossSonicWork::UpdateTarget(float) {
    boost::shared_ptr<CharInfo> self = m_npc.lock();
    m_target = PlayerManager::Instance()->GetNearestPlayer(&self->m_position);
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player
