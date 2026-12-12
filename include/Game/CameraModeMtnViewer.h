#ifndef GAME_CAMERAMODEMTNVIEWER_H
#define GAME_CAMERAMODEMTNVIEWER_H

#include "Game/CameraModeUser.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* A camera mode that moves its two points with the values of the first element of
 * UnkEntryArray_8040DC5C. It adds no members (Create allocates 0xAC bytes). The virtual functions
 * are declared in the order of its vtable (0x8051C40C). */
class CameraModeMtnViewer : public CameraMode {
  public:
    CameraModeMtnViewer(const UnkCameraModeParams_8000EBB0 *params, int arg1)
        : CameraMode(params, arg1) {}
    /* Creates a mode with new (0x80008D4C; name inferred). CameraFactory's constructor
     * (0x8000BD6C) registers it with the id -0x3FF and the name "MtnViewer". */
    static CameraMode *Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Returns -0x3FF. Defined in the class (inferred): the compiler emits, with the vtable, the
     * copies of the in-class virtual functions in slot order before the file's other functions,
     * which puts this one at 0x80008D40 before CameraMode's UnkSlot4; defined out of the class,
     * UnkSlot4's copy comes first and this function takes its place among the file's other
     * functions (measured). */
    virtual int UnkSlot0() {
        return -0x3FF;
    }
    /* 0x80008E2C. */
    virtual void UnkSlot1(UnkCameraModeEntry_801CCBF4 *entry, float arg1);
    /* 0x80008DA8. */
    virtual void UnkSlot2(UnkCameraModeEntry_801CCBF4 *entry);
    /* Does nothing (0x80008DA4). */
    virtual void UnkSlot3(UnkCameraModeEntry_801CCBF4 *entry);
    /* 0x80009274. */
    virtual ~CameraModeMtnViewer();
};
CHECK_SIZEOF(CameraModeMtnViewer, 0xAC);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
