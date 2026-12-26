/* csdmScene.cpp (original name from the library's allocation calls): the scene. With deferred
 * inlining the compiler generates the last definition first, so the definitions are in reverse
 * address order. A scene does not own its observers; its destructor only ends the connections.
 * The allocations pass the original's line numbers (see csdBase.h).
 *
 * The original file also held functions that the linker stripped from the game. GC/2.7 places its
 * copy of an inline function behind the first function that uses it, so the copies that no
 * remaining function explains show where the stripped ones stood and what they used. The E3 2005
 * prototype (G9SJ8P), which was compiled with more inlining, has copies at six of these places,
 * too. One constructor, AddObserver, GetParent and the functions named CScene_Stripped... stand in
 * for the stripped ones; the bodies, names and signatures are inferred, not the original's, and the
 * linker strips them again. Addresses are those of the USA release (GUPE8P). */
/* Matching workaround: <cmath> is included as in csdAccess.cpp. CScene::Initialize addresses each
 * of its .rodata constants separately. */
#include <cmath>
#include <new>
#include "Game/CSD/Animation.h"
#include "Game/CSD/CPlatform.h"
#include "Game/CSD/Draw.h"
#include "Game/CSD/csdmNode.h"
#include "Game/CSD/csdmScene.h"
#include "Game/CSD/Screen.h"
#include "Game/CSD/csdAccess.h"

