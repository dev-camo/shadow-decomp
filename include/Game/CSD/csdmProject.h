#ifndef GAME_CSD_CSDMPROJECT_H
#define GAME_CSD_CSDMPROJECT_H

#include "Game/CSD/csdmSceneList.h"
#include "Game/CSD/CTexList.h"
#include "Game/CSD/csdAccess.h"
#include "Game/CSD/csdLoader.h"
#include "Game/CSD/csdmScene.h"
/* After the library's headers (see the note on <map> in csdm.h). */
#include <list>
#include <map>

/* The project object of the library (csdmProject.h/.cpp, the original names from the library's
 * allocation calls): the file data of a CSD project, the scenes created from it and the texture
 * list they draw with. The names CProject and Project are in the game's RTTI; Project is the
 * project's file data. The names of the functions and of the members are inferred. */
namespace Chao {
namespace CSD {

/* The supplied scene factory's observed interface. Only its first virtual slot is known;
 * the method name is inferred from the returned scene. */
class UnkSceneCreator_8036C0C4 {
  public:
    virtual CScene *Create() = 0;
};
CHECK_SIZEOF(Chao::CSD::UnkSceneCreator_8036C0C4, 0x4);

/* A project: its file data, scenes indexed by name and draw order, textures and fonts.
 * With project data, each update first applies queued removals and draw-order changes. */
class CProject : public CResourceBase<Project>, public CBase {
  public:
    virtual ~CProject();
    virtual void Copy(const CResourceBase<Project> &other);

    /* Reads the project file at path (name inferred). The file's directory is the current one
     * while the textures load, and the project's texture list type must be registered (an error
     * is reported if it is not). Returns 0 when a project is already loaded or the file is
     * empty, otherwise the texture list's Load result when the file has textures and a texture
     * list for their type exists, or 1. */
    int LoadFile(const char *path);

    /* Loads a project from the contents of a project file in memory, with the textures found
     * in directory when it is given (name inferred). The contents stay the caller's: the
     * project keeps the parts that ExtractFileParts copies out of them. Returns the texture
     * list's Load result when the file has textures and a texture list for their type exists,
     * otherwise 1. */
    int Load(void *file, u32 size, const char *directory);

    /* Takes the project data and the block that holds it: completes the data (NormalizeProject),
     * keeps the fonts as a CFontCollection for the scenes and sets them (name inferred). */
    template <class Release> void Attach(Project *project, unsigned char *block, Release release) {
        NormalizeProject(project);
        CResourceBase<Project>::Attach(project, block, release);
        if (GetData()->fonts != NULL) {
            CFontCollection *fonts = CSD_NEW(197) CFontCollection(GetData()->fonts, m_ref);

            SetFonts(fonts);
            delete fonts;
        }
    }

    /* Takes a scene out of the project when the next update runs (name inferred). */
    void RemoveScene(CScene *scene);

    /* The texture list the scenes are drawn with (names inferred). */
    RCPtr<CTexList> GetTexList() const;
    void SetTexList(const RCPtr<CTexList> &texList);

    /* Replaces the project's copy of the fonts (null removes it) and gives the fonts to every
     * scene (name inferred). */
    void SetFonts(const CFontCollection *fonts);

    /* The copy constructor: constructs the members, calls Initialize and then Copy through the
     * virtual table. Three of its seven calls copy a project that the caller's file created and
     * loaded (USA 0x800BFD38 in GiHPGaugeEnemyImpl's constructor, 0x8032E480 and 0x8033B700),
     * where a converting constructor from the resource base would lose to the implicit copy
     * constructor, so it takes a CProject (inferred); the other four pass what
     * UnkResourceManager_800122D4::GetData returns. Inline: the game's copy at 0x800BFF30 in the
     * USA release, which every caller in the game uses, follows its first caller,
     * GiHPGaugeEnemyImpl's constructor, as the out-of-line copies of inline functions do. The game
     * allocates projects through CBase's operator new (AllocObject with csdBase.h and line 40) and
     * the deleting destructor frees them through FreeObject, while CResourceBase<Project>'s type
     * record names no base, so CBase is a base of CProject itself. */
    CProject(const CProject &other) {
        Initialize();
        Copy(other);
    }

    /* Builds an empty project: constructs the members and calls Initialize. Inline: the game's
     * copy at 0x8003E808 in the USA release, which every caller in the game uses, is an out-of-line
     * copy of it. */
    CProject() {
        Initialize();
    }

    /* Takes every scene out of the project with RemoveScene (name inferred). */
    void RemoveAllScenes();

    /* The project's scene of that name, or a pointer that holds none (name inferred). */
    RCPtr<CScene> GetScene(const char *name);

    /* Creates the named scene (a path when name contains '/') and sets its motion, by index or by
     * name, with SetMotion, which ignores the current index, indices at or above the scene's motion
     * count and unknown names. The third form sets none. Returns a pointer that holds none when
     * project data or the named scene is absent. creator, when given, supplies the new scene
     * through its first virtual function; otherwise the project constructs it. */
    RCPtr<CScene> CreateScene(const char *name, int motion, UnkSceneCreator_8036C0C4 *creator);
    RCPtr<CScene> CreateScene(const char *name, const char *motion,
                              UnkSceneCreator_8036C0C4 *creator);
    RCPtr<CScene> CreateScene(const char *name, UnkSceneCreator_8036C0C4 *creator);

