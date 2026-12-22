/* Reads the fields of an element's packed word (MotionPalette.h). The original file name is
 * unknown. Definitions are in reverse address order (deferred inlining emits the last definition
 * first). */
#include "Game/CSD/MotionPalette.h"

namespace Chao {
namespace CSD {

int fn_8036172C(const Node *element) {
    return element->packed & 0xFF;
}

int fn_80361720(const Node *element) {
    return (element->packed >> 8) & 3;
}

int fn_80361714(const Node *element) {
    return (element->packed >> 12) & 3;
}

int fn_80361708(const Node *element) {
    return (element->packed >> 10) & 1;
}

int fn_803616FC(const Node *element) {
    return (element->packed >> 11) & 1;
}

int fn_803616F0(const Node *element) {
    return (element->packed >> 16) & 3;
}

int fn_803616E4(const Node *element) {
    return (element->packed >> 18) & 3;
}

} // namespace CSD
} // namespace Chao
