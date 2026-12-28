#ifndef GAME_CAMERAREQUEST_H
#define GAME_CAMERAREQUEST_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraAdjust;
class CameraAdjustParam;
class CameraMode;

/* SonicteamUSA::System::Camera::CameraRequest (class name from RTTI: the camera manager allocates
 * 0x18 bytes, constructs the record with 0x8000ED58 and hands it to a shared pointer whose counter
 * is sp_counted_base_impl<SonicteamUSA::System::Camera::CameraRequest *, ...>, USA (GUPE8P)
 * 0x8026F490-0x8026F4E0). The manager passes it to the camera mode's virtual functions. Its first
 * two words hold a shared pointer to the camera mode that the manager calls with it: the manager
 * loads the first word as the object it calls (for example at 0x80270298), or copies the pointer
 * with 0x80009804 (at 0x802706BC) and calls the copy. Defined in Game/CameraRequest.cpp. */
struct CameraRequest {
    /* Copies mode, stores priority, adjustId and, at 0x14, arg4, then creates the adjuster for
     * adjustId from params with the manager's factory (0x8000ED58). params must point to a
     * parameter block unless that id has no create function (see fn_8000EC44). */
    CameraRequest(boost::shared_ptr<CameraMode> mode, int priority, int adjustId,
                  const CameraAdjustParam *params, int arg4);
    /* Destroys the adjuster (0x8000ECDC). */
    ~CameraRequest();

    /* Replaces the adjuster (0x8000EC44; placeholder name). Taken as a member because it receives
     * the request first and its file holds the class's constructor and destructor; the code would
     * be the same for a free function. Returns 0 and changes nothing while the current adjuster's
     * m_status is 1; otherwise deletes it, stores adjustId, creates the adjuster for that id from
     * params with the manager's factory and returns 1. params may be null only when the id has no
     * create function, which then never reads it (PJSCamera::CameraModeGeneral passes id 0 and a
     * null pointer). */
    int fn_8000EC44(int adjustId, const CameraAdjustParam *params);

    /* Returns a copy of m_mode (name inferred). The linked copy at USA 0x801CA8B0 follows the stage
     * camera manager's state change (0x801C9EA4), its first caller. */
    boost::shared_ptr<CameraMode> GetMode() {
        return m_mode;
    }

    /* 0x00 */ boost::shared_ptr<CameraMode> m_mode;
    /* The camera manager keeps its requests in the order of this word (fn_8000EC28), the highest
     * first; StageCameraPostProcess::Update compares it with 0 and 0x400 as signed (USA
     * 0x801CC58C). The camera window of the E3 2005 prototype (G9SJ8P, 0x8000D12C) prints it as
     * "Prio" (name inferred from this label). */
    /* 0x08 */ int m_priority;
    /* The id of the adjuster at 0x10, whose registered name the same window prints after "Adjust:"
     * (name inferred). PJSCamera::CameraModeTestPlayer's UnkSlot2 compares it with 0 as signed
     * (0x801C60E4). */
    /* 0x0C */ int m_adjustId;
    /* The adjuster that the camera manager's factory created for the id at 0xC, owned by the
     * request: fn_8000EC44 and the destructor delete it (name inferred). Null when that id has no
     * create function. */
    /* 0x10 */ CameraAdjust *m_adjust;
    /* Flag bits: the UnkSlot2 of PJSCamera::CameraModeFixLook and CameraModeFixLook2 test 0x4 and
     * then 0x8 (0x801C1054 and 0x801C1068, 0x801C139C and 0x801C13B0). */
    /* 0x14 */ u32 field_0x14;

  private:
    /* Reconstruction safeguards: copying would share m_adjust; no copy is known. */
    CameraRequest(const CameraRequest &);
    CameraRequest &operator=(const CameraRequest &);
};
CHECK_OFFSETOF(CameraRequest, m_priority, 0x8);
CHECK_OFFSETOF(CameraRequest, m_adjustId, 0xC);
CHECK_OFFSETOF(CameraRequest, m_adjust, 0x10);
CHECK_OFFSETOF(CameraRequest, field_0x14, 0x14);
CHECK_SIZEOF(CameraRequest, 0x18);

/* Asks the unit of mode to use mode: creates a request and puts it among the unit's requests by its
 * priority. The arguments are those of CameraRequest's constructor. mode must not be empty. (Names
 * inferred. These two are free functions: the North American Xbox release passes the arguments of
 * this one on the stack (0x2BA30).) */
boost::shared_ptr<CameraRequest> CreateCameraRequest(boost::shared_ptr<CameraMode> mode,
                                                     int priority, int adjustId,
                                                     const CameraAdjustParam *params, int flags);
/* Gives up the caller's pointer to the request. The last one deletes it and removes it from the
 * unit. */
void ReleaseCameraRequest(boost::shared_ptr<CameraRequest> &request);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

extern "C" {
/* Returns whether a's priority is at least b's, compared as signed (0x8000EC28; its caller at
 * USA (GUPE8P) 0x802701E8 passes two requests' pointers; neither may be null). */
bool fn_8000EC28(const SonicteamUSA::System::Camera::CameraRequest *a,
                 const SonicteamUSA::System::Camera::CameraRequest *b);
}

#endif
