/* Reads the fields of an element's packed word (MotionPalette.h). The original file name is
 * unknown. Definitions are in reverse address order (deferred inlining emits the last definition
 * first). */
#include "Game/CSD/MotionPalette.h"

namespace Chao {
namespace CSD {

int GetBlendMode(const Node *element) {
    return element->packed & 0xFF;
}

int GetVertexAlphaMode(const Node *element) {
    return (element->packed >> 8) & 3;
}

int GetFilter(const Node *element) {
    return (element->packed >> 12) & 3;
}

int GetFlipU(const Node *element) {
    return (element->packed >> 10) & 1;
}

int GetFlipV(const Node *element) {
    return (element->packed >> 11) & 1;
}

int GetAddressU(const Node *element) {
    return (element->packed >> 16) & 3;
}

int GetAddressV(const Node *element) {
    return (element->packed >> 18) & 3;
}

} // namespace CSD
} // namespace Chao
