/* BossCharaColli (class name from RTTI): a task that BossCtrl's object creates for a boss, with
 * its object UnkBossCharaColliImpl_8017956C (placeholder name). File name inferred from the class.
 * Method and member names are inferred. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/BossCharaColli.h"
#include "Game/BossVarParam.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The boss's collision probes. The constructor makes probes only when the variables have a
 * character info and a motion and the table has records at field_0x14; it then walks them up to the
 * one whose shape list is null and whose index is -1: a record makes a probe from its shape list
 * when it has one, then from the boss resource's entry at its index unless that is -1 (replacing
 * the first probe). When the probe is not null, its byte 0x2C is set, it is kept in the list, and
 * fn_800C4374 creates its attack object, which gets the record's settings when the returned pointer
 * locks (it is empty for a probe that fails fn_800C4374's dynamic cast). The constructor moves to
 * the next record after every record, also after one whose null probe it did not keep (USA
 * (GUPE8P) 0x801797BC), while Update takes the records in order from the first and moves to the
 * next one only after a non-null probe (0x801790D8); so once a probe has failed, each later probe is
 * paired in Update with an earlier record than the one that made it. Update writes to an attack
 * object only when the variables' field_0x18 has changed since the last update and the probe's
 * attack object still exists: it sets byte 0x55 to 0, or to the record's field_0x20 when field_0x18
 * is zero, and byte 0x54 to 1 when the variables' field_0x1A is non-zero and to 0 otherwise. It then
 * moves the character info only when the table has a sphere at field_0x1C and fn_80021CA4 returns
 * a list of what the sphere touches: it adds to the position the sum of the push vectors of the
 * list's non-null hits, scaled by the variables' field_0x58, field_0x5C and field_0x60 (behaviour
 * inferred). */
class UnkBossCharaColliImpl_8017956C {
  public:
    UnkBossCharaColliImpl_8017956C(BossVarParam *param);
    ~UnkBossCharaColliImpl_8017956C();
    void Update(float arg);

    /* 0x00 */ UnkPtrList_80028B30<CharaColliBase> m_probes;
    /* 0x10 */ BossVarParam *m_param;
    /* The value of the variables' field_0x18 at the last update; 1 from the constructor. */
    /* 0x14 */ u8 field_0x14;
};
CHECK_SIZEOF(UnkBossCharaColliImpl_8017956C, 0x18);

/* The boss's resource is registered under key 0x16 (for example by HeavyDog0410's descriptor
 * hook). */
UnkBossCharaColliImpl_8017956C::UnkBossCharaColliImpl_8017956C(BossVarParam *param)
    : m_param(param), field_0x14(1) {
    if (m_param->m_charInfo.get() != 0 && m_param->field_0x3C != 0) {
        boost::shared_ptr<CharaColliBase> probe;
        UnkWorld_80021B08 *world = WorldSingleton::Instance();
        const UnkBossParamRecord *record = m_param->field_0x4->field_0x14;

        if (record != 0) {
            while (record->field_0x0 != 0 || record->field_0x4 != -1) {
                if (record->field_0x0 != 0) {
                    probe =
                        fn_800C7F7C(world, boost::weak_ptr<CharInfo>(m_param->m_charInfo),
                                    record->field_0x0, m_param->field_0x3C, record->field_0x8, 0);
                }
                if (record->field_0x4 != -1) {
                    void *collision =
                        UnkResourceManager_800122D4::Instance()->GetData(0x16, record->field_0x4);
                    probe = fn_800C7F7C(world, boost::weak_ptr<CharInfo>(m_param->m_charInfo),
                                        collision, m_param->field_0x3C, record->field_0x8, 0);
                }
                if (probe.get() != 0) {
                    probe->SetField0x2C(1);
                    m_probes.PushBack(probe);

                    boost::weak_ptr<CharaColliAttack> attackWeak = fn_800C4374(world, probe);
                    boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();

                    if (attack.get() != 0) {
                        attack->field_0x34 = record->field_0xC;
                        attack->field_0x38 = record->field_0x10;
                        attack->field_0x40 = record->field_0x14;
                        attack->field_0x54 = record->field_0x18;
                        attack->field_0x3C = record->field_0x1C;
                        attack->field_0x55 = record->field_0x20;
                    }
                }
                record++;
            }
        }
    }
    param->field_0x54 = this;
}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition; with the stock GC/2.7 compiler and
 * -inline noauto that needs auto_inline here. A tooling constraint, not a claim about the original
 * source; revisit if a destructor called from checked_delete turns out to be inlined in the
 * original. */
#pragma auto_inline on
UnkBossCharaColliImpl_8017956C::~UnkBossCharaColliImpl_8017956C() {
    if (m_probes.Size() > 0) {
        m_probes.Clear();
    }
    m_param->field_0x54 = 0;
}
#pragma auto_inline reset

void UnkBossCharaColliImpl_8017956C::Update(float arg) {
    UnkPtrList_80028B30<CharaColliBase>::Iterator it;
    const UnkBossParamRecord *record = m_param->field_0x4->field_0x14;
    UnkWorld_80021B08 *world = WorldSingleton::Instance();

    for (it = m_probes.Begin(); it != m_probes.End(); it++) {
        if (*it) {
            if (field_0x14 != m_param->field_0x18) {
                boost::weak_ptr<CharaColliAttack> attackWeak = fn_800C42D0(world, *it);
                boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();

                if (attack.get() != 0) {
                    if (m_param->field_0x18 != 0) {
                        attack->field_0x55 = 0;
                    } else {
                        attack->field_0x55 = record->field_0x20;
                    }
                    if (m_param->field_0x1A != 0) {
                        attack->field_0x54 = 1;
                    } else {
                        attack->field_0x54 = 0;
                    }
                }
            }
            record++;
        }
    }
    field_0x14 = m_param->field_0x18;

    const UnkBossParamRecord3 *sphereRecord = m_param->field_0x4->field_0x1C;
    if (sphereRecord != 0) {
        Fn8040Matrix34 matrix;
        UnkProbeHit_8001E9BC *hit;

        fn_8040C148(&matrix, &lbl_805E0720);
        fn_8040B59C(&matrix, m_param->m_charInfo->m_position);
        fn_8040B80C(&matrix, m_param->m_charInfo->m_rotation.z);
        fn_8040B848(&matrix, m_param->m_charInfo->m_rotation.y);
        fn_8040B884(&matrix, m_param->m_charInfo->m_rotation.x);

        Fn8040Vector3 center = matrix * *sphereRecord->field_0x0;
        UnkSphere_80021C04 sphere(&center, sphereRecord->field_0x4);
        CollisionResultList *hits =
            fn_80021CA4(ProbeWorldSingleton::Instance(), &sphere, 1, 4, 0, 0, 0);

        if (hits != 0) {
            Fn8040Vector3 push(lbl_805E07A0);
            UnkProbeIterator_80027374 iterator;

            for (iterator = hits->fn_8001EE04(); iterator.node != hits->fn_8001EDEC();
                 fn_80027374(&iterator, 0)) {
                hit = iterator.node->hit;
                if (hit != 0) {
                    Fn8040Vector3 normal(*fn_8001E9C4(hit));

                    fn_8040CE38(&normal, -fn_8001E9E8(&hit->field_0xC));
                    AddVector(&push, normal);
                }
            }
            push.x *= m_param->field_0x58;
            push.y *= m_param->field_0x5C;
            push.z *= m_param->field_0x60;
            AddVector(&m_param->m_charInfo->m_position, push);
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
    m_impl->Update(lbl_8057D6A0.field_0xC.field_0x14);
}
