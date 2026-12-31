/* GadgetCharCollision (class name from the RTTI of its shared pointer's counter; the file name is
 * inferred from it): the object that passes the hits of a gadget's collision object to the gadget's
 * callbacks. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionResultList.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

GadgetCharCollision::GadgetCharCollision(boost::shared_ptr<CharaColliBase> colli) {
    m_colli = colli;
    m_flags = 0;
    m_noCallbackTime = 0.0f;
    m_ignoredCharTypes.clear();
}

GadgetCharCollision::~GadgetCharCollision() {
    m_ignoredCharTypes.clear();
    if (m_colli) {
        CharaColliManagerSingleton::Instance()->Release(&m_colli);
    }
}

void GadgetCharCollision::Update(float dt) {
    if ((m_flags & FLAG_NO_CALLBACKS_FOR_TIME) == 0 && (m_flags & FLAG_NO_CALLBACKS) == 0) {
        GadgetColliDetectArgs args;
        CollisionResultList *hits = m_colli->GetHits();
        if (hits && hits->Size() > 0) {
            if (m_ignoredCharTypes.size() == 0 || !AreAllIgnored(hits)) {
                if ((m_flags & FLAG_TOUCHING) == 0) {
                    if (!m_collisionStartCallback.IsEmpty()) {
                        args.m_hits = hits;
                        m_collisionStartCallback(args);
                    }
                    m_flags |= FLAG_TOUCHING;
                }
                if (!m_collisionCallback.IsEmpty()) {
                    args.m_hits = hits;
                    m_collisionCallback(args);
                }
            }
        } else if ((m_flags & FLAG_TOUCHING) != 0) {
            if (!m_collisionEndCallback.IsEmpty()) {
                args.m_hits = 0;
                m_collisionEndCallback(args);
            }
            m_flags &= ~FLAG_TOUCHING;
        }
    }
    if ((m_flags & FLAG_NO_CALLBACKS_FOR_TIME) != 0) {
        if (m_noCallbackTime > 0.0f) {
            m_noCallbackTime -= dt;
        } else {
            m_flags &= ~FLAG_NO_CALLBACKS_FOR_TIME;
        }
    }
}

void GadgetCharCollision::DrawDebug() {
    if (m_colli) {
        m_colli->DrawDebug();
    }
}

void GadgetCharCollision::IgnoreCharType(CharInfo::Category category, CharInfo::Id id) {
    std::pair<CharInfo::Category, CharInfo::Id> type;
    type.first = category;
    type.second = id;
    m_ignoredCharTypes.push_back(type);
}

bool GadgetCharCollision::AreAllIgnored(CollisionResultList *hits) {
    CollisionResultIterator iterator(hits->Begin());
    boost::weak_ptr<CharaColliBase> collider;
    boost::weak_ptr<CharInfo> ownerRef;

    for (; iterator != hits->End(); ++iterator) {
        collider = (*iterator)->GetTarget();
        if (boost::shared_ptr<CharaColliBase> colli = collider.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(colli);
            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                bool ignored = false;
                std::vector<std::pair<CharInfo::Category, CharInfo::Id> >::iterator it =
                    m_ignoredCharTypes.begin();
                for (; it != m_ignoredCharTypes.end(); it++) {
                    if (charInfo->GetCategory() == it->first && charInfo->GetId() == it->second) {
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

boost::shared_ptr<GadgetCharCollision>
CreateGadgetCharCollision(boost::shared_ptr<CharaColliBase> colli) {
    boost::shared_ptr<GadgetCharCollision> collision =
        boost::shared_ptr<GadgetCharCollision>(new GadgetCharCollision(colli));
    return collision;
}
