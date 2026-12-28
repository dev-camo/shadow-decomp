#ifndef GAME_STAGEBASECAMERA_H
#define GAME_STAGEBASECAMERA_H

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
}

/* Addresses in this header are USA (GUPE8P) ones. */

/* The three camera sources of the stage camera manager (placeholder name after its constructor;
 * the original class is unknown): a default camera mode with its values, the camera mode that
 * SetData creates for a set-data entry, and an external request's camera mode with a copy of its
 * values. m_state selects the active source: 0 the default, 1 the set-data entry, 2 the external
 * request. The getters return the active source's values. Setting a set-data entry does not
 * replace an active external request; clearing the external request falls back to the set-data
 * entry when it has a camera mode, otherwise to the default. */
class UnkCameraSources_801C9200 {
  public:
    /* 0x801C9200: clears every member, with -1 in field_0xC and field_0x2C, and then resets the
     * three camera mode pointers. */
    UnkCameraSources_801C9200();
    /* 0x801C9180: resets the three camera mode pointers with ReleaseCameraMode before the members
     * are destroyed. It does not free the copy at m_externalParams. */
    ~UnkCameraSources_801C9200();

    /* 0x801C8CC4 (name inferred): the flags that the active source has for a request
     * (CameraRequest::Flag). */
    u32 GetFlags() const;
    /* 0x801C8D64 (name inferred): the parameter block of the active source; for a set-data entry,
     * the entry's m_adjustParams. */
    const SonicteamUSA::System::Camera::CameraAdjustParam *GetParams() const;
    /* 0x801C8D94: the word of the active source: field_0x2C, the set-data entry's m_adjustId or
     * field_0xC. */
    int fn_801C8D94() const;
    /* 0x801C8DC4 (name inferred): a copy of the active source's camera mode pointer. */
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> GetMode() const;
    /* 0x801C8E14 (name inferred): sets the default source's camera mode and values; params is kept,
     * not copied. The by-value spelling of mode is inferred, as for SetExternal. */
    void SetDefault(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int arg1,
                    const SonicteamUSA::System::Camera::CameraAdjustParam *params, u32 flags);
    /* 0x801C8E9C (name inferred): when the external source has a camera mode and mode is the same
     * pointer, resets it with ReleaseCameraMode, sets field_0x2C to -1, frees m_externalParams when
     * it is not null and selects the set-data source when its camera mode pointer is not null,
     * otherwise the default, and returns true; otherwise changes nothing and returns false. mode is
     * taken by value (the callers copy it and destroy the copy after the call). */
    bool ClearExternal(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode);
    /* 0x801C8F54 (name inferred): resets the set-data source's camera mode with ReleaseCameraMode
     * and clears m_data; selects the default source when the set-data source was selected. */
    void ClearData();
    /* 0x801C8F9C (name inferred): unconditionally repeats ClearExternal's clearing steps (reset of
     * the camera mode, -1 in field_0x2C, freeing m_externalParams when it is not null) and
     * ClearData's steps, then selects the default source. */
    void Clear();
    /* 0x801C9018 (name inferred): when the external source is selected, first passes its own
     * camera mode to ClearExternal, which clears it (and frees the previous copy) only when that
     * pointer is not null. Then keeps mode, arg1, flags and arg4, allocates a copy of *params and
     * selects the external source. The copy is constructed only when the allocation succeeds, and
     * then params must not be null (it is read without a check); when the allocation fails,
     * m_externalParams is null and the other members are still set. mode is taken by value (the
     * stage camera manager passes a copy and destroys it after the call). The parameter names are
     * inferred. */
    void SetExternal(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int arg1,
                     const SonicteamUSA::System::Camera::CameraAdjustParam *params, u32 flags,
                     int arg4);
    /* 0x801C9110 (name inferred): makes data the set-data source, with the camera mode that
     * CreateCameraMode creates from the entry's m_mode, its m_modeParams and index, and selects it
     * when the default source was selected. data must not be null. index is passed on as
     * CreateCameraMode's arg2 (name inferred). data points to const: the original loads the entry's
     * m_mode before computing the other two arguments; with a pointer to a non-const entry the
     * compiler places that load after them. */
    void SetData(const PJSCamera::SetCameraData *data, int index);

    /* The entry of the set-data source.
     * Matching workaround: the accessor and its name are inferred; no release has a copy. The stage
     * camera manager's UpdateSlot keeps the entry in r30 (USA (GUPE8P) 0x801CACC4), and with a
     * direct read of m_data the compiler keeps it in r29. Revisit if a copy is found or a direct
     * read gives r30. */
    const PJSCamera::SetCameraData *GetData() const {
        return m_data;
    }

    /* 0x00 */ int m_state;
    /* 0x04 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_defaultMode;
    /* 0x0C */ int field_0xC;
    /* Not owned. */
    /* 0x10 */ const SonicteamUSA::System::Camera::CameraAdjustParam *m_defaultParams;
    /* 0x14 */ u32 m_defaultFlags;
    /* 0x18 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_dataMode;
    /* 0x20 */ const PJSCamera::SetCameraData *m_data;
    /* 0x24 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_externalMode;
    /* 0x2C */ int field_0x2C;
    /* The copy that SetExternal allocates; ClearExternal and Clear free it. */
    /* 0x30 */ SonicteamUSA::System::Camera::CameraAdjustParam *m_externalParams;
    /* 0x34 */ u32 m_externalFlags;
    /* Stored by SetExternal; not read in this class. */
    /* 0x38 */ int field_0x38;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    UnkCameraSources_801C9200(const UnkCameraSources_801C9200 &);
    UnkCameraSources_801C9200 &operator=(const UnkCameraSources_801C9200 &);
};
CHECK_SIZEOF(UnkCameraSources_801C9200, 0x3C);

#endif
