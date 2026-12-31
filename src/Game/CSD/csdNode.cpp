/* Reads the fields of an element's packed word (csdMotionPalette.h). The file name is inferred.
 * Definitions are in reverse address order (deferred inlining emits the last definition first). */
#include "Game/CSD/csdMotionPalette.h"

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
    return (element->packed & (1 << 10)) != 0;
}

int GetFlipV(const Node *element) {
    return (element->packed & (1 << 11)) != 0;
}

int GetAddressU(const Node *element) {
    return (element->packed >> 16) & 3;
}

int GetAddressV(const Node *element) {
    return (element->packed >> 18) & 3;
}

} // namespace CSD
} // namespace Chao