    /* Creates all scenes of the project, or those of the named folder and its subfolders (a path
     * when name contains '/'), sets motion 0 for each and returns them in a list. Returns a pointer
     * that holds none without project data or when there is no such folder. */
    RCPtr<CSceneList> CreateScenes(UnkSceneCreator_8036C0C4 *creator);
    RCPtr<CSceneList> CreateScenes(const char *name, UnkSceneCreator_8036C0C4 *creator);

    /* With project data, applies the queued removals and draw-order changes, then updates each
     * scene in draw order, by dt or by the library's default step. The normal scene update applies
     * its data scaling, pause, speed and frame bounds. */
    void Update(f32 dt);
    void Update();

    /* Draws the scenes in draw order with the project's texture list, between RenderState's
     * Enter and Leave, when project data and a texture list are present (name inferred). */
    void Draw();

    /* The two indexes allow repeated names and draw-order values. Member names are inferred from
     * the native insertion, strcmp and float comparisons. The members stand before the iterator
     * class below, which uses one of the maps, because the original has the name map's functions
     * before the order map's (USA (GUPE8P) 0x8036E5F4 and 0x8036E770). */
    typedef std::multimap<SceneName, RCPtr<CScene> > NameMap;
    typedef std::multimap<f32, RCPtr<CScene> > OrderMap;
    typedef std::list<RCPtr<CScene> > RemovalList;
    typedef std::pair<CScene *, f32> OrderChange;
    typedef std::list<OrderChange> OrderChangeList;

    /* 0x0C */ NameMap m_scenes;
    /* 0x1C */ OrderMap m_scenesByOrder;
    /* 0x2C */ RCPtr<CTexList> m_texList;
    /* 0x30 */ CFontCollection *m_fonts;
    /* 0x34 */ RemovalList m_removals;
    /* 0x40 */ OrderChangeList m_orderChanges;

    /* The public traversal wraps the order-map iterator and yields scenes, not map pairs
     * (class and operation names inferred). */
    class iterator {
      public:
        iterator() {}
        iterator(OrderMap::iterator position) : m_position(position) {}
        CScene &operator*() {
            return *m_position->second;
        }
        iterator &operator++() {
            ++m_position;
            return *this;
        }
        bool operator!=(const iterator &other) const {
            return m_position != other.m_position;
        }

      private:
        OrderMap::iterator m_position;
    };

    /* The scenes in draw order. */
    iterator begin();
    iterator end();

    /* What the constructors do once the members are constructed: clears m_fonts. */
    void Initialize();

    /* Puts a scene into the two maps. */
    void AddScene(const RCPtr<CScene> &scene);
    /* Takes a scene out of the maps and clears its project, if it has one. */
    void DetachScene(const RCPtr<CScene> &scene);
    void RemoveFromNameMap(const RCPtr<CScene> &scene);
    void RemoveFromOrderMap(const RCPtr<CScene> &scene);
    /* The project's reference to a scene, or a pointer that holds none when the order map does not
     * have the scene under its draw order. */
    RCPtr<CScene> FindScene(CScene *scene);

    /* Queues a scene that the project has for the next update, which detaches it. It is inline: the
     * game (USA 0x8036D700) and the North American Xbox release (0x2B5080) both have it directly
     * behind RemoveScene, its only caller, although their ordinary functions stand in opposite
     * order. */
    void QueueRemoval(CScene *scene) {
        RCPtr<CScene> reference = FindScene(scene);
        if (reference != NULL) {
            m_removals.push_back(reference);
        }
    }
    void ApplyRemovals();
    /* Moves the scenes of m_orderChanges, each with the draw order it had, to their present place
     * in the order map. */
    void ApplyOrderChanges();
    void ApplyOrderChange(OrderChangeList::iterator &change);

    /* The steps of CreateScenes: every scene of a folder and its subfolders, one of them, which
     * gets motion 0, and its creation, which adds it to the project and to scenes. */
    void CreateFolderScenes(SceneFolder *folder, const RCPtr<CSceneList> &scenes,
                            UnkSceneCreator_8036C0C4 *creator);
    void CreateFolderScene(Scene *data, const char *name, const RCPtr<CSceneList> &scenes,
                           UnkSceneCreator_8036C0C4 *creator);
    RCPtr<CScene> CreateScene(Scene *data, const char *name, const RCPtr<CSceneList> &scenes,
                              UnkSceneCreator_8036C0C4 *creator);
};
CHECK_OFFSETOF(Chao::CSD::CProject, m_texList, 0x2C);
CHECK_OFFSETOF(Chao::CSD::CProject, m_fonts, 0x30);
CHECK_SIZEOF(Chao::CSD::CProject, 0x4C);

CHECK_SIZEOF(Chao::CSD::CProject::NameMap, 0x10);
CHECK_SIZEOF(Chao::CSD::CProject::OrderMap, 0x10);
CHECK_SIZEOF(Chao::CSD::CProject::RemovalList, 0xC);
CHECK_SIZEOF(Chao::CSD::CProject::OrderChange, 0x8);
CHECK_SIZEOF(Chao::CSD::CProject::OrderChangeList, 0xC);
CHECK_SIZEOF(Chao::CSD::CProject::iterator, 0x4);

} // namespace CSD
} // namespace Chao

#endif
