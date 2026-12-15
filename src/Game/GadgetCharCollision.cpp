/* GadgetCharCollision (class name from the RTTI of its shared pointer's counter; the file name is
 * inferred from it): the object that passes a gadget probe's hits to the gadget's callbacks, and
 * the functions that create and update it. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/GadgetCharCollision.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultList;

GadgetCharCollision::GadgetCharCollision(boost::shared_ptr<CharaColliBase> probe) {
    m_probe = probe;
    m_flags = 0;
    field_0x30 = 0.0f;
    field_0x34.clear();
}

GadgetCharCollision::~GadgetCharCollision() {
    field_0x34.clear();
    if (m_probe) {
        fn_800C78B0(WorldSingleton::Instance(), &m_probe);
    }
}

extern "C" void fn_8015BE9C(GadgetCharCollision *target, float dt) {
    if ((target->m_flags & 1) == 0 && (target->m_flags & 2) == 0) {
        GadgetColliDetectArgs args;
        CollisionResultList *hits = target->m_probe->GetHits();
        if (hits != 0 && hits->field_0x4 > 0) {
            if (target->field_0x34.size() == 0 || !fn_8015BB28(target, hits)) {
                if ((target->m_flags & 4) == 0) {
                    if (!target->field_0xC.IsEmpty()) {
                        args.m_hits = hits;
                        target->field_0xC.Call(args);
                    }
                    target->m_flags |= 4;
                }
                if (!target->field_0x0.IsEmpty()) {
                    args.m_hits = hits;
                    target->field_0x0.Call(args);
                }
            }
        } else if ((target->m_flags & 4) != 0) {
            if (!target->field_0x18.IsEmpty()) {
                args.m_hits = 0;
                target->field_0x18.Call(args);
            }
            target->m_flags &= ~4;
        }
    }
    if ((target->m_flags & 1) != 0) {
        if (target->field_0x30 > 0.0f) {
            target->field_0x30 -= dt;
        } else {
            target->m_flags &= ~1;
        }
    }
}

extern "C" void fn_8015BE64(GadgetCharCollision *target) {
    if (target->m_probe) {
        target->m_probe->UnkSlot26();
    }
}

extern "C" void fn_8015BDC4(GadgetCharCollision *target, int arg0, int arg1) {
    std::pair<s32, s32> type;
    type.first = arg0;
    type.second = arg1;
    target->field_0x34.push_back(type);
}

extern "C" bool fn_8015BB28(GadgetCharCollision *target, CollisionResultList *hits) {
    UnkProbeIterator_80027374 iterator(hits->fn_8001EE04());
    boost::weak_ptr<CharaColliBase> collider;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator.node != hits->fn_8001EDEC(); fn_80027398(&iterator)) {
        collider = fn_800587A0(&iterator.node->target);
        if (boost::shared_ptr<CharaColliBase> probe = collider.lock()) {
            ownerRef = fn_800C4568(WorldSingleton::Instance(), probe);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                bool ignored = false;
                std::vector<std::pair<s32, s32> >::iterator it = target->field_0x34.begin();
                for (; it != target->field_0x34.end(); it++) {
                    /* The locals are int, the parameter type of fn_8015BDC4, which adds the pairs.
                     * Matching workaround: with these locals and the two accessors the original's
                     * loads and registers come out (USA (GUPE8P) 0x8015BC4C-0x8015BC64); with s32
                     * locals six words differ, and with only one of the accessors three.
                     * Revisit when the original accessors at 0x5C and 0x50 are identified (see
                     * CharInfo.h). */
                    const int first = it->first;
                    if (charInfo->GetField0x5C() != first) {
                        continue;
                    }
                    const int second = it->second;
                    if (charInfo->GetField0x50() == second) {
                        ignored = true;
                    }
                }
                if (!ignored) {
                    return false;
                }
            }
        }
    }
    return true;
}

extern "C" boost::shared_ptr<GadgetCharCollision>
fn_8015B8C4(boost::shared_ptr<CharaColliBase> probe) {
    boost::shared_ptr<GadgetCharCollision> target =
        boost::shared_ptr<GadgetCharCollision>(new GadgetCharCollision(probe));
    return target;
}
