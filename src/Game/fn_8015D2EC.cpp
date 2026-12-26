#include "Game/CharaColliAttack.h"
#include "Game/UnkWorld_80021B08.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionResult;

/* Collision-hit, attacker-lookup and segment-probe helpers (placeholder file name; original TU name
 * unknown). Behaviour of all five functions is inferred from their bodies and callers. */

extern "C" {

bool fn_8015D61C(Vector3 *hit, const Vector3 &start, const Vector3 &end) {
    bool found = false;
    Line segment(start, end);
    CollisionResult *node = ProbeWorldSingleton::Instance()->fn_80021E24(&segment, 1, 8, 0, 0);
    if (node != NULL) {
        if (node->GetHit() != NULL) {
            if (hit != NULL) {
                *hit = node->GetHit()->GetPoint();
            }
            found = true;
        }
        delete node;
    }
    return found;
}

boost::shared_ptr<CharInfo>
fn_8015D570(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {
    boost::shared_ptr<CharInfo> result;
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack(
        param->field_0x0.lock());
    if (attack.get() != NULL) {
        result = attack->m_owner.lock();
    }
    return result;
}

bool fn_8015D4E4(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {
    boost::shared_ptr<CharInfo> attacker(fn_8015D570(param));
    if (attacker.get() != NULL && (attacker->GetId() == CharInfo::ID_PLAYER ||
                                   attacker->GetId() == CharInfo::ID_INTERNAL_OPTION ||
                                   attacker->GetId() == CharInfo::ID_EXTERNAL_OPTION)) {
        return true;
    }
    return false;
}

bool fn_8015D3E8(SonicteamUSA::System::Collision::CollisionResultList *hits) {
    if (hits != NULL) {
        for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); it++) {
            boost::shared_ptr<CharInfo> info(
                WorldSingleton::Instance()->fn_800C4568(it.node->GetTarget()).lock());
            if (info.get() != NULL && info->IsPlayerOrNpc()) {
                return true;
            }
        }
    }
    return false;
}

bool fn_8015D2EC(SonicteamUSA::System::Collision::CollisionResultList *hits) {
    if (hits != NULL) {
        for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); it++) {
            boost::shared_ptr<CharInfo> info(
                WorldSingleton::Instance()->fn_800C4568(it.node->GetTarget()).lock());
            if (info.get() != NULL && info->IsPlayerCharacter()) {
                return true;
            }
        }
    }
    return false;
}

} // extern "C"
