#ifndef GAME_CAMERAMANAGERUNIT_H
#define GAME_CAMERAMANAGERUNIT_H

#include "Game/CameraView.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include <list>

/* The member at 0xF8 of the camera manager's units (placeholder name; the original class is
 * unknown). PJSCamera::AdjustLinerLocal's UnkSlot1 subtracts its vector at 0x40 from the adjuster's
 * start point. The size follows from the unit, whose 0x144 bytes end with this member. */
struct UnkEntryPart_801CFA4C {
    /* Defined in Game/AdjustCosRot.cpp (USA (GUPE8P) 0x80359164 and 0x80359118); the destructor
     * destroys the view at 0x0. */
    UnkEntryPart_801CFA4C();
    ~UnkEntryPart_801CFA4C();

    /* The unit's view as of its last update (CameraManagerUnit::Update). */
    /* 0x00 */ UnkCameraModePoints_8000AA70 field_0x0;
    /* The start point's velocity at the last update (its change divided by dt; zero when dt is
     * near 0). */
    /* 0x34 */ Vector3 field_0x34;
    /* The first vector of the unit's target information at the last update. */
    /* 0x40 */ Vector3 field_0x40;
};
CHECK_OFFSETOF(UnkEntryPart_801CFA4C, field_0x34, 0x34);
CHECK_OFFSETOF(UnkEntryPart_801CFA4C, field_0x40, 0x40);
CHECK_SIZEOF(UnkEntryPart_801CFA4C, 0x4C);

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
struct CameraRequest;
class CameraShake;
class CameraTargetInfo;

/* SonicteamUSA::System::Camera::CameraManagerUnit (class name from RTTI): the camera of one
 * player. It keeps the camera modes and the requests for them, updates the current ones and holds
 * the resulting view. The method and member names are inferred from the function bodies. */
class CameraManagerUnit {
  public:
    CameraManagerUnit(int index);
    ~CameraManagerUnit();
    void Update(float dt);
    /* Returns the mode of the first (current) request; empty when there is no request
     * (behaviour from its body). The current request must be live. */
    boost::shared_ptr<CameraMode> GetMode();
    /* Returns whether the unit has any request (behaviour from its body). */
    bool HasRequest();
    /* Returns the first (current) request; empty when there is none (behaviour from its body). */
    boost::shared_ptr<CameraRequest> GetRequest();
    /* Removes request from the unit's requests (behaviour inferred; called when the last shared
     * pointer to the request is released). */
    void RemoveRequest(CameraRequest *request);
    /* Adds request, which fn_8026F464 has just created, to the unit's requests (behaviour from its
     * body). */
    void AddRequest(boost::shared_ptr<CameraRequest> request);
    /* Registers mode with the unit (behaviour from its body). */
    void AddMode(boost::shared_ptr<CameraMode> mode);
    /* Called before a mode of the unit is deleted (behaviour inferred from the modes' deleter). */
    void RemoveExpiredMode();

    /* Only enabled units are updated. The manager enables unit 0; unit 1 is enabled for the split
     * screen. */
    /* 0x00 */ bool m_enabled;
    /* 0x04 */ int m_index;
    /* The view of the current mode, after the adjuster and the shake. */
    /* 0x08 */ UnkCameraModePoints_8000AA70 m_view;
    /* The results of m_view's GetViewMatrix and GetMatrix. The first leads from the world to a
     * camera space that looks along -z, with x to the right. The second holds the camera's axes and
     * position in the world, with z in the viewing direction and x to the left, as fn_80271BA8
     * passes it to the RenderWare camera. They are not each other's inverse: x and z have opposite
     * signs. */
    /* 0x3C */ Matrix34 m_viewMatrix;
    /* 0x6C */ Matrix34 m_matrix;
    /* A copy of m_view that is only renewed while field_0xD0 is 0. The players' controls use its
     * direction. */
    /* 0x9C */ UnkCameraModePoints_8000AA70 field_0x9C;
    /* Cleared by the constructor (compared unsigned). */
    /* 0xD0 */ u32 field_0xD0;
    /* 0xD4 */ std::list<boost::weak_ptr<CameraMode> > m_modes;
    /* In order of fn_8000EC28; the first one is the current request. */
    /* 0xE0 */ std::list<boost::weak_ptr<CameraRequest> > m_requests;
    /* 0xEC */ boost::shared_ptr<CameraShake> m_shake;
    /* What the camera looks at. The manager's factory creates it, so its class is the game's:
     * PJSCamera::PJSCameraTargetInfo. The unit owns it. */
    /* 0xF4 */ CameraTargetInfo *m_targetInfo;
    /* 0xF8 */ UnkEntryPart_801CFA4C field_0xF8;
};
CHECK_OFFSETOF(CameraManagerUnit, m_view, 0x8);
CHECK_OFFSETOF(CameraManagerUnit, m_viewMatrix, 0x3C);
CHECK_OFFSETOF(CameraManagerUnit, m_matrix, 0x6C);
CHECK_OFFSETOF(CameraManagerUnit, field_0x9C, 0x9C);
CHECK_OFFSETOF(CameraManagerUnit, m_modes, 0xD4);
CHECK_OFFSETOF(CameraManagerUnit, m_requests, 0xE0);
CHECK_OFFSETOF(CameraManagerUnit, m_shake, 0xEC);
CHECK_OFFSETOF(CameraManagerUnit, m_targetInfo, 0xF4);
CHECK_OFFSETOF(CameraManagerUnit, field_0xF8, 0xF8);
CHECK_SIZEOF(CameraManagerUnit, 0x144);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
