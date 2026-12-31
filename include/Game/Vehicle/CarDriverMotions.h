#ifndef GAME_VEHICLE_CARDRIVERMOTIONS_H
#define GAME_VEHICLE_CARDRIVERMOTIONS_H

#include "Game/Vehicle/CarTypes.h"
#include "Game/Player/ExternalMotion.h"
#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

/* The motions of a character that drives a car: VHICLEMOTION.MTP for the three cars and BIKE.MTP
 * for the bike (the class has no RTTI; its name, its functions' names and the file name are
 * inferred). It has one instance (Sonicteam::System::Singleton: TVehicleCar.cpp, its first
 * user, holds the accessor, and the accessor's static pointer comes after the guard and the object
 * in that file's .sbss, USA (GUPE8P) 0x805EF840, as Singleton.h describes). */
class CarDriverMotions {
  public:
    CarDriverMotions();
    /* Adds the two files to the resource requests (RequestResourceByIndex) and returns true, unless
     * it has done so before. It does not wait for them. */
    bool Request();
    /* Lets the next Request ask for the files again. */
    void ClearRequest();
    /* Returns the ids of the driver's motions, which TVehicleCarMove::UpdateMotions sends in a
     * Player::SetExternalMotionCommand. The result is a static object that the next call
     * overwrites. Unchecked: the resource manager (ResourceManager::Instance) must exist, the file
     * must be loaded, and both arguments must be in range. */
    const ExternalMotion *Get(CarType type, CarDriverMotion motion);

    /* 0x0 */ bool m_isRequested;
};
CHECK_SIZEOF(Vehicle::CarDriverMotions, 0x1);

/* The accessor of the one instance. */
typedef Sonicteam::System::Singleton<CarDriverMotions,
                                     Sonicteam::System::CreateStatic<CarDriverMotions> >
    CarDriverMotionsSingleton;

} // namespace Vehicle

#endif
