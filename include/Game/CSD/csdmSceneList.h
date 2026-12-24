#ifndef GAME_CSD_CSDMSCENELIST_H
#define GAME_CSD_CSDMSCENELIST_H

#include <cstring>
#include "Game/CSD/csdBase.h"
#include "Game/CSD/csdRCObject.h"
#include "Game/CSD/csdmScene.h"
/* After the library's headers (see the note on <map> in csdm.h). */
#include <map>
#include "layout_check.h"

namespace Chao {
namespace CSD {

/* The key of the maps that hold scenes by name: the scene's own string, not a copy (class and
 * member names inferred). CSceneList::GetScene (USA (GUPE8P) 0x8036F470) builds a key from its
 * argument in a temporary, and in the North American Xbox release operator< is a member function
 * with one argument (0x2B7510), which std::less calls. */
class SceneName {
  public:
    SceneName(const char *text) : m_text(text) {}

    bool operator<(const SceneName &other) const {
        return strcmp(m_text, other.m_text) < 0;
    }

  private:
    /* 0x0 */ const char *m_text;
};
CHECK_SIZEOF(Chao::CSD::SceneName, 0x4);

/* The named collection returned when creating a folder's scenes. The class name is from its
 * RCPtr holder's RTTI; the map and operation names are inferred from the native tree routines. */
class CSceneList : public CBase {
  public:
    typedef std::map<SceneName, RCPtr<CScene> > SceneMap;
    CSceneList() {}
    /* The scenes of the list (inferred; not in the game, see csdmSceneList.cpp). */
    SceneMap::iterator begin();
    SceneMap::iterator end();
    /* The scene of that name, or a pointer that holds none. */
    RCPtr<CScene> GetScene(const char *name);
    /* Adds a scene under its name. */
    void AddScene(const RCPtr<CScene> &scene);

    /* 0x00 */ SceneMap m_scenes;
};
CHECK_SIZEOF(Chao::CSD::CSceneList, 0x10);
CHECK_SIZEOF(Chao::CSD::CSceneList::SceneMap, 0x10);

} // namespace CSD
} // namespace Chao

#endif
