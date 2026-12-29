/* BossCharaColli (class name from RTTI): a task that BossCtrl's object creates for a boss, with
 * its object UnkBossCharaColliImpl_8017956C (placeholder name). File name inferred from the class.
 * Method and member names are inferred. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/BossCharaColli.h"
#include "Game/BossVarParam.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/UnkBossCharaColliImpl_8017956C.h"
#include "Game/GameState.h"
#include "Game/UnkPtrList_80028B30.h"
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
UnkBossCharaColliImpl_8017956C::UnkBossCharaColliImpl_8017956C(BossVarParam *param)
    : m_param(param), field_0x14(1) {
    if (m_param->m_charInfo.get() != 0 && m_param->m_motion != 0) {
        boost::shared_ptr<CharaColliBase> probe;
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        const BossCollisionDesc *record = m_param->m_paramTable->collisions;

        if (record != 0) {
            while (record->ranges != 0 || record->collisionDataIndex != -1) {
                if (record->ranges != 0) {
                    probe = manager->CreateGeneralBone(m_param->m_charInfo, record->ranges,
                                                       m_param->m_motion, record->cullingGroup, 0);
                }
                if (record->collisionDataIndex != -1) {
                    void *collision = ResourceManager::Instance()->GetData(
                        RESOURCE_BOSS, record->collisionDataIndex);
                    probe = manager->CreateGeneralBone(m_param->m_charInfo, collision,
                                                       m_param->m_motion, record->cullingGroup, 0);
                }
                if (probe.get() != 0) {
                    probe->SetWantsHitInfo(true);
                    m_probes.PushBack(probe);

                    boost::weak_ptr<CharaColliAttack> attackWeak = manager->CreateAttack(probe);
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

UnkBossCharaColliImpl_8017956C::~UnkBossCharaColliImpl_8017956C() {
    if (m_probes.Size() > 0) {
        m_probes.Clear();
    }
    m_param->m_charaColli = 0;
}

void UnkBossCharaColliImpl_8017956C::Update(float arg) {
    UnkPtrList_80028B30<CharaColliBase>::Iterator it;
    const BossCollisionDesc *record = m_param->m_paramTable->collisions;
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    for (it = m_probes.Begin(); it != m_probes.End(); it++) {
        if (*it) {
            if (field_0x14 != m_param->m_damageDisabled) {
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
    field_0x14 = m_param->m_damageDisabled;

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
    : Task(parent), m_impl(new UnkBossCharaColliImpl_8017956C(param)) {
    m_name = "CharaColli";
}

BossCharaColli::~BossCharaColli() {}

void BossCharaColli::Update(float dt) {
    m_impl->Update(g_gameState.frameTime.character.time);
}
