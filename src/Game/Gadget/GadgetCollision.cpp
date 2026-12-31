/* Helpers of the gadgets for the hits of a collision object, for attacks and for the world's
 * collision. File name inferred from the contents and from the place in the link, where the gadget
 * files stand in alphabetical order; this one lies between GadgetCharInfo.cpp and
 * GadgetCommand.cpp. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionManager.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

bool ProbeSegment(Vector3 *hit, const Vector3 &start, const Vector3 &end) {
    bool found = false;
    Line segment(start, end);
    CollisionResult *result = CollisionManagerSingleton::Instance()->FindNearestHit(
        &segment, COLLISION_QUERY_LAND, CULLING_GROUP_8, 0, 0);
    if (result) {
        if (result->GetDetail() != NULL) {
            if (hit) {
                *hit = result->GetDetail()->GetPoint();
            }
            found = true;
        }
        delete result;
    }
    return found;
}

boost::shared_ptr<CharInfo> GetAttacker(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> result;
    boost::shared_ptr<CharaColliAttack> attack(param.m_attacker.lock());
    if (attack) {
        result = attack->m_owner.lock();
    }
    return result;
}

bool IsAttackedByPlayerOrNpc(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> attacker(GetAttacker(param));
    if (attacker && (attacker->GetId() == CharInfo::ID_PLAYER ||
                     attacker->GetId() == CharInfo::ID_INTERNAL_OPTION ||
                     attacker->GetId() == CharInfo::ID_EXTERNAL_OPTION)) {
        return true;
    }
    return false;
}

bool IsTouchedByPlayerOrNpc(CollisionResultList *hits) {
    if (hits) {
        for (CollisionResultIterator it(hits->Begin()); it != hits->End(); it++) {
            boost::shared_ptr<CharInfo> info(
                CharaColliManagerSingleton::Instance()->GetOwner((*it)->GetTarget()).lock());
            if (info && info->IsPlayerOrNpc()) {
                return true;
            }
        }
    }
    return false;
}

bool IsTouchedByPlayerCharacter(CollisionResultList *hits) {
    if (hits) {
        for (CollisionResultIterator it(hits->Begin()); it != hits->End(); it++) {
            boost::shared_ptr<CharInfo> info(
                CharaColliManagerSingleton::Instance()->GetOwner((*it)->GetTarget()).lock());
            if (info && info->IsPlayerCharacter()) {
                return true;
            }
        }
    }
    return false;
}
