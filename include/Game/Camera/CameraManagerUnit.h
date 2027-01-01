#ifndef GAME_CAMERA_CAMERAMANAGERUNIT_H
#define GAME_CAMERA_CAMERAMANAGERUNIT_H

#include "Game/Camera/Camera.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include <list>

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
class CameraRequest;
class CameraShake;
class CameraTargetInfo;

/* The state of a unit at the end of its last update (all names inferred). The adjusters
 * PJSCamera::AdjustLinerLocal and AdjustCosRot read it when the camera changes, to express the old
 * eye relative to the target. */
struct CameraSnapshot {
    /* Defined in AdjustCosRot.cpp (USA (GUPE8P) 0x80359164 and 0x80359118). */
    CameraSnapshot();
    ~CameraSnapshot();

    /* 0x00 */ CameraView view;
    /* The change of the eye since the update before, divided by dt; zero when dt is near 0. */
    /* 0x34 */ Vector3 eyeVelocity;
    /* 0x40 */ Vector3 targetPosition;
};
CHECK_OFFSETOF_GC(CameraSnapshot, eyeVelocity, 0x34);
CHECK_OFFSETOF_GC(CameraSnapshot, targetPosition, 0x40);
CHECK_SIZEOF_GC(CameraSnapshot, 0x4C);

/* SonicteamUSA::System::Camera::CameraManagerUnit (class name from RTTI): the camera of one
 * player. It keeps the camera modes and the requests for them, updates the current ones and holds
 * the resulting view. The method and member names are inferred from the function bodies. */
class CameraManagerUnit {
  public:
    CameraManagerUnit(int index);
    ~CameraManagerUnit();
    void Update(float dt);
    /* The mode of the current request, or an empty pointer when there is no request. The current
     * request must be live. */
    boost::shared_ptr<CameraMode> GetMode();
    bool HasRequest();
    /* The first request is the current one. Returns an empty pointer when there is none. */
    boost::shared_ptr<CameraRequest> GetRequest();
    /* Called by the deleter of a request (DeleteCameraRequest). */
    void RemoveRequest(CameraRequest *request);
    /* Called for a new request (CreateCameraRequest). */
    void AddRequest(boost::shared_ptr<CameraRequest> request);
    /* Called for a new mode (CreateCameraMode). */
    void AddMode(boost::shared_ptr<CameraMode> mode);
    /* Called by the deleter of a mode (DeleteCameraMode). */
    void RemoveExpiredMode();

    /* Only enabled units are updated. The manager enables unit 0; unit 1 is enabled for the split
     * screen. */
    /* 0x00 */ bool m_enabled;
    /* 0x04 */ int m_index;
    /* The view of the current mode, after the adjuster and the shake. */
    /* 0x08 */ CameraView m_view;
    /* The results of m_view's GetViewMatrix and GetMatrix. The first leads from the world to a
     * camera space that looks along -z, with x to the right. The second holds the camera's axes and
     * position in the world, with z in the viewing direction and x to the left, as
     * CameraScreenManager::SetView passes it to the RenderWare camera. They are not each other's
     * inverse: x and z have opposite signs. */
    /* 0x3C */ Matrix34 m_viewMatrix;
    /* 0x6C */ Matrix34 m_matrix;
    /* The view that the players' controls refer to (see CameraManager::GetDirection). Update sets
     * it to m_view as long as m_keepControlView is 0. Only the constructor writes that word, so the
     * two views never differ after an update. */
    /* 0x9C */ CameraView m_controlView;
    /* 0xD0 */ u32 m_keepControlView;
    /* 0xD4 */ std::list<boost::weak_ptr<CameraMode> > m_modes;
    /* In the order of their priorities (HasPriorityOver). The first one is the current one. */
    /* 0xE0 */ std::list<boost::weak_ptr<CameraRequest> > m_requests;
    /* 0xEC */ boost::shared_ptr<CameraShake> m_shake;
    /* What the camera looks at. The manager's factory creates it, so its class is the game's:
     * PJSCamera::PJSCameraTargetInfo. The unit owns it. */
    /* 0xF4 */ CameraTargetInfo *m_targetInfo;
    /* 0xF8 */ CameraSnapshot m_snapshot;
};
CHECK_OFFSETOF_GC(CameraManagerUnit, m_view, 0x8);
CHECK_OFFSETOF_GC(CameraManagerUnit, m_viewMatrix, 0x3C);
CHECK_OFFSETOF_GC(CameraManagerUnit, m_matrix, 0x6C);
CHECK_OFFSETOF_GC(CameraManagerUnit, m_controlView, 0x9C);
CHECK_OFFSETOF_GC(CameraManagerUnit, m_modes, 0xD4);
CHECK_OFFSETOF_GC(CameraManagerUnit, m_requests, 0xE0);
CHECK_OFFSETOF_GC(CameraManagerUnit, m_shake, 0xEC);
CHECK_OFFSETOF_GC(CameraManagerUnit, m_targetInfo, 0xF4);
CHECK_OFFSETOF_GC(CameraManagerUnit, m_snapshot, 0xF8);
CHECK_SIZEOF_GC(CameraManagerUnit, 0x144);
CHECK_SIZEOF_PS2(CameraManagerUnit, 0x1D0);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
