#ifndef GAME_CAMERAFACTORY_H
#define GAME_CAMERAFACTORY_H

#include <map>
#include "layout_check.h"

class UnkCameraModeParams_8000EBB0;
class UnkCameraParams_8000B31C;

namespace SonicteamUSA {
namespace System {
namespace Camera {

class CameraAdjust;
class CameraMode;
class CameraTargetInfo;

/* SonicteamUSA::System::Camera::CameraFactory (class name from RTTI, no bases): the registry of
 * the functions that create camera modes and camera adjusters, each under an id and a name. Its
 * constructor (0x8000BD6C) stores the vtable (0x8051C520) at 0x0, sets up the two maps and
 * registers three modes of its own, "MtnViewer", "Stop" and "User" with the ids -0x3FF, -0x400
 * and -0x3FE; the destructor (0x8000BB44) destroys the maps. The vtable leaves the first slot
 * null (pure) and has the destructor second. The member function names are placeholders. */
class CameraFactory {
  public:
    /* The create functions of the camera modes (for example PJSCamera::CameraModeFree::Create)
     * and of the camera adjusters (for example PJSCamera::AdjustOnlyAov::Create). */
    typedef CameraMode *(*ModeCreateFunc)(const UnkCameraModeParams_8000EBB0 *params, int arg1);
    typedef CameraAdjust *(*AdjustCreateFunc)(const UnkCameraParams_8000B31C &params);

    /* The value of a mode registration (placeholder name). fn_8000B904 stores its name, create
     * function and int argument in this order (the id is the key). The lookup at 0x8000BB00 takes
     * the entry that 0x8000B63C finds for an id (null when the id has none) and calls its create
     * function at 0x4 without testing the entry or the function for null, so it relies on the id
     * being registered with a create function. */
    struct UnkModeEntry {
        /* 0x0 */ const char *name;
        /* 0x4 */ ModeCreateFunc create;
        /* 0x8 */ int arg;
    };
    /* The value of an adjuster registration (placeholder name): fn_8000B76C stores its name and
     * create function in this order (the id is the key). The lookup at 0x8000BAB4 takes the entry
     * that 0x8000B50C finds for an id (null when the id has none) and, without testing the entry
     * for null, calls its create function at 0x4, or returns null when that function is null; it
     * relies on the id being registered. */
    struct UnkAdjustEntry {
        /* 0x0 */ const char *name;
        /* 0x4 */ AdjustCreateFunc create;
    };

    /* 0x8000BD6C. */
    CameraFactory();

    /* Registers create under id and name in m_adjusters (0x8000B76C). */
    void fn_8000B76C(int id, const char *name, AdjustCreateFunc create);
    /* Registers create and arg under id and name in m_modes (0x8000B904). The meaning of arg is
     * unknown; PJSCameraFactory passes 0 to 3. PJSCameraFactory registers the mode and adjuster
     * ids -1 and 0 with a null create function. */
    void fn_8000B904(int id, const char *name, ModeCreateFunc create, int arg);

    /* 0x00: vtable */
    /* PJSCameraFactory's implementation returns a new PJSCamera::PJSCameraTargetInfo. */
    virtual CameraTargetInfo *UnkSlot0() = 0;
    /* 0x8000BB44. */
    virtual ~CameraFactory();

    /* 0x04 */ std::map<int, UnkModeEntry> m_modes;
    /* 0x14 */ std::map<int, UnkAdjustEntry> m_adjusters;

  private:
    /* Copying is disabled in this reconstructed interface: no copy is known. */
    CameraFactory(const CameraFactory &);
    CameraFactory &operator=(const CameraFactory &);
};
CHECK_SIZEOF(CameraFactory, 0x24);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
