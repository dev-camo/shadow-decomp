#ifndef GAME_CAMERASCREEN_H
#define GAME_CAMERASCREEN_H

#include "rw/rwcore.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraScreen (class name from RTTI: the screen singleton holds
 * its screens in shared pointers whose counter is sp_counted_base_impl<CameraScreen *,
 * checked_deleter<CameraScreen>>, and calls Apply on them). One per screen of the split-screen
 * table. */
class CameraScreen {
  public:
    /* For screen == 0, borrows UnkSingleton_8000DCC0::Instance()->field_0x4 and field_0xC (not
         * destroyed in the destructor). For non-zero screen (requires 0 < screen < 5 and
         * UnkSingleton_8000DCC0::Instance() non-null with valid parent rasters at field_0x8 and
         * field_0xC), allocates camera and z-buffer rasters via RwRasterCreate and binds them as
         * sub-rasters clipped to *fn_80272E94(screen) via RwRasterSubRaster. Both RwRasterCreate
         * allocations must succeed (their results are passed directly to RwRasterSubRaster, which
         * dereferences the destination raster), and both RwRasterSubRaster bindings must succeed
         * for a usable camera pair (their return values are ignored). Both the borrowed screen-0
         * rasters and the parent rasters backing split-screen sub-rasters must outlive camera
         * use. */
    CameraScreen(int screen);
    /* For screen != 0, destroys m_frameBuffer and m_zBuffer via RwRasterDestroy when m_frameBuffer
     * is
         * non-null (instances with screen != 0 own their sub-raster handles and must not be copied),
         * then clears both pointers. Callers must not leave the camera pointing at destroyed
         * sub-rasters after destruction. */
    ~CameraScreen();
    /* Installs m_frameBuffer and m_zBuffer on UnkSingleton_8000DCC0::Instance()->field_0x0
         * (requires UnkSingleton_8000DCC0::Instance() and field_0x0 non-null). */
    void Apply();

    /* 0x0 */ int m_screen;
    /* 0x4 */ RwRaster *m_frameBuffer;
    /* 0x8 */ RwRaster *m_zBuffer;
};

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

CHECK_SIZEOF(SonicteamUSA::System::Camera::CameraScreen, 0xC);

extern "C" {
/* Maps split mode (0..2) and slot index (0..1) to a screen table index (0..4, or -1 for unused
 * second slot in mode 0). Mode 3 has a null table entry and must not be indexed. */
int fn_80272EC0(int mode, int index);
/* Returns the player/slot index (field_0x0) of screen table entry `screen` (requires
 * 0 <= screen < 5). */
int fn_80272EAC(int screen);
}

#endif
