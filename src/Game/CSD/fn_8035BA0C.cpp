/* This function lies between SaveCycleSave.cpp and FindNameIndex in all three regions.
 * The file boundary is inferred and the original file name is unknown. */
#include "Game/CSD/csdm.h"

namespace Chao {
namespace CSD {

Vector2 MakeVector2(f32 x, f32 y) {
    Vector2 result;
    result.x = x;
    result.y = y;
    return result;
}

} // namespace CSD
} // namespace Chao
