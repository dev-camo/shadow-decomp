/* The bullet record that entries 0x18, 0x3D and 0x3E of the table lbl_8051D720 address: it has no
 * functions, only a length of 60 metres at 0x10. The original file's name is unknown; the record
 * has its own start-up function in .ctors, right after the one of the BulletSatelliteLaser file. */
#include "Game/MetersToUnits.h"
#include "Game/UnkParams_80051D10.h"

UnkFactory_8051DDC8 lbl_8054DB70 = {
    0, 0, 0, 0, MetersToUnits(60.0f),
};
