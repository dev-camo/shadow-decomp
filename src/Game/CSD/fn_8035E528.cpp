/* The library's byte swap (ByteOrder.h). The original file name is unknown and the function name is
 * inferred. */
#include "Game/CSD/ByteOrder.h"

namespace Chao {
namespace CSD {

void SwapBytes(void *data, int size) {
    switch (size) {
    case 2: {
        u16 *value = static_cast<u16 *>(data);

        *value = SwapU16(*value);
        break;
    }
    case 4: {
        u32 *value = static_cast<u32 *>(data);

        *value = SwapU32(*value);
        break;
    }
    }
}

} // namespace CSD
} // namespace Chao
