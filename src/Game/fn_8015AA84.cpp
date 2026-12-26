/* The walks over the hits of a collision callback's arguments (declared in
 * Game/GadgetCharCollision.h). The original file name is unknown; the unit is named after
 * its first function. The code from fn_8015B8C4 on calls its own local copy of the weak_ptr
 * converting constructor that these walks share, so it belongs to another file; whether the
 * walks start a file or continue the Gadget code before them is not established. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first).
 *
 * Each walk takes the collision object of every hit, and for each one that still locks, the
 * character info that fn_800C4568 finds for it; a hit is skipped when either does not lock. */
#include "Game/CharInfo.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharCollision.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultList;

/* That this belongs here is inferred: its .sdata2 (USA (GUPE8P) 0x805F4A80) lies between those of
 * Gadget.cpp and GadgetCharCollision.cpp, and this file is the only one linked between the two. */
const s16 lbl_805F4A80 = 2;

extern "C" void fn_8015B70C(ColliDetectArgs *args, ColliHitCallback callback, void *context,
                            CharInfo::Category category) {
    CollisionResultList *hits = args->m_hits;
    UnkProbeIterator_80027374 iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = iterator.node->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = WorldSingleton::Instance()->fn_800C4568(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (category == charInfo->GetCategory() && callback != 0) {
                    callback(charInfo, context);
                }
            }
        }
    }
}

extern "C" bool fn_8015B544(ColliDetectArgs &args, CharInfo::Category category, CharInfo::Id id) {
    CollisionResultList *hits = args.m_hits;
    UnkProbeIterator_80027374 iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = iterator.node->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = WorldSingleton::Instance()->fn_800C4568(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (category == charInfo->GetCategory() && id == charInfo->GetId()) {
                    return true;
                }
            }
        }
    }
    return false;
}

extern "C" void fn_8015B384(ColliDetectArgs *args, ColliHitCallback callback, void *context) {
    CollisionResultList *hits = args->m_hits;
    UnkProbeIterator_80027374 iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = iterator.node->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = WorldSingleton::Instance()->fn_800C4568(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->CanRecover() && callback != 0) {
                    callback(charInfo, context);
                }
            }
        }
    }
}

extern "C" bool fn_8015B1C4(ColliDetectArgs &args) {
    CollisionResultList *hits = args.m_hits;
    UnkProbeIterator_80027374 iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = iterator.node->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = WorldSingleton::Instance()->fn_800C4568(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->IsPlayerOrNpc()) {
                    return true;
                }
            }
        }
    }
    return false;
}

extern "C" void fn_8015B004(ColliDetectArgs *args, ColliHitCallback callback, void *context) {
    CollisionResultList *hits = args->m_hits;
    UnkProbeIterator_80027374 iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = iterator.node->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = WorldSingleton::Instance()->fn_800C4568(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->IsPlayerOrNpc() && callback != 0) {
                    callback(charInfo, context);
                }
            }
        }
    }
}

extern "C" void fn_8015AE44(ColliDetectArgs *args, ColliHitCallback callback, void *context) {
    CollisionResultList *hits = args->m_hits;
    UnkProbeIterator_80027374 iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = iterator.node->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = WorldSingleton::Instance()->fn_800C4568(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->IsPlayerCharacter() && callback != 0) {
                    callback(charInfo, context);
                }
            }
        }
    }
}

extern "C" bool fn_8015AC84(ColliDetectArgs &args) {
    CollisionResultList *hits = args.m_hits;
    UnkProbeIterator_80027374 iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = iterator.node->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = WorldSingleton::Instance()->fn_800C4568(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->IsPlayer()) {
                    return true;
                }
            }
        }
    }
    return false;
}

extern "C" void fn_8015AA84(ColliDetectArgs *args, ColliHitCallback callback, void *context) {
    CollisionResultList *hits = args->m_hits;
    UnkProbeIterator_80027374 iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        target = iterator.node->GetTarget();
        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = WorldSingleton::Instance()->fn_800C4568(collider);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->IsPlayer() && callback != 0) {
                    callback(charInfo, context);
                }
            }
        }
    }
}
