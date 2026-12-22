/* The start and shutdown of the library's common part. The original file name is unknown; function
 * names are inferred. Definitions are in reverse address order (deferred inlining emits the last
 * definition first). */
#include "Game/CSD/CTexList.h"
#include "Game/CSD/Matrix.h"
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
