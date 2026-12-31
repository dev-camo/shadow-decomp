/* Helpers for the collision callbacks of the gadgets, which look for the players and other objects
 * among the hits. File name inferred from the contents and from the place in the link, where the
 * gadget files stand in alphabetical order; this one lies between Gadget.cpp and
 * GadgetCharCollision.cpp. It is neither of the two: a named constant lies in .sdata2 ahead of the
 * class name strings of its file, but g_loopSoundCount lies behind those of Gadget.cpp (USA
 * (GUPE8P) 0x805F4A70), and GadgetCharCollision.cpp has a copy of its own of the weak_ptr
 * conversion that the functions here share. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * Each function takes the collision object of every hit and the character info that
 * CharaColliManager::GetOwner finds for it. */
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionResultList.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* That this belongs here is inferred: it lies between the .sdata2 of Gadget.cpp and that of
 * GadgetCharCollision.cpp, and this file is the only one linked between the two. */
const s16 g_loopSoundCount = 2;

void ForEachHitOfCategory(ColliDetectArgs &args, ColliHitCallback callback, void *context,
                          CharInfo::Category category) {
    CollisionResultList *hits = args.m_hits;
    CollisionResultIterator iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = (*iterator)->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (category == charInfo->GetCategory() && callback) {
                    callback(charInfo, context);
                }
            }
        }
    }
}

bool IsTouchedBy(ColliDetectArgs &args, CharInfo::Category category, CharInfo::Id id) {
    CollisionResultList *hits = args.m_hits;
    CollisionResultIterator iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = (*iterator)->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (category == charInfo->GetCategory() && id == charInfo->GetId()) {
                    return true;
                }
            }
        }
    }
    return false;
}

void ForEachRecoverableHit(ColliDetectArgs &args, ColliHitCallback callback, void *context) {
    CollisionResultList *hits = args.m_hits;
    CollisionResultIterator iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = (*iterator)->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->CanRecover() && callback) {
                    callback(charInfo, context);
                }
            }
        }
    }
}

bool IsTouchedByPlayerOrNpc(ColliDetectArgs &args) {
    CollisionResultList *hits = args.m_hits;
    CollisionResultIterator iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = (*iterator)->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->IsPlayerOrNpc()) {
                    return true;
                }
            }
        }
    }
    return false;
}

void ForEachPlayerOrNpcHit(ColliDetectArgs &args, ColliHitCallback callback, void *context) {
    CollisionResultList *hits = args.m_hits;
    CollisionResultIterator iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = (*iterator)->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->IsPlayerOrNpc() && callback) {
                    callback(charInfo, context);
                }
            }
        }
    }
}

void ForEachPlayerCharacterHit(ColliDetectArgs &args, ColliHitCallback callback, void *context) {
    CollisionResultList *hits = args.m_hits;
    CollisionResultIterator iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = (*iterator)->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->IsPlayerCharacter() && callback) {
                    callback(charInfo, context);
                }
            }
        }
    }
}

bool IsTouchedByPlayer(ColliDetectArgs &args) {
    CollisionResultList *hits = args.m_hits;
    CollisionResultIterator iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = (*iterator)->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->IsPlayer()) {
                    return true;
                }
            }
        }
    }
    return false;
}

void ForEachPlayerHit(ColliDetectArgs &args, ColliHitCallback callback, void *context) {
    CollisionResultList *hits = args.m_hits;
    CollisionResultIterator iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = (*iterator)->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->IsPlayer() && callback) {
                    callback(charInfo, context);
                }
            }
        }
    }
}
