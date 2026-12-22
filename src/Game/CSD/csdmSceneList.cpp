/* The scenes of a folder by their names. The file name is inferred: the library names its files
 * after the class they define, and the csdm files lie in alphabetical order in the executable. */
#include "Game/CSD/csdmSceneList.h"

namespace Chao {
namespace CSD {

void CSceneList::fn_8036F4F0(const RCPtr<CScene> &scene) {
    m_scenes.insert(std::pair<const char *, RCPtr<CScene> >(scene->fn_803674F8(), scene));
}

RCPtr<CScene> CSceneList::fn_8036F470(const char *name) {
    SceneMap::iterator scene;
    scene = m_scenes.find(name);
    if (scene != m_scenes.end()) {
        return scene->second;
    }
    return RCPtr<CScene>(NULL);
}

} // namespace CSD
} // namespace Chao
