/* The start and shutdown of the library's common part. File and function names are inferred.
 * Definitions are in reverse address order (deferred inlining emits the last definition first). */
#include "Game/CSD/csdTexList.h"
#include "Game/CSD/csdMatrix.h"
#include "Game/CSD/csdBase.h"

namespace Chao {
namespace CSD {

void InitLibrary() {
    InitMatrixStack();
    InitTexLists();
}

void TermLibrary() {
    TermMatrixStack();
    TermTexLists();
}

} // namespace CSD
} // namespace Chao
