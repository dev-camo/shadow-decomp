#ifndef GAME_CAMERAADJUST_H
#define GAME_CAMERAADJUST_H

#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraAdjust (class name from RTTI): the base class of the
 * PJSCamera camera adjusters, whose type infos list it as their base at offset 0. Its constructor
 * (0x8000B158) clears the word at 0x0, copies its parameter block into 0x4, constructs the two
 * views at 0x30 and 0x64, stores 0.0f in the three floats at 0x98 and clears the words at 0xA4 and
 * 0xA8; it stores this class's vtable (0x8051C4F8) at 0xAC, as the destructor (0x8000B0E4)
 * does before it destroys those three members. The adjusters' create functions allocate 0xB0 bytes
 * for an adjuster that adds no members. The camera window of the E3 2005 prototype (G9SJ8P,
 * 0x8000D12C) prints "Status", "SecCur", "RP" and "RA" of the current request's adjuster, and "P"
 * and "A" for the two durations of its parameter block; the names m_status, m_currentSec,
 * m_positionRate and m_aovRate are inferred from these labels.
 *
 * The virtual functions are declared in the order of this class's vtable: its first three entries
 * are null (pure) and the sixth is the destructor. The fourth, fifth and seventh (0x8000ADC8,
 * 0x8000ADC0, 0x8000ABA4) lie among this class's other functions (fn_8000ABA8, fn_8000ADD0),
 * not with the weak copies at the end of a file, so they are declared as ordinary out-of-line
 * functions (inferred). The UnkSlot names are placeholders; the parameter kinds follow the
 * implementations and the callers named in the comments, the pointer spellings, const qualifiers
 * and parameter names are inferred. */
class CameraAdjust {
  public:
    /* 0x8000B158. */
    CameraAdjust(const UnkCameraParams_8000B31C &params);

    /* Starts an adjustment towards points: copies them into both views, resets the elapsed time,
     * sets the state and both phases to 1 (a phase whose duration in m_params is near zero or not
     * positive starts at 2) and calls UnkSlot1 (behaviour from its body; placeholder name). */
    void fn_8000AF74(const UnkCameraModePoints_8000AA70 *points, CameraMode *mode);
    /* Advances the adjustment by delta and returns the view to use: the mode's own view unless the
     * state is 1, otherwise the adjusted view at 0x64, which takes over the mode's points and roll
     * once the first phase has reached 2 and its view angles once the second one has (behaviour
     * from its body; placeholder name). */
    UnkCameraModePoints_8000AA70 *fn_8000ADD0(CameraMode *mode, float delta);
    /* Sets the view angles of the adjusted view between the start view's and the mode's, by the
     * progress at 0xA0 (behaviour from its body; placeholder name). */
    void fn_8000AD90(CameraMode *mode);
    /* Turns the start view's up vector towards the mode's by the progress at 0x9C and stores it
     * in the adjusted view; does nothing while the two are already close (behaviour from its
     * body; placeholder name). */
    void fn_8000ABA8(CameraMode *mode);

    /* Set to 1 by fn_8000AF74 and to 2 by fn_8000ADD0 once the words at 0xA4 and 0xA8 are both 2;
     * fn_8000ADD0 adjusts the points only while it is 1. */
    /* 0x00 */ int m_status;
    /* A copy of the constructor's parameter block. fn_8000ADD0 passes its m_sec to UnkSlot3 and its
     * m_aovSec to UnkSlot4. */
    /* 0x04 */ UnkCameraParams_8000B31C m_params;
    /* fn_8000AF74 assigns the view it is given to field_0x64 and then field_0x64 to this one. */
    /* 0x30 */ UnkCameraModePoints_8000AA70 field_0x30;
    /* The view that fn_8000ADD0 returns while it adjusts the points. */
    /* 0x64 */ UnkCameraModePoints_8000AA70 field_0x64;
    /* fn_8000AF74 resets it to 0.0f; while m_status is 1, fn_8000ADD0 adds its float argument to
     * it. */
    /* 0x98 */ float m_currentSec;
    /* The results of UnkSlot3 and UnkSlot4, which fn_8000ADD0 replaces with 1.0f when m_currentSec
     * is greater than the m_sec or the m_aovSec of m_params. */
    /* 0x9C */ float m_positionRate;
    /* 0xA0 */ float m_aovRate;
    /* fn_8000AF74 sets both to 1, or to 2 when fn_8000B044 returns nonzero for the corresponding
     * float of m_params or that float is less than or equal to 0.0f. fn_8000ADD0 calls UnkSlot3
     * and UnkSlot2 while field_0xA4 is 1 and UnkSlot4 while field_0xA8 is 1, and sets each to 2
     * once m_currentSec is greater than the corresponding float. */
    /* 0xA4 */ int field_0xA4;
    /* 0xA8 */ int field_0xA8;
    /* 0xAC: vtable */

    /* The PJSCamera adjusters return the id that PJSCameraFactory registers them with (1-4). */
    virtual int UnkSlot0() = 0;
    /* fn_8000AF74 calls this with the view it was given and a camera mode. */
    virtual void UnkSlot1(const UnkCameraModePoints_8000AA70 *points, CameraMode *mode) = 0;
    /* fn_8000ADD0 calls this with its camera mode and float arguments. */
    virtual void UnkSlot2(CameraMode *mode, float arg1) = 0;
    /* Return arg0 divided by arg1 (0x8000ADC8, 0x8000ADC0). fn_8000ADD0 passes m_currentSec and the
     * m_sec of m_params to UnkSlot3 and m_currentSec and the m_aovSec to UnkSlot4. */
    virtual float UnkSlot3(float arg0, float arg1);
    virtual float UnkSlot4(float arg0, float arg1);
    /* 0x8000B0E4. */
    virtual ~CameraAdjust();
    /* Does nothing (0x8000ABA4). */
    virtual void UnkSlot6();
};
CHECK_SIZEOF(CameraAdjust, 0xB0);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
