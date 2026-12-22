/* Player::Npc::BossSonic::BossSonicWork (class name from RTTI) and the members of the objects it
 * holds. The file name is inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/BossSonicControlRestart.h"
#include "Game/CharInfo.h"
#include "Game/Diablon.h"
#include "Game/Npc.h"
#include "Game/PlayerManage.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80074194.h"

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
     * ~scoped_ptr expand checked_delete in place, and #pragma auto_inline around the work's
     * destructor does not change that. Revisit if the object's real members or destructor are
     * found. */
    ~UnkObject_8033A8B4() {}
};

void UnkBossSonicWorkState_8033A8DC::fn_8033A8DC(s32 value) {
    if (!field_0x0) {
        field_0x8 = value;
    }
}

bool UnkBossSonicWorkState_8033A8DC::fn_8033A8CC() {
    return field_0x8 != 0;
}

void UnkBossSonicWorkState_8033A8DC::fn_8033A8B8() {
    field_0x4 = field_0x8;
    field_0x8 = 0;
}

UnkObject_8033A8B4::UnkObject_8033A8B4() {}

/* Stage 0x263 takes Diablon's first parameter table, 0x265 the second and every other stage the
 * third, as DiablonSet::CreateDiablon does. */
BossSonicWork::BossSonicWork(const boost::weak_ptr<Npc> &npc)
    : m_npc(npc), field_0x3C(new UnkObject_8033A8B4) {
    switch (lbl_8057D6A0.field_0xA8.field_0x0) {
    case 0x263:
        field_0x2C = &lbl_80558710;
        break;
    case 0x265:
        field_0x2C = &lbl_805587F4;
        break;
    default:
        field_0x2C = &lbl_805588D8;
        break;
    }
}

BossSonicWork::~BossSonicWork() {}

/* Unchecked contract: m_npc is live. The character pointer is not checked here; fn_800A8A7C reads
 * its position (offset 0). */
void BossSonicWork::fn_8033A5D4() {
    boost::shared_ptr<CharInfo> self = m_npc.lock();
    m_target = fn_800A8A7C(UnkManager_80074194::Instance(), &self->m_position);
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player
