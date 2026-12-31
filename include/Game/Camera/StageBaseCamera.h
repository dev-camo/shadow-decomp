#ifndef GAME_CAMERA_STAGEBASECAMERA_H
#define GAME_CAMERA_STAGEBASECAMERA_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraAdjustParam;
class CameraMode;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

namespace PJSCamera {

struct SetCameraData;

/* The camera of a stage that is used wherever no set camera's range and no external request asks
 * for another one (names inferred). There are three, and the last one that is present is used: the
 * stage's default camera, a set camera of level -1, and an external camera, which an object of the
 * stage such as the Coaster sets. Addresses are USA (GUPE8P) ones. */
class StageBaseCamera {
  public:
    /* The camera in use. The member is an int in the original: it is a word in the PS2 release
     * (SLUS-21261), too (0x447624), where a small enumeration takes one byte. */
    enum Kind { KIND_DEFAULT, KIND_SET_CAMERA, KIND_EXTERNAL };

    /* The bits of m_externalFlags. */
    enum ExternalFlag {
        EXTERNAL_FLAG_NO_UTILITY = 0x1 /* no utility camera while the external camera is used */
    };

    StageBaseCamera();
    /* Does not free the copy at m_externalAdjustParams. */
    ~StageBaseCamera();

    /* For a request of the camera in use: its CameraRequest::Flag bits, the parameters and the id
     * of its adjuster, and its mode. */
    /* 0x801C8CC4 */ u32 GetRequestFlags() const;
    /* 0x801C8D64 */ const SonicteamUSA::System::Camera::CameraAdjustParam *GetAdjustParams() const;
    /* 0x801C8D94 */ int GetAdjustId() const;
    /* 0x801C8DC4 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> GetMode() const;

    /* 0x801C8E14: sets the default camera. It keeps the pointer adjustParams. */
    void SetDefault(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int adjustId,
                    const SonicteamUSA::System::Camera::CameraAdjustParam *adjustParams,
                    u32 requestFlags);
    /* 0x801C8E9C: removes the external camera when mode is its mode, and returns whether it did. */
    bool ClearExternal(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode);
    /* 0x801C8F54: removes the set camera. */
    void ClearData();
    /* 0x801C8F9C: removes the external camera and the set camera. */
    void Clear();
    /* 0x801C9018: sets the external camera, with a copy of *adjustParams. flags are ExternalFlag
     * bits. */
    void SetExternal(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int adjustId,
                     const SonicteamUSA::System::Camera::CameraAdjustParam *adjustParams,
                     u32 requestFlags, int flags);
    /* 0x801C9110: makes the mode of a set camera. An external camera stays in use. data points to
     * const: the original loads m_mode before it computes the other two arguments; with a pointer
     * to a non-const entry the compiler places that load after them. */
    void SetData(const SetCameraData *data, int unitIndex);

    /* The entry of the set camera. Matching workaround: the accessor and its name are inferred; no
     * release has a copy. The stage camera manager's UpdateUtilityCamera keeps the entry in r30
     * (USA (GUPE8P) 0x801CACC4), and with a direct read of m_data the compiler keeps it in r29.
     * Revisit if a copy is found or a direct read gives r30. */
    const SetCameraData *GetData() const {
        return m_data;
    }

    /* 0x00 */ int m_kind; /* Kind */
    /* 0x04 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_defaultMode;
    /* PJSCamera::Adjust::Id, like m_externalAdjustId. */
    /* 0x0C */ int m_defaultAdjustId;
    /* 0x10 */ const SonicteamUSA::System::Camera::CameraAdjustParam *m_defaultAdjustParams;
    /* 0x14 */ u32 m_defaultRequestFlags;
    /* 0x18 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_dataMode;
    /* 0x20 */ const SetCameraData *m_data;
    /* 0x24 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_externalMode;
    /* 0x2C */ int m_externalAdjustId;
    /* 0x30 */ SonicteamUSA::System::Camera::CameraAdjustParam *m_externalAdjustParams;
    /* 0x34 */ u32 m_externalRequestFlags;
    /* 0x38 */ int m_externalFlags; /* ExternalFlag */

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    StageBaseCamera(const StageBaseCamera &);
    StageBaseCamera &operator=(const StageBaseCamera &);
};
CHECK_SIZEOF(StageBaseCamera, 0x3C);

} // namespace PJSCamera

#endif
