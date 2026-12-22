/* csdmScene.cpp (original name from the library's allocation calls): the scene. With deferred
 * inlining the compiler generates the last definition first, so the definitions are in reverse
 * address order. A scene does not own its observers; its destructor only ends the connections. */
/* Matching workaround: <cmath> is included as in csdAccess.cpp. CScene::fn_80367500 addresses each
 * of its .rodata constants separately. */
#include <cmath>
#include <new>
#include "Game/CSD/Animation.h"
#include "Game/CSD/CPlatform.h"
#include "Game/CSD/Draw.h"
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
    field_0x84 = scene.field_0x84;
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

void CScene::fn_80367500() {
    m_motion = NULL;
    m_fonts = NULL;
    m_motionIndex = -1;
    m_lastFrame = 0.0f;
    m_frame = 0.0f;
    m_speed = 1.0f;
    m_palette = NULL;
    field_0x84.Reset(NULL);
    m_rootPattern = NULL;
    m_paused = 0;
    field_0xC0 = NULL;
    field_0xAC = 0.0f;
    m_project = NULL;
    if (m_objects == NULL) {
        m_objects = static_cast<SceneObjects *>(Alloc(sizeof(SceneObjects), __FILE__, __LINE__));
    }
}

const char *CScene::fn_803674F8() const {
    return field_0xC0;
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

void CScene::fn_80366F9C() {
    fn_803669B8(s_defaultStep);
}

void CScene::fn_803669B8(f32 step) {
    if (GetData() == NULL) {
        return;
    }

    Notify(&CSceneObserver::fn_8036F96C, this);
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
    if (field_0x84.Get() != NULL) {
        parent = field_0x84->GetMotionPattern()->GetData();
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
        node->second->fn_8036A728();
    }
    UpdatePalette(m_palette->GetData(), GetData(), motion, fonts, m_frame, parent);

    Notify(&CSceneObserver::fn_8036F970, this);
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
        m_frame += step * (m_speed * GetData()->field_0x8);
        if (m_frame > m_endFrame) {
            m_frame = m_endFrame;
        } else if (m_frame < m_startFrame) {
            m_frame = m_startFrame;
        }
    }

    for (node = m_nodes.begin(); node != m_nodes.end(); ++node) {
        if (node->second->GetObserverCount() > 0) {
            node->second->fn_8036A954();
        }
    }
}

void CScene::fn_803667A4(const RCPtr<CTexList> &textures) {
    if (GetData() == NULL) {
        return;
    }

    Notify(&CSceneObserver::fn_8036F974, this);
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

    Notify(&CSceneObserver::fn_8036F978, this);
    for (CallbackList::iterator callback = m_afterDrawCallbacks.begin();
         callback != m_afterDrawCallbacks.end();) {
        if (!(*callback)->Invoke(this)) {
            callback = m_afterDrawCallbacks.erase(callback);
        } else {
            ++callback;
        }
    }
}

void CScene::fn_8036674C() {
    SetMotionStart(GetData()->field_0xC);
    SetMotionEnd(GetData()->field_0x10);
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

RCPtr<CNode> CScene::fn_803666B4(const char *name) {
    UnkNodeEntry_80366640 element = fn_80366640(name);

    if (element.name != NULL) {
        return fn_80366468(&element);
    }
    return RCPtr<CNode>(NULL);
}

UnkNodeEntry_80366640 CScene::fn_80366640(const char *name) {
    const UnkNodeEntry_80366640 *node = FindNode(name, GetData());

    if (node != NULL) {
        return *node;
    }
    /* The original only clears the name; failed lookups leave both indices unspecified. */
    UnkNodeEntry_80366640 result;
    result.name = NULL;
    return result;
}

RCPtr<CNode> CScene::fn_80366468(const UnkNodeEntry_80366640 *elementRef) {
    if (elementRef != NULL) {
        SceneNodeKey key(elementRef->layer, elementRef->element);
        NodeMap::iterator found = m_nodes.find(key);

        if (found != m_nodes.end()) {
            return found->second;
        }
        Node *element = GetData()->layers[elementRef->layer].elements[elementRef->element];
        RCPtr<CNode> node(CSD_NEW CNode(element, m_ref, m_palette, *elementRef, this, m_fonts),
                          RCPtr<CNode>::DeleteRelease());
        m_nodes.insert(std::pair<SceneNodeKey, RCPtr<CNode> >(key, node));
        return node;
    }
    return RCPtr<CNode>(NULL);
}

void CScene::fn_803663C0(const RCPtr<CNode> &node) {
    field_0x84 = node;
    if (field_0x84.Get() != NULL && fn_8036635C()) {
        field_0x84->fn_8036A20C();
    }
    if (m_rootPattern != NULL) {
        delete m_rootPattern;
        m_rootPattern = NULL;
    }
}

int CScene::fn_8036635C() const {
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
    field_0x84.Reset(NULL);
    if (pattern != NULL) {
        m_rootPattern = CSD_NEW CMotionPattern(*pattern);
    }
}

CMotionPattern *CScene::GetRootPattern() {
    if (m_rootPattern != NULL) {
        return m_rootPattern;
    }

    CMotionPattern *pattern = CSD_NEW CMotionPattern(GetAspect());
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

f32 CScene::fn_80365424() const {
    return field_0xAC;
}

void fn_803649F8(f32 step) {
    s_defaultStep = step;
}

void CScene::fn_803648DC(Scene *scene, const RCPtr<unsigned char> &ref, const char *key,
                         CProject *project, const CFontCollection *fonts) {
    fn_80367500();
    Attach(scene, ref);
    field_0xC0 = key;
    if (fonts != NULL) {
        m_fonts = ::new (&m_objects->fonts) CFontCollection(*fonts);
    }
    CreatePalette();
    fn_8036674C();
    field_0xAC = scene->field_0x4 + 1.0f;
    m_project = project;
}

void CScene::fn_80364538(const CFontCollection *fonts) {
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

} // namespace CSD
} // namespace Chao
