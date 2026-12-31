/* SonicteamUSA::System::Camera::CameraModeMtnViewer (class name from RTTI), USA (GUPE8P)
 * 0x80008D40-0x800092CC, the first file of .text. File name inferred from the class. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first), after the
 * in-class virtual functions GetId and CameraMode's OnInput (0x80008D48). The out-of-line copies of
 * the other inline functions follow the function that first calls them: the vector's three-float
 * constructor (0x80008E1C) after OnSwitchOn, and the vector's scaling operator, assignment and copy
 * constructor and GetPadManager (0x80009208) after OnUpdate, in reverse order of first use. */
#include "Game/Math/AngleConversion.h"
#include "Game/Camera/CameraMode.h"
#include "Game/System/Singleton.h"
/* Matching workaround: the headers DefaultDebugListener.h, KeyboardManager.h and MouseManager.h,
 * which this file does not use otherwise, stand in this order before PadManager.h for the start of
 * the file's .sbss (USA 0x805EDF80-0x805EDF91). It begins with the static pointers of the inline
 * accessors GetDefaultDebugListener, GetKeyboardManager, GetMouseManager and GetPadManager, in this
 * order, followed by the guard of the object that the last one constructs. The guards of the other
 * three are in the files of their copies (0x805EE174, 0x805EF331 and 0x805F0DA8). The compiler
 * emits the function-local statics of an inline function that is not a template in every file that
 * defines it, in definition order, also when the file does not call it, before those of the file's
 * own functions, and those of a template's function only where it is instantiated: the guard of
 * CreateStatic's Create comes when the copy of GetPadManager is compiled (measured). The linker
 * keeps the first copy. Declared without their bodies, the first three accessors leave the pointers
 * out of this file's .sbss (measured); defined, each compiles to the code of its copy (measured).
 * That the original file included the headers of these classes in this order is inferred from that
 * .sbss. DefaultDebugListener's type info names Singleton<DefaultDebugListener,
 * CreateStatic<DefaultDebugListener>> as a base, but the static data member of Singleton.h's
 * Singleton would come after the guard (measured), so GetDefaultDebugListener is written as a free
 * function; how the original declares that pointer is not established. Revisit when the original
 * headers or names are found. */
#include "Game/Debug/DefaultDebugListener.h"
#include "Game/Peripheral/KeyboardManager.h"
#include "Game/Peripheral/MouseManager.h"
#include "Game/Peripheral/PadManager.h"
#include "Game/Math/Geometry.h"
/* Matching workaround: the manager's declaration supplies the last pointer in this file's
 * .sbss (USA 0x805EDF94). Without it the first copy comes from CameraModeStop, after the guard
 * at 0x805EDF98. Revisit when the original camera header dependencies are known. */
#include "Game/Camera/CameraManager.h"
#include "Game/Camera/CameraModeMtnViewer.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

CameraModeMtnViewer::~CameraModeMtnViewer() {}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

using Sonicteam::System::Peripheral::PadEntry;
using Sonicteam::System::Peripheral::PadState;

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The first pad leads the camera:
 * - the second stick turns the eye around the look point;
 * - the first stick moves both points sideways and forwards, up and down on the control pad raise
 *   and lower them, faster the longer the distance between the points is;
 * - L moves the eye away from the look point and R moves it closer, down to a distance of 0.1.
 * Nothing happens while L2 or R2 is down, which the GameCube's pad does not have.
 * Each test compares the masked word with the mask, as the original does (rlwinm and cmplwi at
 * 0x80008E70); testing the masked word alone gives 216 instructions instead of 222 (measured). */
void CameraModeMtnViewer::OnUpdate(float, CameraRequest *) {
    PadEntry *element = GetPadManager()->GetEntry(0);

    if (!element || (element->state.held & PadState::BUTTON_L2) == PadState::BUTTON_L2 ||
        (element->state.held & PadState::BUTTON_R2) == PadState::BUTTON_R2) {
        return;
    }

    Vector3 offset;
    Vector3 eye(m_view.GetEye());
    Vector3 look(m_view.GetLook());

    {
        float turnY = element->state.substick.x;
        float turnX = element->state.substick.y;
        Matrix34 matrix(g_identityMatrix);

        offset = eye - look;

        Angle3 angles;
        GetAngleXY(offset, &angles.x, &angles.y);
        matrix.RotateY(angles.y + DegreesToRadians(2.0f * turnY));
        matrix.RotateX(DegreesToRadians(2.0f * turnX));
        matrix.RotateY(-angles.y);
        eye = matrix * offset + look;
    }

    float scale = (eye - look).Length() / 25.0f;

    {
        float moveX = element->state.stick.x;
        float moveZ = element->state.stick.y;
        Matrix34 matrix(g_identityMatrix);

        offset = eye - look;

        Angle3 angles;
        GetAngleXY(offset, &angles.x, &angles.y);
        matrix.RotateY(angles.y);
        offset = Vector3(moveX, 0.0f, moveZ);
        offset = matrix * offset;
        eye += offset * scale;
        look += offset * scale;
    }

    if ((element->state.held & PadState::BUTTON_UP) == PadState::BUTTON_UP) {
        eye.y += 0.5f * scale;
        look.y += 0.5f * scale;
    }
    if ((element->state.held & PadState::BUTTON_DOWN) == PadState::BUTTON_DOWN) {
        eye.y -= 0.5f * scale;
        look.y -= 0.5f * scale;
    }

    float factor = 1.0f;

    if ((element->state.held & PadState::BUTTON_L) == PadState::BUTTON_L) {
        factor += 0.03f;
    }
    if ((element->state.held & PadState::BUTTON_R) == PadState::BUTTON_R) {
        factor -= 0.03f;
    }
    if ((eye - look).Length() > 0.1f || factor > 1.0f) {
        eye = (eye - look) * factor + look;
    }

    m_view.SetPoints(eye, look);
}

/* Clears the roll and puts the eye at (0, 10, 20) and then the look point at the origin. Each new
 * point is constructed in the argument of SetEye and SetLook, where the original calls the
 * out-of-line copy of the vector's constructor (0x80008DD0, 0x80008DF4). */
void CameraModeMtnViewer::OnSwitchOn(CameraRequest *) {
    m_view.SetRoll(0.0f);

    m_view.SetEye(Vector3(0.0f, 10.0f, 20.0f));
    m_view.SetLook(Vector3(0.0f, 0.0f, 0.0f));
}

void CameraModeMtnViewer::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeMtnViewer::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeMtnViewer(params, unitIndex);
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
