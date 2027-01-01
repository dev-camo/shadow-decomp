/* The file name and boundary are inferred. The name is that of the class TPerfomance, without its T
 * (see VehicleCar.cpp). In the Xbox builds a float set to 1/60 lies between the name pointers for
 * "TOneFileAsync" and "TPerfomance". The latter is followed by the same position and size as below.
 * In all three GameCube releases the frame time starts at the next eight-byte boundary after the
 * task manager's busy flag. */
#include "Game/System/Perfomance.h"
#include "Game/Math/ColorARGB.h"
#include "Game/Math/Rect.h"

RenderTimer g_renderTimers[2];

float g_unclampedFrameTime;

/* The release builds initialize these display settings but never read them.
 * Their names are inferred from their types and initial values. */
static Point<int> s_position = Point<int>(0x16E, 0);
static Size<int> s_size = Size<int>(0x10C, 0x30);
static ColorARGB s_colors[2] = {
    ColorARGB(0xFF, 0xFF, 0x00),
    ColorARGB(0xFF, 0x00, 0xFF),
};
