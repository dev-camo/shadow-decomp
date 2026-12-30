/* csdmProject.cpp (original name from the library's allocation calls): a project's file, textures
 * and scenes. Definitions are in reverse address order (deferred inlining emits the last definition
 * first). The allocations pass the original's line numbers (see csdBase.h).
 *
 * The original file also held functions that the linker stripped from the game. GC/2.7 places its
 * copy of an inline function behind the first function that uses it, so the copies that no
 * remaining function explains show where the stripped ones stood and what they used. The functions
 * named CProject_Stripped... stand in for them; the bodies, names and signatures are inferred, not
 * the original's, and the linker strips them again. Addresses are those of the USA release
 * (GUPE8P). */
#include <cstring>
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdFileSystem.h"
#include "Game/CSD/csdPlatform.h"
#include "Game/CSD/RenderState.h"

namespace Chao {
namespace CSD {

/* The text reported when no registered texture list handles the project's type: "No texture
 * system that handles [type] was found." (in Japanese in the original); the arguments are the
 * four characters of the type. */
#define NO_TEXLIST_MESSAGE "[%c%c%c%c]を処理するテクスチャシステムが見つかりません。\n"

/* Matching workaround: stand-in for a stripped function (see the file comment). The copy of the
 * name map iterator's operator++ (0x8036E5C4) comes after everything ~CProject uses, so a function
 * defined before ~CProject used it first, in a place where GC/2.7 does not expand it, such as the
 * comparison below. Revisit if the real body is found. */
static RCPtr<CScene> CProject_StrippedGetNextScene(CProject *project,
                                                   CProject::NameMap::iterator scene) {
    if (++scene != project->m_scenes.end()) {
        return scene->second;
    }
    return RCPtr<CScene>(NULL);
}

CProject::~CProject() {
    NameMap::iterator scene;
    for (scene = m_scenes.begin(); scene != m_scenes.end();) {
        (scene++)->second->ClearProject();
    }
    if (m_fonts != NULL) {
        delete m_fonts;
        m_fonts = NULL;
    }
}

void CProject::Copy(const CResourceBase<Project> &other) {
    /* The native Copy requires another CProject: it also reads its texture and font fields. */
    const CProject &project = static_cast<const CProject &>(other);

    CResourceBase<Project>::Copy(other);
    m_texList = project.m_texList;
    if (m_fonts != NULL) {
        delete m_fonts;
        m_fonts = NULL;
    }
    if (project.m_fonts != NULL) {
        m_fonts = CSD_NEW(83) CFontCollection(*project.m_fonts);
    }
}

void CProject::Initialize() {
    m_fonts = NULL;
}

int CProject::LoadFile(const char *path) {
    int result = 1;

    if (GetData() != NULL) {
        return 0;
    }
    u32 size = GetFileSize(path);
    if (size == 0) {
        return 0;
    }
    void *file = Alloc(size, __FILE__, 134);
    ReadFile(file, path);

    void *projectPart;
    void *texturePart;
    u32 projectSize;
    u32 textureSize;
    Project *project;

    ExtractFileParts(&projectPart, &projectSize, &texturePart, &textureSize, file, size);
    LoadProject(&project, projectPart);
    if (texturePart != NULL) {
        char savedDirectory[256];

        GetDirectory(savedDirectory, sizeof(savedDirectory));

        /* The casts choose the overload of strrchr for text that can be changed. With it GC/2.7
         * tests the first result before the copy to the variable's register, as in the original.
         * With the overload for const text that takes a second variable, and the North American
         * Xbox release (0x2B47C0) has a single one. */
        char *directoryEnd = strrchr(const_cast<char *>(path), '/');
        if (directoryEnd == NULL) {
            directoryEnd = strrchr(const_cast<char *>(path), '\\');
        }
        if (directoryEnd != NULL) {
            char *directory = static_cast<char *>(Alloc(strlen(path) + 1, __FILE__, 161));
            int length = directoryEnd - path;

            strncpy(directory, path, length);
            directory[length] = '\0';
            SetDirectory(directory);
            Free(directory);
        }

        RCPtr<CTexList> texList = CreateTexList(project->texListType);
        if (texList != NULL) {
            result = texList->Load(texturePart, textureSize);
            if (result > 0) {
                SetTexList(texList);
            }
        } else {
            const char *type = reinterpret_cast<const char *>(&project->texListType);

            if (GetPlatform()->IsBigEndian()) {
                PrintError(NO_TEXLIST_MESSAGE, type[0], type[1], type[2], type[3]);
            } else {
                PrintError(NO_TEXLIST_MESSAGE, type[3], type[2], type[1], type[0]);
            }
        }
        Free(texturePart);
        SetDirectory(savedDirectory);
    }
    Attach(project, static_cast<unsigned char *>(projectPart), RCPtr<unsigned char>::FreeRelease());
    Free(file);
    return result;
}

int CProject::Load(void *file, u32 size, const char *directory) {
    int result = 1;
    void *projectPart;
    void *texturePart;
    u32 projectSize;
    u32 textureSize;
    Project *project;

    ExtractFileParts(&projectPart, &projectSize, &texturePart, &textureSize, file, size);
    LoadProject(&project, projectPart);
    Attach(project, static_cast<unsigned char *>(projectPart), RCPtr<unsigned char>::FreeRelease());
    if (texturePart != NULL) {
        char savedDirectory[256];

        GetDirectory(savedDirectory, sizeof(savedDirectory));
        if (directory != NULL) {
            SetDirectory(directory);
        }

        RCPtr<CTexList> texList = CreateTexList(project->texListType);
        if (texList != NULL) {
            result = texList->Load(texturePart, textureSize);
            if (result) {
                SetTexList(texList);
            }
        } else {
            /* The original reads the characters of the type through the type's value taken as a
             * pointer (LoadFile reads them from the project data). */
            const char *type = reinterpret_cast<const char *>(project->texListType);

            if (GetPlatform()->IsBigEndian()) {
                PrintError(NO_TEXLIST_MESSAGE, type[0], type[1], type[2], type[3]);
            } else {
                PrintError(NO_TEXLIST_MESSAGE, type[3], type[2], type[1], type[0]);
            }
        }
        Free(texturePart);
        SetDirectory(savedDirectory);
    }
    return result;
}

void CProject::Update() {
    if (GetData() == NULL) {
        return;
    }
    ApplyRemovals();
    ApplyOrderChanges();

    OrderMap::iterator scene;
    for (scene = m_scenesByOrder.begin(); scene != m_scenesByOrder.end(); ++scene) {
        scene->second->Update();
    }
}

void CProject::Update(f32 dt) {
    if (GetData() == NULL) {
        return;
    }
    ApplyRemovals();
    ApplyOrderChanges();

    OrderMap::iterator scene;
    for (scene = m_scenesByOrder.begin(); scene != m_scenesByOrder.end(); ++scene) {
        scene->second->Update(dt);
    }
}

void CProject::Draw() {
    if (GetData() == NULL) {
        return;
    }
    if (!m_texList) {
        return;
    }
    GetRenderState().Enter();

    OrderMap::iterator scene;
    for (scene = m_scenesByOrder.begin(); scene != m_scenesByOrder.end(); ++scene) {
        scene->second->Draw(m_texList);
    }
    GetRenderState().Leave();
}

RCPtr<CScene> CProject::CreateScene(const char *name, int motion, CSceneCreator *creator) {
    if (GetData() == NULL) {
        return RCPtr<CScene>(NULL);
    }
    RCPtr<CScene> scene = CreateScene(name, creator);
    if (scene != NULL) {
        scene->SetMotion(motion);
    }
    return scene;
}

RCPtr<CScene> CProject::CreateScene(const char *name, const char *motion, CSceneCreator *creator) {
    if (GetData() == NULL) {
        return RCPtr<CScene>(NULL);
    }
    RCPtr<CScene> scene = CreateScene(name, creator);
    if (scene != NULL) {
        scene->SetMotion(motion);
    }
    return scene;
}

void CProject::RemoveScene(CScene *scene) {
    QueueRemoval(scene);
}

void CScene::ClearProject() {
    m_project = NULL;
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The copy of the
 * name map iterator's operator-> (0x8036D6D4) stands between GetScene and RemoveScene. Where a
 * whole statement is the call of an expanded function, GC/2.7 leaves the calls in its object
 * expression, as in ~CProject. Revisit if the real body is found. */
static void CProject_StrippedReleaseScenes(CProject *project, const char *name) {
    std::pair<CProject::NameMap::iterator, CProject::NameMap::iterator> range =
        project->m_scenes.equal_range(name);

    for (; range.first != range.second; ++range.first) {
        range.first->second->ClearProject();
    }
}

RCPtr<CScene> CProject::GetScene(const char *name) {
    std::pair<NameMap::iterator, NameMap::iterator> range = m_scenes.equal_range(name);
    if (range.first != range.second) {
        return range.first->second;
    }
    return RCPtr<CScene>(NULL);
}

RCPtr<CSceneList> CProject::CreateScenes(CSceneCreator *creator) {
    if (GetData() == NULL) {
        return RCPtr<CSceneList>(NULL);
    }
    RCPtr<CSceneList> scenes(CSD_NEW(662) CSceneList, RCPtr<CSceneList>::DeleteRelease());
    CreateFolderScenes(GetData()->root, scenes, creator);
    return scenes;
}

RCPtr<CSceneList> CProject::CreateScenes(const char *name, CSceneCreator *creator) {
    if (GetData() == NULL) {
        return RCPtr<CSceneList>(NULL);
    }
    SceneFolder *folder = NULL;
    if (strchr(name, '/') != NULL) {
        folder = GetFolderByPath(name, GetData());
    } else {
        folder = GetFolderByName(name, GetData());
    }
    if (folder == NULL) {
        return RCPtr<CSceneList>(NULL);
    }
    RCPtr<CSceneList> scenes(CSD_NEW(718) CSceneList, RCPtr<CSceneList>::DeleteRelease());
    CreateFolderScenes(folder, scenes, creator);
    return scenes;
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The assignment
 * operator of the iterator of a scene list's map (0x8036D2F0) stands between CreateFolderScenes and
 * the CreateScenes above, and no remaining function of this file uses it. The function did not call
 * the map's end itself: the game has that copy from csdmSceneList.cpp (0x8036F410), and the linker
 * would have kept one from this file, which comes first. Revisit if the real body is found. */
static void CProject_StrippedRemoveScenes(CProject *project, const RCPtr<CSceneList> &scenes) {
    CSceneList::SceneMap::iterator scene;

    for (scene = scenes->begin(); scene != scenes->end(); ++scene) {
        project->RemoveScene(&*scene->second);
    }
}

void CProject::CreateFolderScenes(SceneFolder *folder, const RCPtr<CSceneList> &scenes,
                                  CSceneCreator *creator) {
    for (int i = 0; i < folder->sceneCount; ++i) {
        CreateFolderScene(folder->scenes[folder->sceneNames[i].index], folder->sceneNames[i].name,
                          scenes, creator);
    }
    for (int i = 0; i < folder->folderCount; ++i) {
        CreateFolderScenes(&folder->folders[i], scenes, creator);
    }
}

void CProject::CreateFolderScene(Scene *data, const char *name, const RCPtr<CSceneList> &scenes,
                                 CSceneCreator *creator) {
    RCPtr<CScene> scene = CreateScene(data, name, scenes, creator);
    scene->SetMotion(0);
}

void CProject::AddScene(const RCPtr<CScene> &scene) {
    m_scenes.insert(std::pair<const char *, RCPtr<CScene> >(scene->GetName(), scene));
    m_scenesByOrder.insert(std::pair<f32, RCPtr<CScene> >(scene->GetDrawOrder(), scene));
}

void CProject::DetachScene(const RCPtr<CScene> &scene) {
    if (scene->GetProject()) {
        RemoveFromNameMap(scene);
        scene->ClearProject();
        RemoveFromOrderMap(scene);
    }
}

void CProject::RemoveFromNameMap(const RCPtr<CScene> &scene) {
    std::pair<NameMap::iterator, NameMap::iterator> range = m_scenes.equal_range(scene->GetName());
    for (; range.first != range.second; ++range.first) {
        if (range.first->second == scene) {
            m_scenes.erase(range.first);
            break;
        }
    }
}

void CProject::RemoveFromOrderMap(const RCPtr<CScene> &scene) {
    std::pair<OrderMap::iterator, OrderMap::iterator> range =
        m_scenesByOrder.equal_range(scene->GetDrawOrder());
    for (; range.first != range.second; ++range.first) {
        if (range.first->second == scene) {
            m_scenesByOrder.erase(range.first);
            break;
        }
    }
}

RCPtr<CScene> CProject::FindScene(CScene *scene) {
    std::pair<OrderMap::iterator, OrderMap::iterator> range =
        m_scenesByOrder.equal_range(scene->GetDrawOrder());
    for (; range.first != range.second; ++range.first) {
        if (&*range.first->second == scene) {
            return range.first->second;
        }
    }
    return RCPtr<CScene>(NULL);
}

CProject::iterator CProject::begin() {
    return iterator(m_scenesByOrder.begin());
}

CProject::iterator CProject::end() {
    return iterator(m_scenesByOrder.end());
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The copies of the
 * size of the name map's tree (0x8036CC28, 0x8036CC4C) stand between ApplyOrderChanges and end.
 * Revisit if the real body is found. */
static int CProject_StrippedGetSceneCount(const CProject *project) {
    return project->m_scenes.size();
}

void CProject::ApplyOrderChanges() {
    for (OrderChangeList::iterator change = m_orderChanges.begin(); change != m_orderChanges.end();
         ++change) {
        ApplyOrderChange(change);
    }
    m_orderChanges.clear();
}

void CProject::ApplyOrderChange(OrderChangeList::iterator &change) {
    std::pair<OrderMap::iterator, OrderMap::iterator> range =
        m_scenesByOrder.equal_range(change->second);
    RCPtr<CScene> scene;
    for (; range.first != range.second; ++range.first) {
        if (&*range.first->second == change->first) {
            scene = range.first->second;
            m_scenesByOrder.erase(range.first);
            break;
        }
    }
    if (scene != RCPtr<CScene>(NULL)) {
        m_scenesByOrder.insert(std::pair<f32, RCPtr<CScene> >(scene->GetDrawOrder(), scene));
    }
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The copies between
 * SetTexList and ApplyOrderChange (0x8036C670-0x8036C8E0) are those of an insertion into each of
 * the two maps, of the assignment to an iterator of the name map, and of the order map's begin and
 * end, which were both called before the insertion. The North American Xbox release has CScene's
 * constructor here, too (0x2B5B00), before the remaining functions that call it, so the function
 * also created scenes: perhaps a copy of each scene of another project. The original's line of the
 * allocation is not known. Revisit if the real body is found. */
static void CProject_StrippedCopyScenes(CProject *project, CProject *other) {
    CProject::NameMap::iterator scene;

    for (scene = other->m_scenes.begin(); scene != other->m_scenes.end(); ++scene) {
        RCPtr<CScene> copy(CSD_NEW(__LINE__) CScene, RCPtr<CScene>::DeleteRelease());

        copy->Copy(*scene->second);
        project->m_scenes.insert(std::pair<const char *, RCPtr<CScene> >(copy->GetName(), copy));
    }

    CProject::OrderMap::iterator ordered = other->m_scenesByOrder.begin();
    CProject::OrderMap::iterator end = other->m_scenesByOrder.end();

    for (; ordered != end; ++ordered) {
        RCPtr<CScene> copy;

        copy = project->GetScene(ordered->second->GetName());
        project->m_scenesByOrder.insert(std::pair<f32, RCPtr<CScene> >(copy->GetDrawOrder(), copy));
    }
}

void CProject::SetTexList(const RCPtr<CTexList> &texList) {
    m_texList = texList;
}

RCPtr<CTexList> CProject::GetTexList() const {
    return m_texList;
}

void CProject::SetFonts(const CFontCollection *fonts) {
    if (m_fonts != NULL) {
        delete m_fonts;
        m_fonts = NULL;
    }
    if (fonts != NULL) {
        m_fonts = CSD_NEW(1318) CFontCollection(*fonts);
    }
    for (NameMap::iterator scene = m_scenes.begin(); scene != m_scenes.end(); ++scene) {
        scene->second->SetFonts(fonts);
    }
}

void CProject::ApplyRemovals() {
    for (RemovalList::iterator scene = m_removals.begin(); scene != m_removals.end(); ++scene) {
        DetachScene(*scene);
    }
    m_removals.clear();
}

void CProject::RemoveAllScenes() {
    iterator scene;
    for (scene = begin(); scene != end(); ++scene) {
        RemoveScene(&*scene);
    }
}

RCPtr<CScene> CProject::CreateScene(const char *name, CSceneCreator *creator) {
    if (GetData() == NULL) {
        return RCPtr<CScene>(NULL);
    }
    Scene *data = NULL;
    const char *key = NULL;
    if (strchr(name, '/') != NULL) {
        data = GetSceneByPath(name, GetData(), &key);
    } else {
        data = GetSceneByName(name, GetData(), &key);
    }
    if (data == NULL) {
        return RCPtr<CScene>(NULL);
    }
    RCPtr<CScene> scene(NULL);
    if (creator != NULL) {
        scene.Reset(creator->Create());
    } else {
        scene.Reset(CSD_NEW(1401) CScene, RCPtr<CScene>::DeleteRelease());
    }
    scene->Attach(data, m_ref, key, this, m_fonts);
    AddScene(scene);
    return scene;
}

RCPtr<CScene> CProject::CreateScene(Scene *data, const char *name, const RCPtr<CSceneList> &scenes,
                                    CSceneCreator *creator) {
    RCPtr<CScene> scene(NULL);
    if (creator != NULL) {
        scene.Reset(creator->Create());
    } else {
        scene.Reset(CSD_NEW(1427) CScene, RCPtr<CScene>::DeleteRelease());
    }
    scene->Attach(data, m_ref, name, this, m_fonts);
    AddScene(scene);
    scenes->AddScene(scene);
    return scene;
}

} // namespace CSD
} // namespace Chao
