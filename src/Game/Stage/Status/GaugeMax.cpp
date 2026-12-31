/* The maximum of the hero and the dark gauge (name inferred). Its readers convert it to an integer
 * (see SharedConstants.h). The original file's name is unknown.
 *
 * That the constant had a file of its own is inferred. In USA (GUPE8P) it lies between the data of
 * MissionManagerTask.cpp and SavePoints.cpp (0x805F4BF0), in the PS2 release (SLUS-21261) behind
 * that of CityLaserHolder.cpp (0x813F10), and no file with code is linked at both places. */
#include "Game/Math/SharedConstants.h"

const float g_gaugeMax = 30000.0f;
