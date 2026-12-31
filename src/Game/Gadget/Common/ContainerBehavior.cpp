/* ContainerBehavior (class described in ContainerBehavior.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Gadget/Common/ContainerBehavior.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/System/TBlockManage.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResult;

/* The half extents of the collision box that the constructor creates (name inferred from that
 * call). */
static const Vector3 s_colliSize(10.0f, 10.0f, 10.0f);

ContainerBehavior::ContainerBehavior(const Vector3 *position,
                                     boost::shared_ptr<GadgetModelInfo> model) {
    m_state.m_position = *position;
    m_state.m_fallSpeed = -1.2f;
    m_state.m_groundY = 0.0f;
    m_model = model;
    m_blockCheck = TBlockManage::CreateBlockCheck(&m_state.m_position);

    {
        /* The original copies the static size into a local before the call and releases its pointer
         * to the collision object before the stores below. */
        Vector3 colliSize = s_colliSize;
        boost::shared_ptr<CharaColliBase> colli = CharaColliManagerSingleton::Instance()->CreateBox(
            m_state.m_position, colliSize, m_state.m_rotation, ROTATE_ORDER_ZXY, 0x80002,
            CULLING_GROUP_TRIGGER, 0, g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        m_charCollision = CreateGadgetCharCollision(colli);
    }

    m_isSearchingGround = true;
    m_flags = 0;
}

ContainerBehavior::~ContainerBehavior() {}

void ContainerBehavior::Update() {
    if (m_blockCheck && TBlockManage::IsCheckLoading(m_blockCheck)) {
        return;
    }

    if (m_isSearchingGround) {
        m_state.m_position.y += m_state.m_fallSpeed;

        /* The segment runs from 5 above the new position to 100 below it. */
        Vector3 start(m_state.m_position);
        Vector3 end(start);
        start.y += 5.0f;
        end.y -= 100.0f;

        Ground ground = ProbeGround(start, end, &m_state.m_groundY);
        if (ground == GROUND_OBJECT) {
            if (m_state.m_position.y < m_state.m_groundY) {
                m_state.m_position.y = m_state.m_groundY;
            }
        } else if (ground == GROUND_LAND) {
            if (m_state.m_position.y - m_state.m_groundY < 5.0f) {
                m_flags |= FLAG_LANDED;
            }
            if (m_state.m_position.y < m_state.m_groundY) {
                m_state.m_position.y = m_state.m_groundY;
            }
            m_isSearchingGround = false;
        }
    } else {
        m_state.m_position.y += m_state.m_fallSpeed;
        if (m_state.m_position.y < m_state.m_groundY) {
            m_state.m_position.y = m_state.m_groundY;
            if ((m_flags & FLAG_LANDED) == 0) {
                m_flags |= FLAG_LANDED;
                AudioManager::Instance()->Play(SE_CN03_CONTAINER, &m_state.m_position, 0,
                                               SE_OPTION_POSITION);
            }
        }
    }

    if (m_charCollision) {
        m_charCollision->m_colli->SetPosition(m_state.m_position);
        m_charCollision->m_colli->SetRotation(m_state.m_rotation);

        /* Half the height above the ground. */
        float halfHeight = 0.5f * (m_state.m_position.y - m_state.m_groundY);
        if (halfHeight > 0.0f) {
            m_charCollision->m_colli->SetSize(10.0f, halfHeight, 10.0f, -2);
        }

        Vector3 offset(0.0f, -halfHeight, 0.0f);
        m_charCollision->m_colli->SetRangeCenter(&offset, -2);
    }
}

void ContainerBehavior::Reset(const Vector3 *position, const Angle3 *rotation) {
    SetTransform(position, rotation);
    m_isSearchingGround = true;
    m_flags = 0;
}

/* The filter of ProbeGround: rejects the model's collision object, which is the context (name
 * inferred). It has no null test, so when the context is null it rejects the land, whose target is
 * null too. */
static bool IsNotModelColli(const CollisionFilterRecord *record) {
    return record->target != reinterpret_cast<CharaColliBase *>(record->context);
}

ContainerBehavior::Ground ContainerBehavior::ProbeGround(const Vector3 &start, const Vector3 &end,
                                                         float *groundY) {
    boost::shared_ptr<GadgetModelInfo> model = m_model.lock();

    if (model) {
        Line segment(start, end);
        CollisionResult *result = CollisionManagerSingleton::Instance()->FindNearestHit(
            &segment, COLLISION_QUERY_ALL, CULLING_GROUP_8, IsNotModelColli,
            reinterpret_cast<std::intptr_t>(model->GetCollision(0).lock().get()));

        if (result) {
            CollisionDetail *detail = result->GetDetail();
            if (detail) {
                bool flag = result->IsLandHit();
                Vector3 position = detail->GetPoint();

                delete result;
                *groundY = position.y;

                if (flag) {
                    return GROUND_LAND;
                }
                return GROUND_OBJECT;
            }
        }
    }
    return GROUND_NONE;
}
