/* The scenes of a folder by their names. The file name is inferred: the library names its files
 * after the class they define, and the csdm files lie in alphabetical order in the executable,
 * apart from csdmScene.cpp, which comes first. */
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

/* Matching workaround: stand-ins for functions the linker stripped from the game (inferred; the
 * bodies and names are not the original's). GC/2.7 places its copy of an inline function behind
 * the first function that uses it, and the scene map's end and the tree's (USA (GUPE8P)
 * 0x8036F410, 0x8036F43C) stand before fn_8036F470, the only remaining function that calls the
 * map's, so a function defined after it called end first. A stripped function of csdmProject.cpp
 * went through a list's scenes without calling the map's end itself (see there). Revisit if the
 * real bodies are found. */
CSceneList::SceneMap::iterator CSceneList::begin() {
    return m_scenes.begin();
}

CSceneList::SceneMap::iterator CSceneList::end() {
    return m_scenes.end();
}

} // namespace CSD
} // namespace Chao
