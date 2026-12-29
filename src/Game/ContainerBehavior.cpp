/* ContainerBehavior (class described in Game/ContainerBehavior.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/ContainerBehavior.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliBase.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetCharCollision.h"
#include "Game/TBlockManage.h"
#include "Game/AudioManager.h"
#include "Game/CollisionManager.h"
#include "Game/CharaColliManager.h"
#include "Game/Geometry.h"
#include "Game/SoundId.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResult;

/* The half extents of the box probe that the constructor creates (name inferred from that call). */
static Vector3 s_probeSize(10.0f, 10.0f, 10.0f);

ContainerBehavior::ContainerBehavior(const Vector3 *position,
                                     boost::shared_ptr<GadgetModelInfo> model) {
    m_state.m_position = *position;
    m_state.field_0x18 = -1.2f;
    m_state.field_0x1C = 0.0f;
    m_model = model;
    m_blockCheck = TBlockManage::CreateBlockCheck(&m_state.m_position);

    {
        /* The original copies the static size into a local before the call and releases its pointer
         * to the probe before the stores below. */
        Vector3 probeSize = s_probeSize;
        boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->CreateBox(
            m_state.m_position, probeSize, m_state.m_rotation, ROTATE_ORDER_ZXY, 0x80002,
            CULLING_GROUP_TRIGGER, 0, g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        m_charCollision = CreateGadgetCharCollision(probe);
    }

    field_0x40 = 1;
    m_flags = 0;
}

ContainerBehavior::~ContainerBehavior() {}

void ContainerBehavior::Update() {
    if (m_blockCheck.get() != 0 && TBlockManage::IsCheckLoading(m_blockCheck)) {
        return;
    }

    if (field_0x40 != 0) {
        m_state.m_position.y += m_state.field_0x18;

        /* The segment runs from 5 above the new position to 100 below it. */
        Vector3 start(m_state.m_position);
        Vector3 end(start);
        start.y += 5.0f;
        end.y -= 100.0f;

        int result = ProbeGround(start, end, &m_state.field_0x1C);
        if (result == 1) {
            if (m_state.m_position.y < m_state.field_0x1C) {
                m_state.m_position.y = m_state.field_0x1C;
            }
        } else if (result == 2) {
            if (m_state.m_position.y - m_state.field_0x1C < 5.0f) {
                m_flags |= 1;
            }
            if (m_state.m_position.y < m_state.field_0x1C) {
                m_state.m_position.y = m_state.field_0x1C;
            }
            field_0x40 = 0;
        }
    } else {
        m_state.m_position.y += m_state.field_0x18;
        if (m_state.m_position.y < m_state.field_0x1C) {
            m_state.m_position.y = m_state.field_0x1C;
            if ((m_flags & 1) == 0) {
                m_flags |= 1;
                AudioManager::Instance()->Play(SE_CN03_CONTAINER, &m_state.m_position, 0,
                                               SE_OPTION_POSITION);
            }
        }
    }

    if (m_charCollision.get() != 0) {
        m_charCollision->m_probe->SetPosition(m_state.m_position);
        m_charCollision->m_probe->SetRotation(m_state.m_rotation);

        /* Half the height above the ground. */
        float halfHeight = 0.5f * (m_state.m_position.y - m_state.field_0x1C);
        if (halfHeight > 0.0f) {
            m_charCollision->m_probe->SetSize(10.0f, halfHeight, 10.0f, -2);
        }

        Vector3 offset(0.0f, -halfHeight, 0.0f);
        m_charCollision->m_probe->SetRangeCenter(&offset, -2);
    }
}

void ContainerBehavior::Reset(const Vector3 *position, const Angle3 *rotation) {
    SetTransform(position, rotation);
    field_0x40 = 1;
    m_flags = 0;
}

/* The filter of ProbeGround: rejects the model's collision object, which is the context (name
 * inferred). It has no null test, so when the context is null it rejects the land, whose target is
 * null too. */
static bool IsNotModelColli(const CollisionFilterRecord *record) {
    return record->target != reinterpret_cast<CharaColliBase *>(record->context);
}

int ContainerBehavior::ProbeGround(const Vector3 &start, const Vector3 &end, float *groundY) {
    boost::shared_ptr<GadgetModelInfo> model = m_model.lock();

    if (model.get() != 0) {
        Line segment(start, end);
        CollisionResult *result = CollisionManagerSingleton::Instance()->FindNearestHit(
            &segment, COLLISION_QUERY_ALL, CULLING_GROUP_8, IsNotModelColli,
            reinterpret_cast<std::intptr_t>(model->GetCollision(0).lock().get()));

        if (result != 0) {
            CollisionDetail *detail = result->GetDetail();
            if (detail != 0) {
                bool flag = result->IsLandHit();
                Vector3 position = detail->GetPoint();

                delete result;
                *groundY = position.y;

                if (flag) {
                    return 2;
                }
                return 1;
            }
        }
    }
    return 0;
}