namespace Chao {
namespace CSD {

/* The step of an update that is not given one: 1/60 of a second at first (name inferred). */
static f32 s_defaultStep = 0.016666f;

CScene::~CScene() {
    Notify(&CSceneObserver::OnSubjectDestroyed, GetSubject());
    m_observers.clear();

    NodeMap::iterator entry;
    for (entry = m_nodes.begin(); entry != m_nodes.end();) {
        (entry++)->second->ClearScene();
    }

    if (m_motion != NULL) {
        m_motion->~CMotion();
        m_motion = NULL;
    }
    if (m_fonts != NULL) {
        m_fonts->~CFontCollection();
        m_fonts = NULL;
    }
    if (m_palette != NULL) {
        m_palette->~CMotionPalette();
        m_palette = NULL;
    }
    Free(m_objects);
    if (m_rootPattern != NULL) {
        delete m_rootPattern;
        m_rootPattern = NULL;
    }
}

void CScene::Copy(const CResourceBase<Scene> &other) {
    const CScene &scene = static_cast<const CScene &>(other);

    CResourceBase<Scene>::Copy(other);
    if (m_motion != NULL) {
        m_motion->~CMotion();
        m_motion = NULL;
    }
    if (scene.m_motion != NULL) {
        m_motion = ::new (&m_objects->motion) CMotion(*scene.m_motion);
    }
    if (m_fonts != NULL) {
        m_fonts->~CFontCollection();
        m_fonts = NULL;
    }
    if (scene.m_fonts != NULL) {
        m_fonts = ::new (&m_objects->fonts) CFontCollection(*scene.m_fonts);
    }
    CreatePalette();
    m_parent = scene.m_parent;
    m_lastFrame = scene.m_lastFrame;
    m_frame = scene.m_frame;
    m_speed = scene.m_speed;
    m_startFrame = scene.m_startFrame;
    m_endFrame = scene.m_endFrame;
    m_motionIndex = scene.m_motionIndex;
    m_paused = scene.m_paused;
    m_motionRepeat = scene.m_motionRepeat;
    /* The original writes the index both before and after it assigns the repeat policy. */
    m_motionIndex = scene.m_motionIndex;
}

void CScene::Initialize() {
    m_motion = NULL;
    m_fonts = NULL;
    m_motionIndex = -1;
    m_lastFrame = 0.0f;
    m_frame = 0.0f;
    m_speed = 1.0f;
    m_palette = NULL;
    m_parent.Reset(NULL);
    m_rootPattern = NULL;
    m_paused = 0;
    m_name = NULL;
    m_drawOrder = 0.0f;
    m_project = NULL;
    if (m_objects == NULL) {
        m_objects = static_cast<SceneObjects *>(Alloc(sizeof(SceneObjects), __FILE__, 173));
    }
}

const char *CScene::GetName() const {
    return m_name;
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The copies of
 * CMotion's copy constructor and of CResourceBase<Motion>::Copy (0x80367460, 0x803674B8) stand
 * between GetName and SetMotion. Revisit if the real body is found. */
static void CScene_StrippedSetMotion(CScene *scene, const CMotion &motion) {
    scene->m_motion = ::new (&scene->m_objects->motion) CMotion(motion);
}

void CScene::SetMotion(int index) {
    if (index == m_motionIndex) {
        return;
    }

    CMotion *motion = NULL;

    if (index < GetData()->nameCount) {
        if (m_motion != NULL) {
            m_motion->~CMotion();
            m_motion = NULL;
        }
        motion = ::new (&m_objects->motion) CMotion(&GetData()->motions[index], m_ref);
        m_motion = motion;
        m_motionIndex = index;
        if (GetData()->version >= 2) {
            const FrameRange *ranges = GetData()->frameRanges;

            if (ranges != NULL) {
                SetMotionStart(ranges[index].start);
                SetMotionEnd(ranges[index].end);
            }
        }
    }
}

void CScene::SetMotion(const char *name) {
    int index = FindMotion(name);

    if (index >= 0) {
        SetMotion(index);
    }
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The copies of
 * the destructors of CMotion and CResourceBase<Motion> (0x8036716C, 0x803671D4) stand between
 * SetMotion and FindMotion. Revisit if the real body is found. */
static void CScene_StrippedClearMotion(CScene *scene) {
    if (scene->m_motion != NULL) {
        scene->m_motion->~CMotion();
        scene->m_motion = NULL;
    }
}

int CScene::FindMotion(const char *name) {
    return FindSceneNameIndex(GetData(), name);
}

void CScene::SetSpeed(f32 speed) {
    m_speed = speed;
}

f32 CScene::GetSpeed() const {
    return m_speed;
}

void CScene::CreatePalette() {
    if (m_palette != NULL) {
        m_palette->~CMotionPalette();
        m_palette = NULL;
    }
    if (GetData() != NULL) {
        if (m_fonts != NULL) {
            m_palette = ::new (&m_objects->palette) CMotionPalette(GetData(), m_fonts->GetData());
        } else {
            m_palette = ::new (&m_objects->palette) CMotionPalette(GetData(), NULL);
        }
    }
}

void CScene::Update() {
    Update(s_defaultStep);
}

void CScene::Update(f32 step) {
    if (GetData() == NULL) {
        return;
    }

    Notify(&CSceneObserver::OnBeforeUpdate, this);
    for (CallbackList::iterator callback = m_beforeUpdateCallbacks.begin();
         callback != m_beforeUpdateCallbacks.end();) {
        if (!(*callback)->Invoke(this)) {
            callback = m_beforeUpdateCallbacks.erase(callback);
        } else {
            ++callback;
        }
    }

    if (m_lastFrame >= m_endFrame && m_speed > 0.0f) {
        m_motionRepeat.OnReachEnd(this);
        Notify(&CSceneObserver::OnReachEnd, this);
        for (CallbackList::iterator callback = m_endCallbacks.begin();
             callback != m_endCallbacks.end();) {
            if (!(*callback)->Invoke(this)) {
                callback = m_endCallbacks.erase(callback);
            } else {
                ++callback;
            }
        }
    }

    if (m_lastFrame <= m_startFrame && m_speed < 0.0f) {
        m_motionRepeat.OnReachStart(this);
        Notify(&CSceneObserver::OnReachStart, this);
        for (CallbackList::iterator callback = m_startCallbacks.begin();
             callback != m_startCallbacks.end();) {
            if (!(*callback)->Invoke(this)) {
                callback = m_startCallbacks.erase(callback);
            } else {
                ++callback;
            }
        }
    }

    const Motion *motion = NULL;
    if (m_motion != NULL) {
        motion = m_motion->GetData();
    }

    MotionPattern *parent = NULL;
    if (m_parent != NULL) {
        parent = m_parent->GetMotionPattern()->GetData();
    } else if (m_rootPattern != NULL) {
        m_rootPattern->UpdateTransform();
        parent = m_rootPattern->GetData();
    }

    const FontCollection *fonts = NULL;
    if (m_fonts != NULL) {
        fonts = m_fonts->GetData();
    }

    NodeMap::iterator node;
    for (node = m_nodes.begin(); node != m_nodes.end(); ++node) {
        node->second->CopyLinkedChannels();
    }
    UpdatePalette(m_palette->GetData(), GetData(), motion, fonts, m_frame, parent);

    Notify(&CSceneObserver::OnAfterUpdate, this);
    for (CallbackList::iterator callback = m_afterUpdateCallbacks.begin();
         callback != m_afterUpdateCallbacks.end();) {
        if (!(*callback)->Invoke(this)) {
            callback = m_afterUpdateCallbacks.erase(callback);
        } else {
            ++callback;
        }
    }

    if (m_paused == 0) {
        m_lastFrame = m_frame;
        m_frame += step * (m_speed * GetData()->frameRate);
        if (m_frame > m_endFrame) {
            m_frame = m_endFrame;
        } else if (m_frame < m_startFrame) {
            m_frame = m_startFrame;
        }
    }

    for (node = m_nodes.begin(); node != m_nodes.end(); ++node) {
        if (node->second->GetObserverCount() > 0) {
            node->second->NotifyUpdate();
        }
    }
}

void CScene::Draw(const RCPtr<CTexList> &textures) {
    if (GetData() == NULL) {
        return;
    }

    Notify(&CSceneObserver::OnBeforeDraw, this);
    for (CallbackList::iterator callback = m_beforeDrawCallbacks.begin();
         callback != m_beforeDrawCallbacks.end();) {
        if (!(*callback)->Invoke(this)) {
            callback = m_beforeDrawCallbacks.erase(callback);
        } else {
            ++callback;
        }
    }

    GetPlatform()->Begin();
    const FontCollection *fonts = NULL;
    if (m_fonts != NULL) {
        fonts = m_fonts->GetData();
    }
    DrawScene(GetData(), textures, fonts, m_palette->GetData());
    GetPlatform()->End();

    Notify(&CSceneObserver::OnAfterDraw, this);
    for (CallbackList::iterator callback = m_afterDrawCallbacks.begin();
         callback != m_afterDrawCallbacks.end();) {
        if (!(*callback)->Invoke(this)) {
            callback = m_afterDrawCallbacks.erase(callback);
        } else {
            ++callback;
        }
    }
}

void CScene::ResetFrames() {
    SetMotionStart(GetData()->startFrame);
    SetMotionEnd(GetData()->endFrame);
    SetFrame(m_startFrame);
}

void CScene::SetFrame(f32 frame) {
    m_lastFrame = frame;
    m_frame = frame;
}

f32 CScene::GetLastFrame() const {
    return m_lastFrame;
}

void CScene::SetMotionStart(f32 frame) {
    m_startFrame = frame;
}

f32 CScene::GetMotionStart() const {
    return m_startFrame;
}

void CScene::SetMotionEnd(f32 frame) {
    m_endFrame = frame;
}

f32 CScene::GetMotionEnd() const {
    return m_endFrame;
}

RCPtr<CNode> CScene::GetNode(const char *name) {
    UnkNodeEntry_80366640 element = FindNodeEntry(name);

    if (element.name != NULL) {
        return GetNode(&element);
    }
    return RCPtr<CNode>(NULL);
}

UnkNodeEntry_80366640 CScene::FindNodeEntry(const char *name) {
    const UnkNodeEntry_80366640 *node = FindNode(name, GetData());

    if (node != NULL) {
        return *node;
    }
    /* The original only clears the name; failed lookups leave both indices unspecified. */
    UnkNodeEntry_80366640 result;
    result.name = NULL;
    return result;
}

RCPtr<CNode> CScene::GetNode(const UnkNodeEntry_80366640 *elementRef) {
    if (elementRef != NULL) {
        SceneNodeKey key(elementRef->layer, elementRef->element);
        NodeMap::iterator found = m_nodes.find(key);

        if (found != m_nodes.end()) {
            return found->second;
        }
        Node *element = GetData()->layers[elementRef->layer].elements[elementRef->element];
        RCPtr<CNode> node(CSD_NEW(974) CNode(element, m_ref, m_palette, *elementRef, this, m_fonts),
                          RCPtr<CNode>::DeleteRelease());
        m_nodes.insert(std::pair<SceneNodeKey, RCPtr<CNode> >(key, node));
        return node;
    }
    return RCPtr<CNode>(NULL);
}

void CScene::SetParent(const RCPtr<CNode> &node) {
    m_parent = node;
    if (m_parent != NULL && HasRootMatrix()) {
        m_parent->AllocExtraMatrices();
    }
    if (m_rootPattern != NULL) {
        delete m_rootPattern;
        m_rootPattern = NULL;
    }
}

int CScene::HasRootMatrix() const {
    const MotionPalette *palette = m_palette->GetData();
    const Scene *scene = GetData();

    for (int i = 0; i < palette->layerCount; i++) {
        if (HasRootMatrix(palette->layers[i], scene->layers[i])) {
            return 1;
        }
    }
    return 0;
}

void CScene::SetRootPattern(const CMotionPattern *pattern) {
    if (m_rootPattern != NULL) {
        delete m_rootPattern;
        m_rootPattern = NULL;
    }
    m_parent.Reset(NULL);
    if (pattern != NULL) {
        m_rootPattern = CSD_NEW(1102) CMotionPattern(*pattern);
    }
}

CMotionPattern *CScene::GetRootPattern() {
    if (m_rootPattern != NULL) {
        return m_rootPattern;
    }

    CMotionPattern *pattern = CSD_NEW(1124) CMotionPattern(GetAspect());
    SetRootPattern(pattern);
    delete pattern;
    return m_rootPattern;
}

f32 CScene::GetAspect() const {
    if (GetData()->version >= 1) {
        return GetData()->aspect;
    }
    return 1.3333f;
}

void CScene::SetHidden(s32 hidden) {
    GetRootPattern()->SetEntryHidden(hidden);
}

void CScene::SetTranslation(const Vector2 &translation) {
    SetTranslation(translation.x, translation.y);
}

void CScene::SetTranslation(f32 x, f32 y) {
    FromScreenA(&x, &y);
    GetRootPattern()->SetEntryTranslation(x, y);
}

void CMotionPattern::SetEntryTranslation(f32 x, f32 y) {
    GetData()->channels.named.translate.x = x;
    GetData()->channels.named.translate.y = y;
    GetData()->flags &= ~(1 << CHANNEL_TRANSLATE_X);
    GetData()->flags &= ~(1 << CHANNEL_TRANSLATE_Y);
    GetData()->flags &= ~ENTRY_ALL_CHANNELS_SET;
}

void CMotionPattern::SetEntryScale(f32 x, f32 y) {
    GetData()->channels.named.scale.x = x;
    GetData()->channels.named.scale.y = y;
    GetData()->flags &= ~(1 << CHANNEL_SCALE_X);
    GetData()->flags &= ~(1 << CHANNEL_SCALE_Y);
    GetData()->flags &= ~ENTRY_ALL_CHANNELS_SET;
}

void CScene::SetScale(f32 x, f32 y) {
    GetRootPattern()->SetEntryScale(x, y);
}

void CScene::Pause() {
    m_paused = 1;
}

void CScene::Resume() {
    m_paused = 0;
}

void CScene::SetEndRepeatType(MotionRepeatType type) {
    m_motionRepeat.SetEndRepeatType(type);
}

MotionRepeatType CScene::GetEndRepeatType() const {
    return m_motionRepeat.GetEndRepeatType();
}

void CScene::SetStartRepeatType(MotionRepeatType type) {
    m_motionRepeat.SetStartRepeatType(type);
}

/* Matching workaround: stand-in for a stripped function (see the file comment). No remaining
 * function of this file inserts into a list. An insertion puts the message "Memory allocation
 * failure" (.rodata 0x805130CC) before "tree::insert length error" (0x805130E8), as in the
 * original; without one the two are exchanged. The PS2 release (SLUS-21261) has the insertion into
 * a list of pointers from this file (0x178470), although only other files use it, and the lists of
 * pointers here are those of observers and subjects. As the counterpart of RemoveObserver the
 * function would tell the observer, too, but nothing shows how. Revisit if the real body is
 * found. */
void CScene::AddObserver(CSceneObserver *observer) {
    m_observers.push_back(observer);
}

/* Matching workaround: stand-in for a stripped function (see the file comment). No remaining
 * function of this file uses the copies of RemoveObserver and of the observer list's remove
 * (0x80365958, 0x803659AC). Revisit if the real body is found. */
static void CScene_StrippedRemoveObserver(CScene *scene, CSceneObserver *observer) {
    scene->RemoveObserver(observer);
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The copies that
 * an insertion into the node map uses (0x80365824-0x80365958: the constructors and destructors of
 * the pairs and the key's copy constructor) stand here and not behind the GetNode that inserts a
 * node (0x80366468). The PS2 release has the key's copy constructor here, too (0x175610), and that
 * of RCPtr<CNode> (0x175470). Revisit if the real body is found. */
static void CScene_StrippedAddNode(CScene *scene, const SceneNodeKey &key,
                                   const RCPtr<CNode> &node) {
    scene->m_nodes.insert(std::pair<SceneNodeKey, RCPtr<CNode> >(key, node));
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The copies used
 * by a lookup in the node map that may return an empty reference (0x803655F8-0x80365824) stand
 * here, in the PS2 release that of RCPtr<CNode>'s Assign (0x175290), too, and that of the map's
 * __size (0x803682A8) stands where an erase from the map puts it. Revisit if the real body is
 * found. */
static RCPtr<CNode> CScene_StrippedRemoveNode(CScene *scene, s32 layer, s32 element) {
    CScene::NodeMap::iterator entry;

    entry = scene->m_nodes.find(SceneNodeKey(layer, element));
    if (entry != scene->m_nodes.end()) {
        RCPtr<CNode> node = entry->second;

        scene->m_nodes.erase(entry);
        return node;
    }
    return RCPtr<CNode>(NULL);
}

/* Matching workaround: stand-in for a stripped function (see the file comment). No remaining
 * function of this file uses the copies of the node's GetSubject in SubjectBase and of the remove
 * of a list of nodes (0x803655F0, 0x803655D0). Revisit if the real body is found. */
static void CScene_StrippedRemoveNodeObserver(CNode *node, CNodeObserver *observer) {
    node->RemoveObserver(observer);
}

/* Matching workaround: stand-in for a stripped function (see the file comment and
 * SubjectBase::RemoveObservers). The copy of Notify and those around it (0x8036542C-0x803655D0)
 * stand here and not behind Draw, the first remaining function that calls Notify. In the E3 2005
 * prototype the order of the copies (0x802978EC-0x80297954) fits two functions that called
 * RemoveObservers. Revisit if the real body is found. */
static void CScene_StrippedRemoveObservers(CScene *scene) {
    scene->RemoveObservers();
}

f32 CScene::GetDrawOrder() const {
    return m_drawOrder;
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The constructors
 * of CScene's bases and members (among 0x80364A04-0x80365424) are used by no remaining function of
 * this file. The default constructor did not use them either: the game has its copy from
 * csdmProject.cpp (0x8036C018), and the linker would have kept one from this file, which comes
 * first. The parameters are those of Attach, which starts with the initialization that a scene
 * from the default constructor has already had. Revisit if the real body is found. */
CScene::CScene(Scene *scene, const RCPtr<unsigned char> &ref, const char *name, CProject *project,
               const CFontCollection *fonts)
    : m_objects(NULL) {
    Attach(scene, ref, name, project, fonts);
}

void SetDefaultStep(f32 step) {
    s_defaultStep = step;
}

void CScene::Attach(Scene *scene, const RCPtr<unsigned char> &ref, const char *name,
                    CProject *project, const CFontCollection *fonts) {
    Initialize();
    CResourceBase<Scene>::Attach(scene, ref);
    m_name = name;
    if (fonts != NULL) {
        m_fonts = ::new (&m_objects->fonts) CFontCollection(*fonts);
    }
    CreatePalette();
    ResetFrames();
    m_drawOrder = scene->drawOrder + 1.0f;
    m_project = project;
}

void CScene::SetFonts(const CFontCollection *fonts) {
    if (m_fonts != NULL) {
        m_fonts->~CFontCollection();
        m_fonts = NULL;
    }

    for (NodeMap::iterator node = m_nodes.begin(); node != m_nodes.end(); ++node) {
        node->second->SetFonts(fonts);
    }

    if (fonts != NULL) {
        m_fonts = ::new (&m_objects->fonts) CFontCollection(*fonts);
        BuildPalette(m_palette->GetData(), GetData(), m_fonts->GetData());
    }
}

void CScene::RebuildPalette() {
    m_palette->Rebuild(*this, *m_fonts);
}

f32 CScene::GetMotionStart(int index) const {
    if (GetData()->version >= 2) {
        return GetData()->frameRanges[index].start;
    }
    return GetMotionStart();
}

f32 CScene::GetMotionStart(const char *name) {
    int index = FindMotion(name);

    if (index >= 0) {
        return GetMotionStart(index);
    }
    return GetMotionStart();
}

f32 CScene::GetMotionEnd(int index) const {
    if (GetData()->version >= 2) {
        return GetData()->frameRanges[index].end;
    }
    return GetMotionEnd();
}

f32 CScene::GetMotionEnd(const char *name) {
    int index = FindMotion(name);

    if (index >= 0) {
        return GetMotionEnd(index);
    }
    return GetMotionEnd();
}

/* Matching workaround: a getter that nothing in the game calls (see the file comment). GC/2.7 puts
 * the vtables of the classes a file uses in the reverse order of their first use. CFontCollection's
 * (0x8055FE68) is first used by SetFonts, and behind it are 0x1C bytes for the two of
 * RCPtr<CNode>'s holder (zero in the game, because the linker keeps another file's), so a function
 * defined after SetFonts used RCPtr<CNode>. That it returned the scene's only member of that type
 * is inferred. Revisit if the real body is found. */
RCPtr<CNode> CScene::GetParent() const {
    return m_parent;
}

} // namespace CSD
} // namespace Chao
