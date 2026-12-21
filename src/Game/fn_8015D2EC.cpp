#include "Game/CharaColliAttack.h"
#include "Game/UnkWorld_80021B08.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionResult;

/* Collision-hit, attacker-lookup and segment-probe helpers (placeholder file name; original TU name
 * unknown). Behaviour of all five functions is inferred from their bodies and callers. */

extern "C" {

bool fn_8015D61C(Fn8040Vector3 *hit, const Fn8040Vector3 &start, const Fn8040Vector3 &end) {
    bool found = false;
    Line segment(start, end);
    CollisionResult *node = fn_80021E24(ProbeWorldSingleton::Instance(), &segment, 1, 8, 0, 0);
    if (node != NULL) {
        if (node->hit != NULL) {
            if (hit != NULL) {
                *hit = *fn_8001E9BC(node->hit);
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
    if (attacker.get() != NULL &&
        (attacker->field_0x50 == 1 || attacker->field_0x50 == 2 || attacker->field_0x50 == 3)) {
        return true;
    }
    return false;
}

bool fn_8015D3E8(SonicteamUSA::System::Collision::CollisionResultList *hits) {
    if (hits != NULL) {
        for (UnkProbeIterator_80027374 it(hits->fn_8001EE04()); it != hits->fn_8001EDEC();
             fn_80027374(&it, 0)) {
            boost::shared_ptr<CharInfo> info(
                fn_800C4568(WorldSingleton::Instance(), fn_800587A0(&it.node->target)).lock());
            if (info.get() != NULL && info->fn_80078B2C()) {
                return true;
            }
        }
    }
    return false;
}

bool fn_8015D2EC(SonicteamUSA::System::Collision::CollisionResultList *hits) {
    if (hits != NULL) {
        for (UnkProbeIterator_80027374 it(hits->fn_8001EE04()); it != hits->fn_8001EDEC();
             fn_80027374(&it, 0)) {
            boost::shared_ptr<CharInfo> info(
                fn_800C4568(WorldSingleton::Instance(), fn_800587A0(&it.node->target)).lock());
            if (info.get() != NULL && info->fn_80078B44()) {
                return true;
            }
        }
    }
    return false;
}

} // extern "C"
