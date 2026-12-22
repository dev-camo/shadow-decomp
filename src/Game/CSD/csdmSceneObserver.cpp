/* The end of a scene's observer (file name inferred, see csdmSceneList.cpp). */
#include "Game/CSD/csdmScene.h"

namespace Chao {
namespace CSD {

/* RemoveObserver takes the scene out of m_subjects, so the iterator moves on before the call. A
 * scene listed twice in a row would leave it on a deleted node. */
CSceneObserver::~CSceneObserver() {
    std::list<CScene *>::iterator scene;
    for (scene = m_subjects.begin(); scene != m_subjects.end();) {
        (*scene++)->RemoveObserver(this);
    }
}

} // namespace CSD
} // namespace Chao
