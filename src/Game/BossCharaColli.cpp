/* BossCharaColli (RTTI name). The file, method and member names are inferred.
 * The definitions run in reverse address order because MWCC defers inlining. */
#include "Game/BossCharaColli.h"
#include "Game/BossVarParam.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/BossCharaColliImpl.h"
#include "Game/GameState.h"
#include "Game/SharedList.h"
#include "Game/ResourceManager.h"
#include "Game/CollisionManager.h"
#include "Game/CharaColliManager.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The boss's resource is registered under key RESOURCE_BOSS (for example by HeavyDog0410's
 * descriptor hook). */
BossCharaColli::Impl::Impl(BossVarParam *param) : m_param(param), m_prevDamageDisabled(1) {
    if (m_param->m_charInfo.get() != 0 && m_param->m_motion != 0) {
        boost::shared_ptr<CharaColliBase> colli;
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        const BossCollisionDesc *record = m_param->m_paramTable->collisions;

        if (record != 0) {
            while (record->ranges != 0 || record->collisionDataIndex != -1) {
                if (record->ranges != 0) {
                    colli = manager->CreateGeneralBone(m_param->m_charInfo, record->ranges,
                                                       m_param->m_motion, record->cullingGroup, 0);
                }
                if (record->collisionDataIndex != -1) {
                    void *collision = ResourceManager::Instance()->GetData(
                        RESOURCE_BOSS, record->collisionDataIndex);
                    colli = manager->CreateGeneralBone(m_param->m_charInfo, collision,
                                                       m_param->m_motion, record->cullingGroup, 0);
                }
                if (colli.get() != 0) {
                    colli->SetWantsHitInfo(true);
                    m_collis.PushBack(colli);

                    boost::weak_ptr<CharaColliAttack> attackWeak = manager->CreateAttack(colli);
                    boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();

                    if (attack.get() != 0) {
                        attack->m_damage = record->damage;
                        attack->m_strength = record->strength;
                        attack->m_kindFlags = record->kindFlags;
                        attack->m_attackEnabled = record->canAttack;
                        attack->m_defense = record->defense;
                        attack->m_damageEnabled = record->canBeHit;
                    }
                }
                record++;
            }
        }
    }
    param->m_charaColli = this;
}

BossCharaColli::Impl::~Impl() {
    if (m_collis.Size() > 0) {
        m_collis.Clear();
    }
    m_param->m_charaColli = 0;
}

void BossCharaColli::Impl::Update(float dt) {
    SharedList<CharaColliBase>::Iterator it;
    const BossCollisionDesc *record = m_param->m_paramTable->collisions;
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    for (it = m_collis.Begin(); it != m_collis.End(); it++) {
        if (*it) {
            if (m_prevDamageDisabled != m_param->m_damageDisabled) {
                boost::weak_ptr<CharaColliAttack> attackWeak = manager->GetAttack(*it);
                boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();

                if (attack.get() != 0) {
                    if (m_param->m_damageDisabled != 0) {
                        attack->m_damageEnabled = false;
                    } else {
                        attack->m_damageEnabled = record->canBeHit;
                    }
                    if (m_param->m_battleActive != 0) {
                        attack->m_attackEnabled = true;
                    } else {
                        attack->m_attackEnabled = false;
                    }
                }
            }
            record++;
        }
    }
    m_prevDamageDisabled = m_param->m_damageDisabled;

    const BossPushSphereDesc *sphereRecord = m_param->m_paramTable->pushSphere;
    if (sphereRecord != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_param->m_charInfo->m_position);
        matrix.RotateZ(m_param->m_charInfo->m_rotation.z);
        matrix.RotateY(m_param->m_charInfo->m_rotation.y);
        matrix.RotateX(m_param->m_charInfo->m_rotation.x);

        Vector3 center = matrix * *sphereRecord->center;
        Sphere sphere(&center, sphereRecord->radius);
        CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
            &sphere, COLLISION_QUERY_LAND, CULLING_GROUP_BOSS, 0, 0, 0);

        if (hits != 0) {
            Vector3 push(g_zeroVector);
            CollisionResultIterator iterator;

            for (iterator = hits->Begin(); iterator != hits->End(); iterator++) {
                CollisionDetail *detail = (*iterator)->GetDetail();
                if (detail != 0) {
                    Vector3 normal(detail->GetFaceNormal());

                    normal *= -detail->m_info.GetSeparation();
                    push += normal;
                }
            }
            push.x *= m_param->m_pushRatioX;
            push.y *= m_param->m_pushRatioY;
            push.z *= m_param->m_pushRatioZ;
            m_param->m_charInfo->m_position += push;
            delete hits;
        }
    }
}

BossCharaColli::BossCharaColli(Task *parent, BossVarParam *param)
    : Task(parent), m_impl(new Impl(param)) {
    m_name = "CharaColli";
}

BossCharaColli::~BossCharaColli() {}

void BossCharaColli::Update(float dt) {
    m_impl->Update(g_gameState.frameTime.character.time);
}
