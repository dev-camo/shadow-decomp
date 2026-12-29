/* GadgetCharCollision (class name from the RTTI of its shared pointer's counter; the file name is
 * inferred from it): the object that passes a gadget probe's hits to the gadget's callbacks.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/GadgetCharCollision.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionResultList.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

GadgetCharCollision::GadgetCharCollision(boost::shared_ptr<CharaColliBase> probe) {
    m_probe = probe;
    m_flags = 0;
    m_noCallbackTime = 0.0f;
    m_ignoredCharTypes.clear();
}

GadgetCharCollision::~GadgetCharCollision() {
    m_ignoredCharTypes.clear();
    if (m_probe) {
        CharaColliManagerSingleton::Instance()->Release(&m_probe);
    }
}

void GadgetCharCollision::Update(float dt) {
    if ((m_flags & FLAG_NO_CALLBACKS_FOR_TIME) == 0 && (m_flags & FLAG_NO_CALLBACKS) == 0) {
        GadgetColliDetectArgs args;
        CollisionResultList *hits = m_probe->GetHits();
        if (hits != 0 && hits->Size() > 0) {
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
    if (m_probe) {
        m_probe->DrawDebug();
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
        if (boost::shared_ptr<CharaColliBase> probe = collider.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(probe);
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
CreateGadgetCharCollision(boost::shared_ptr<CharaColliBase> probe) {
    boost::shared_ptr<GadgetCharCollision> collision =
        boost::shared_ptr<GadgetCharCollision>(new GadgetCharCollision(probe));
    return collision;
}
