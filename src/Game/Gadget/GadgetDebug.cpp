/* DrawDebugCross, in a file of its own: the PS2 release (SLUS-21261) has it between the code of
 * TVehicleCar and VehicleCollision (0x402F90), far from the other gadget files. The file name is
 * inferred: here the files are linked in alphabetical order, and this one lies between
 * GadgetCrash3D and GadgetList. */
#include "Game/Gadget/GadgetDebug.h"
#include "Game/Debug/DebugDisp.h"

using Sonicteam::System::Geometry::Line;

void DrawDebugCross(const Vector3 &center, float halfLength) {
    Vector3 start;
    Vector3 end;

    start = end = center;
    start.x -= halfLength;
    end.x += halfLength;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);

    start = end = center;
    start.y -= halfLength;
    end.y += halfLength;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);

    start = end = center;
    start.z -= halfLength;
    end.z += halfLength;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);
}
