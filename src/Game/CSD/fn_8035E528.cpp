/* The library's byte swap (ByteOrder.h). The original file name is unknown and the function name is
 * inferred. */
#include "Game/CSD/ByteOrder.h"

namespace Chao {
namespace CSD {

void SwapBytes(void *data, int size) {
    switch (size) {
    case 2: {
        std::uint16_t *value = static_cast<std::uint16_t *>(data);

        *value = SwapU16(*value);
        break;
    }
    case 4: {
        std::uint32_t *value = static_cast<std::uint32_t *>(data);

        *value = SwapU32(*value);
        break;
    }
    }
}

} // namespace CSD
} // namespace Chao
