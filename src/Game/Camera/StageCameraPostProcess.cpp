#include "Game/Camera/StageCameraPostProcess.h"

#include "Game/Camera/CameraRequest.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Camera/StageCameraManager.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Camera/PJSCameraObstacle.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <algorithm>
#include <vector>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Collision::CollisionResultIterator;

namespace {

/* Fade distance thresholds (names inferred from Update). */
const float s_fadeStartDist = MetersToUnits(1.5f);
const float s_fadeEndDist = MetersToUnits(0.6f);

const char *s_taskName = "StageCameraPostProcess";

} // namespace

namespace PJSCamera {

StageCameraPostProcess::StageCameraPostProcess(Task *parent, StageCameraManager *manager)
    : Task(parent), m_manager(manager), m_enabled(false), m_playerFaded(false) {
    m_name = s_taskName;
    m_fadedChars.clear();
    m_currentHits.clear();
    m_fadedChars.reserve(8);
    m_currentHits.reserve(8);
}

StageCameraPostProcess::~StageCameraPostProcess() {}

void StageCameraPostProcess::ResetTransparency() {
    if (m_playerFaded) {
        boost::shared_ptr<CharInfo> player(
            PlayerManager::Instance()->GetPlayerByUser(m_manager->GetUnitIndex()).lock());
        if (player) {
            player->ReceiveCommand(
                new SetTransparentCommand(false, 1.0f, m_manager->GetUnitIndex()));
        }
        m_playerFaded = false;
    }

    for (std::vector<boost::weak_ptr<CharInfo> >::iterator it = m_fadedChars.begin();
         it != m_fadedChars.end(); it++) {
        boost::shared_ptr<CharInfo> target(it->lock());
        if (target) {
            target->ReceiveCommand(
                new SetTransparentCommand(false, 1.0f, m_manager->GetUnitIndex()));
        }
    }
    m_fadedChars.clear();
    m_enabled = false;
}

void StageCameraPostProcess::Update(float) {
    if (m_enabled) {
        int index = m_manager->GetUnitIndex();
        boost::shared_ptr<CharInfo> player(
            PlayerManager::Instance()->GetPlayerByUser(index).lock());
        if (player) {
            boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest> request(
                CameraManager::Instance()->GetRequest(index));
            if (request && 0 <= request->m_priority && request->m_priority <= 0x400) {
                const Vector3 &cameraPosition = CameraManager::Instance()->GetEye(index);
                float dist = (player->m_position - cameraPosition).Length();
                if (dist < s_fadeStartDist) {
                    float alpha;
                    if (dist < s_fadeEndDist) {
                        alpha = 0.0f;
                    } else {
                        alpha = (dist - s_fadeEndDist) / (s_fadeStartDist - s_fadeEndDist);
                    }
                    player->ReceiveCommand(new SetTransparentCommand(true, alpha, index));
                    m_playerFaded = true;
                } else if (m_playerFaded) {
                    player->ReceiveCommand(new SetTransparentCommand(false, 1.0f, index));
                    m_playerFaded = false;
                }

                {
                    Line segment(player->m_position, cameraPosition);
                    boost::shared_ptr<SonicteamUSA::System::Collision::CollisionResultList> hits(
                        CollisionManagerSingleton::Instance()->FindHits(
                            &segment, COLLISION_QUERY_OBJECTS, CULLING_GROUP_CAMERA,
                            Collision::IsOccluder, 0));
                    if (hits) {
                        for (CollisionResultIterator it(hits->Begin()); it != hits->End(); it++) {
                            boost::shared_ptr<CharInfo> target(
                                CharaColliManagerSingleton::Instance()
                                    ->GetOwner((*it)->GetTarget())
                                    .lock());
                            if (target) {
                                m_currentHits.push_back(target);
                            }
                        }
                    }
                }

                m_fadedChars.erase(
                    std::remove_if(
                        m_fadedChars.begin(), m_fadedChars.end(),
                        boost::bind(&StageCameraPostProcess::RemoveIfNotOccluding, this, _1)),
                    m_fadedChars.end());

                for (std::vector<boost::shared_ptr<CharInfo> >::iterator hitIt =
                         m_currentHits.begin();
                     hitIt != m_currentHits.end(); hitIt++) {
                    std::vector<boost::weak_ptr<CharInfo> >::iterator fadedIt =
                        m_fadedChars.begin();
                    for (; fadedIt != m_fadedChars.end(); fadedIt++) {
                        boost::shared_ptr<CharInfo> faded(fadedIt->lock());
                        if (*hitIt == faded) {
                            break;
                        }
                    }
                    if (fadedIt == m_fadedChars.end()) {
                        (*hitIt)->ReceiveCommand(new SetTransparentCommand(true, 0.4f, index));
                        m_fadedChars.push_back(boost::weak_ptr<CharInfo>(*hitIt));
                    }
                }
                m_currentHits.clear();
            }
        }
    }
}

bool StageCameraPostProcess::RemoveIfNotOccluding(boost::weak_ptr<CharInfo> entry) {
    boost::shared_ptr<CharInfo> target(entry.lock());
    if (target) {
        std::vector<boost::shared_ptr<CharInfo> >::iterator it =
            std::find(m_currentHits.begin(), m_currentHits.end(), target);
        if (it == m_currentHits.end()) {
            target->ReceiveCommand(
                new SetTransparentCommand(false, 1.0f, m_manager->GetUnitIndex()));
            return true;
        }
        return false;
    }
    return true;
}

} // namespace PJSCamera
