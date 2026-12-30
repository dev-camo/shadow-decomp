/* csdmNode.cpp (original name from the library's allocation calls): the node of a scene element
 * (csdm.h). Names without native evidence are inferred. Definitions are in reverse address order
 * (deferred inlining emits the last definition first). The allocation passes the original's line
 * number (see csdBase.h). */
#include <new>
#include "Game/CSD/csdmNode.h"
#include "Game/CSD/csdAnimation.h"
#include "Game/CSD/Screen.h"
#include "Game/CSD/csdAccess.h"

namespace Chao {
namespace CSD {

CNode::CNode(Node *element, const RCPtr<unsigned char> &ref, CMotionPalette *palette,
             const NodeEntry &elementRef, CScene *scene, const CFontCollection *fonts)
    : m_fonts(NULL) {
    Attach(element, ref);
    m_objects = static_cast<NodeObjects *>(Alloc(sizeof(NodeObjects), __FILE__, 51));
    m_pattern = palette->GetPattern(&m_objects->pattern, elementRef);
    m_pattern->SetAspect(scene->GetAspect());
    m_pattern->SetNode(this);
    m_name = elementRef.name;
    m_scene = scene;
    if (fonts != NULL) {
        m_fonts = ::new (&m_objects->fonts) CFontCollection(*fonts);
    }
}

CNode::~CNode() {
    Notify(&CNodeObserver::OnSubjectDestroyed, GetSubject());
    m_observers.clear();
    if (m_pattern != NULL) {
        m_pattern->~CMotionPattern();
        m_pattern = NULL;
    }
    if (m_fonts != NULL) {
        m_fonts->~CFontCollection();
        m_fonts = NULL;
    }
    Free(m_objects);
}

void CNode::SetEnabled(u32 enabled) {
    GetData()->enabled = enabled;
}

Vector2 CNode::GetTranslation() const {
    Vector2 translation = GetEntryTranslation();

    ToScreenA(&translation.x, &translation.y);
    return translation;
}

void CNode::SetTranslation(const Vector2 &translation) {
    SetTranslation(translation.x, translation.y);
}

void CNode::SetTranslation(f32 x, f32 y) {
    FromScreenA(&x, &y);
    SetEntryTranslation(x, y);
}

Vector2 CNode::GetEntryTranslation() const {
    return m_pattern->GetTranslation();
}

void CNode::SetEntryTranslation(f32 x, f32 y) {
    m_pattern->SetTranslation(x, y);
}

ChannelValue CNode::GetInitialValue(int channel) const {
    const Node *element = GetData();

    if (element->channelMask == GetFullChannelMask()) {
        return element->channelValues[channel];
    }
    return GetChannelValue(channel, element->channelMask, element->channelValues);
}

s32 CNode::GetHidden() const {
    return m_pattern->GetHidden();
}

void CNode::SetHidden(s32 hidden) {
    m_pattern->SetHidden(hidden);
}

f32 CNode::GetRotation() const {
    return m_pattern->GetRotation();
}

void CNode::SetRotation(f32 rotation) {
    m_pattern->SetRotation(rotation);
}

/* A pattern index without blending: the packed value (csdAnimation.h) has the index as both its
 * first and its second pattern. */
void CNode::SetPattern(int pattern) {
    SetPattern(pattern, pattern, 0.0f);
}

void CNode::GetPattern(int *pattern, int *nextPattern, f32 *blend) const {
    f32 packed = m_pattern->GetPattern();

    UnpackPatternBlend(pattern, nextPattern, blend, packed);
}

void CNode::SetPattern(int pattern, int nextPattern, f32 blend) {
    f32 packed = PackPatternBlend(pattern, nextPattern, blend);

    m_pattern->SetPattern(packed);
}

u32 CNode::GetTint() const {
    return m_pattern->GetTint();
}

void CNode::SetTint(const u32 &tint) {
    m_pattern->SetTint(tint);
}

void CNode::ClearTint() {
    m_pattern->ClearTint();
}

u32 CNode::GetColor(int corner) const {
    return m_pattern->GetColor(corner);
}

void CNode::SetColor(int corner, const u32 &color) {
    m_pattern->SetColor(corner, color);
}

void CNode::ClearColor(int corner) {
    m_pattern->ClearColor(corner);
}

s32 CNode::GetValue(int index) const {
    return m_pattern->GetValue(index);
}

void CNode::SetValue(int index, s32 value) {
    m_pattern->SetValue(index, value);
}

void CNode::NotifyUpdate() {
    Notify(&CNodeObserver::OnUpdate, this);
    for (CallbackList::iterator callback = m_callbacks.begin(); callback != m_callbacks.end();) {
        if (!(*callback)->Invoke(this)) {
            callback = m_callbacks.erase(callback);
        } else {
            ++callback;
        }
    }
}

void CNode::SetFonts(const CFontCollection *fonts) {
    if (m_fonts != NULL) {
        m_fonts->~CFontCollection();
        m_fonts = NULL;
    }
    if (fonts != NULL) {
        m_fonts = ::new (&m_objects->fonts) CFontCollection(*fonts);
    }
}

void CNode::ClearHidden() {
    m_pattern->ClearHidden();
}

/* Matching workaround: stand-in for a function the linker stripped from the game (inferred; the
 * body, name and signature are not the original's). No remaining function adds a channel to the
 * map that CopyLinkedChannels goes through. GC/2.7 places its copy of an inline function behind the
 * first function that uses it, and the copy of the destructor of the map's pair (USA (GUPE8P)
 * 0x8036A86C) stands between CopyLinkedChannels and ClearHidden, so a function defined here used
 * it. The E3 2005 prototype (G9SJ8P) and the PS2 release (SLUS-21261) have it there, too
 * (0x8029FA10 and 0x1692D0). Revisit if the real body is found. */
static void CNode_StrippedLinkChannel(CNode *node, EntryChannel channel,
                                      const RCPtr<CNode> &source) {
    node->m_channels.insert(std::pair<EntryChannel, RCPtr<CNode> >(channel, source));
}

void CNode::CopyLinkedChannels() {
    for (ChannelMap::iterator node = m_channels.begin(); node != m_channels.end(); ++node) {
        CopyLinkedChannel(node);
    }
}

void CNode::CopyLinkedChannel(ChannelMap::iterator &node) {
    switch (node->first) {
    case CHANNEL_HIDDEN:
        SetHidden(node->second->GetHidden());
        break;
    case CHANNEL_TRANSLATE_X:
        SetTranslateX(node->second->GetTranslateX());
        break;
    case CHANNEL_TRANSLATE_Y:
        SetTranslateY(node->second->GetTranslateY());
        break;
    case CHANNEL_ROTATION:
        SetRotation(node->second->GetRotation());
        break;
    case CHANNEL_SCALE_X:
        SetScaleX(node->second->GetScaleX());
        break;
    case CHANNEL_SCALE_Y:
        SetScaleY(node->second->GetScaleY());
        break;
    case CHANNEL_PATTERN: {
        int first;
        int second;
        f32 blend;

        node->second->GetPattern(&first, &second, &blend);
        SetPattern(first, second, blend);
        break;
    }
    case CHANNEL_TINT:
        SetTint(node->second->GetTint());
        break;
    case CHANNEL_COLOR_0:
        SetColor(0, node->second->GetColor(0));
        break;
    case CHANNEL_COLOR_0 + 1:
        SetColor(1, node->second->GetColor(1));
        break;
    case CHANNEL_COLOR_0 + 2:
        SetColor(2, node->second->GetColor(2));
        break;
    case CHANNEL_COLOR_0 + 3:
        SetColor(3, node->second->GetColor(3));
        break;
    case CHANNEL_FIELD_0x30:
        SetValue(0, node->second->GetValue(0));
        break;
    case CHANNEL_FIELD_0x30 + 1:
        SetValue(1, node->second->GetValue(1));
        break;
    case CHANNEL_FIELD_0x30 + 2:
        SetValue(2, node->second->GetValue(2));
        break;
    }
}

f32 CNode::GetTranslateX() const {
    Vector2 translation = GetEntryTranslation();

    ToScreenA(&translation.x, &translation.y);
    return translation.x;
}

/* The single-axis setters convert a coordinate pair (FromScreenA) whose other coordinate is
 * zero. */
void CNode::SetTranslateX(f32 value) {
    f32 x = value;
    f32 y = 0.0f;

    FromScreenA(&x, &y);
    SetEntryTranslateX(x);
}

void CNode::SetEntryTranslateX(f32 x) {
    m_pattern->SetTranslateX(x);
}

f32 CNode::GetTranslateY() const {
    Vector2 translation = GetEntryTranslation();

    ToScreenA(&translation.x, &translation.y);
    return translation.y;
}

void CNode::SetTranslateY(f32 value) {
    f32 x = 0.0f;
    f32 y = value;

    FromScreenA(&x, &y);
    SetEntryTranslateY(y);
}

void CNode::SetEntryTranslateY(f32 y) {
    m_pattern->SetTranslateY(y);
}

f32 CNode::GetScaleX() const {
    return m_pattern->GetScale().x;
}

void CNode::SetScaleX(f32 scaleX) {
    m_pattern->SetScaleX(scaleX);
}

f32 CNode::GetScaleY() const {
    return m_pattern->GetScale().y;
}

void CNode::SetScaleY(f32 scaleY) {
    m_pattern->SetScaleY(scaleY);
}

void CNode::AllocExtraMatrices() {
    u32 flags = GetData()->flags;

    GetData()->flags &= ~ELEMENT_SCALE_MASK;
    GetScene()->RebuildPalette();
    GetData()->flags = flags;

    MotionPattern *entry = m_pattern->GetData();

    entry->flags &= ~ENTRY_TRANSFORM_SET;
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

} // namespace CSD
} // namespace Chao
