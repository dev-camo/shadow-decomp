#ifndef GAME_CSD_CSDM_H
#define GAME_CSD_CSDM_H

#include <dolphin/types.h>
#include <list>
#include "Game/CSD/MotionPalette.h"
#include "Game/CSD/csdBase.h"
#include "Game/CSD/csdRCObject.h"
#include "Game/CSD/csdmResourceBase.h"
#include "Game/CSD/csdmObserverBase.h"
#include "Game/CSD/csdmSubjectBase.h"
#include "layout_check.h"
/* After the base classes: GC/2.7 emits the members of class templates that call other inline
 * functions in the order in which the templates are declared, and the original csdmNode.cpp has
 * CObserverBase's before the tree's. */
#include <map>

/* The classes of the csdm* files, the library's object layer over the records of MotionPalette.h.
 * The original headers' names are unknown except csdmProject.h; this header stands in for them.
 *
 * This game's RTTI names CBase, CProject, CResourceBase<Project> and RCPtr, and CNode, CScene,
 * CSceneList and CTexList as what an RCPtr counts. The names SubjectBase, CObserverBase,
 * CSceneObserver, CNodeObserver, CSceneMotionRepeat, CMotionPattern, CMotionPalette and
 * CFontCollection, and those of the data types Scene, Node and MotionPattern, are the ones the
 * library has in later games (see docs/PROVENANCE.md), where a scene, a node and a project
 * have the same bases. The members and their layout come from this game's code, and their names
 * are inferred. Members without a supported meaning keep their offset. */
namespace Chao {
namespace CSD {

class CMotionPattern;
class CMotionPalette;
class CFontCollection;
class CScene;
class CNode;
class CNodeObserver;
class CNodeCallback;
struct NodeObjects;

/* What two handles of CNode and one of CScene hold (placeholder name). Its contents are not known:
 * the library only frees it, with the global operator delete and without a destructor. */
struct UnkNodePayload_80364C40 {};

/* The node an element belongs to (class name from its reference holder's RTTI): it holds the
 * element's file data and the CMotionPattern of its entry, and forwards the accessors to it. The
 * conversions between the node's coordinates and the entry's are those of the screen (Screen.h).
 * Only the members that are known have names. */
class CNode : public CResourceBase<Node>, public SubjectBase<CNodeObserver, CNode>, public CBase {
  public:
    typedef std::list<RCPtr<CNodeCallback> > CallbackList;
    /* The key type is inferred from the switch over the channels in CopyLinkedChannel. */
    typedef std::map<EntryChannel, RCPtr<CNode> > ChannelMap;

    /* Argument types are inferred from the scene's native node construction. */
    CNode(Node *element, const RCPtr<unsigned char> &ref, CMotionPalette *palette,
          const UnkNodeEntry_80366640 &elementRef, CScene *scene, const CFontCollection *fonts);
    virtual ~CNode();
    virtual CNode *GetSubject() {
        return this;
    }

    /* Gives each channel that m_channels links to another node the value it has there; the second
     * function does it for one of them (names and signatures inferred). The scene calls the first
     * before it updates the palette. */
    void CopyLinkedChannels();
    void CopyLinkedChannel(ChannelMap::iterator &node);

    /* Tells the observers and the callbacks that the scene has been updated, and drops the
     * callbacks that return false (name inferred). The scene calls it at the end of its update when
     * the node has observers, also while it is paused and its frame stays. */
    void NotifyUpdate();

    /* The accessors forward to the entry's CMotionPattern (names inferred). The translation is
     * in screen units. */
    void SetHidden(s32 hidden);
    void ClearHidden();
    s32 GetHidden() const;
    void SetTranslation(f32 x, f32 y);
    void SetTranslation(const Vector2 &translation);
    Vector2 GetTranslation() const;
    void SetTranslateX(f32 value);
    void SetTranslateY(f32 value);
    f32 GetTranslateX() const;
    f32 GetTranslateY() const;
    void SetRotation(f32 rotation);
    f32 GetRotation() const;
    void SetScaleX(f32 scaleX);
    void SetScaleY(f32 scaleY);
    f32 GetScaleX() const;
    f32 GetScaleY() const;
    void SetPattern(int pattern);
    void SetPattern(int pattern, int nextPattern, f32 blend);
    void GetPattern(int *pattern, int *nextPattern, f32 *blend) const;
    void SetTint(const u32 &tint);
    void ClearTint();
    u32 GetTint() const;
    void SetColor(int corner, const u32 &color);
    void ClearColor(int corner);
    u32 GetColor(int corner) const;
    void SetValue(int index, s32 value);
    s32 GetValue(int index) const;

    /* The element's own value of a channel (or the channel's default when the element does not
     * store one), which the accessors of CMotionPattern return when neither an override nor a
     * computed value exists (name inferred). */
    ChannelValue GetInitialValue(int channel) const;

    /* Sets the element's enabled value: an element where it is zero is neither updated nor drawn
     * (name inferred). */
    void SetEnabled(u32 enabled);

    /* Replaces the node's copy of a project's fonts, or removes it for null (name inferred). */
    void SetFonts(const CFontCollection *fonts);

    /* Rebuilds the scene's palette while the element's scale flags are cleared, so that this node
     * and its ancestors get extra matrices (sub0 and sub1: MarkMatrixUsers marks them for the size
     * of the pool, BuildEntries takes them from it), then restores the flags, clears
     * ENTRY_TRANSFORM_SET and ENTRY_ALL_CHANNELS_SET, and marks the entry dirty (name inferred;
     * confirmed member function in the North American Xbox release at 0x2BE240). */
    void AllocExtraMatrices();

    /* Forgets the scene the node belongs to (name inferred): CScene's destructor calls it for every
     * node. The North American Xbox release has this one and the two below out of line. */
    void ClearScene() {
        m_scene = NULL;
    }

    /* The scene the node belongs to, or null (name inferred). */
    CScene *GetScene() const {
        return m_scene;
    }

    /* The pattern of the node's entry (name inferred). */
    CMotionPattern *GetMotionPattern() const {
        return m_pattern;
    }

    /* The entry's translation as it is stored, without the conversion to screen units (names
     * inferred). They are not inline: the game has no copy, because the compiler expanded them, but
     * the North American Xbox release has all four, GetEntryTranslation (0x2BD8D0) behind
     * SetTranslation and not behind GetTranslation, its first caller, where the copy of an inline
     * function would be. */
    Vector2 GetEntryTranslation() const;
    void SetEntryTranslation(f32 x, f32 y);
    void SetEntryTranslateX(f32 x);
    void SetEntryTranslateY(f32 y);

    /* 0x1C */ CallbackList m_callbacks;
    /* 0x28 */ CMotionPattern *m_pattern;
    /* 0x2C */ CFontCollection *m_fonts;
    /* 0x30 */ const char *m_name; /* that of its entry in the scene's node table */
    /* 0x34 */ CScene *m_scene;
    /* These handles share their native constructor and destructor with CScene+0xC4. */
    /* 0x38 */ RCPtr<UnkNodePayload_80364C40> field_0x38;
    /* 0x3C */ RCPtr<UnkNodePayload_80364C40> field_0x3C;
    /* 0x40 */ ChannelMap m_channels;
    /* 0x50 */ NodeObjects *m_objects;
};
CHECK_OFFSETOF(Chao::CSD::CNode, m_data, 0x8);
CHECK_OFFSETOF(Chao::CSD::CNode, m_pattern, 0x28);
CHECK_OFFSETOF(Chao::CSD::CNode, m_fonts, 0x2C);
CHECK_OFFSETOF(Chao::CSD::CNode, m_scene, 0x34);
CHECK_OFFSETOF(Chao::CSD::CNode, m_objects, 0x50);
CHECK_SIZEOF(Chao::CSD::CNode, 0x54);
CHECK_OFFSETOF(Chao::CSD::CNode, m_callbacks, 0x1C);
CHECK_OFFSETOF(Chao::CSD::CNode, field_0x38, 0x38);
CHECK_OFFSETOF(Chao::CSD::CNode, field_0x3C, 0x3C);
CHECK_OFFSETOF(Chao::CSD::CNode, m_channels, 0x40);
CHECK_SIZEOF(Chao::CSD::CNode::CallbackList, 0xC);
CHECK_SIZEOF(Chao::CSD::CNode::ChannelMap, 0x10);
CHECK_SIZEOF(Chao::CSD::RCPtr<Chao::CSD::UnkNodePayload_80364C40>, 0x4);

/* The palette of a scene's runtime entries, built from the scene's file data. As for
 * CMotionPattern, the CBase base is inferred from the deleting destructor (USA (GUPE8P)
 * 0x8036706C), which frees through FreeObject where its CResourceBase's uses the global operator
 * delete.
 * Declared before CMotionPattern: the original csdmScene.cpp has the copy of
 * CResourceBase<MotionPalette>::Copy (0x80367ADC) behind that of
 * CResourceBase<MotionPattern>::Copy (0x80367A9C), and GC/2.7 exchanges the two when the classes
 * are declared the other way round. */
class CMotionPalette : public CResourceBase<MotionPalette>, public CBase {
  public:
    CMotionPalette(const Scene *scene, const FontCollection *fonts);
    virtual ~CMotionPalette() {}

    /* Builds the entries again for another scene and fonts, reusing the palette's block (name
     * inferred). */
    void Rebuild(const CResourceBase<Scene> &scene, const CResourceBase<FontCollection> &fonts);

    /* Constructs the entry of an element as a CMotionPattern in memory and returns it (name
     * inferred). */
    CMotionPattern *GetPattern(void *memory, const UnkNodeEntry_80366640 &element);
};
CHECK_SIZEOF(Chao::CSD::CMotionPalette, 0xC);

/* Returns a vector with components x and y (name inferred). CMotionPattern::GetTranslation
 * and CMotionPattern::GetScale use it to assemble their results. */
Vector2 MakeVector2(f32 x, f32 y);

/* The entry of an element with the accessors that override its animated values. An override
 * replaces the channel's computed value until it is cleared: the entry's overrides block holds the
 * values and its mask says which exist.
 * The CBase base is inferred: the game's deleting destructor of CMotionPattern (0x80365C6C in
 * the USA release) frees the object through the current allocator's FreeObject, while that of
 * its CResourceBase uses the global operator delete. */
class CMotionPattern : public CResourceBase<MotionPattern>, public CBase {
  public:
    /* A new entry, reset to the state of a newly created element (aspect is the scene's). */
    CMotionPattern(f32 aspect);
    /* Wraps the entry of an element of a palette; ref counts the palette's block. */
    CMotionPattern(MotionPattern *entry, const RCPtr<unsigned char> &ref) {
        Attach(entry, ref);
    }
    CMotionPattern(const CMotionPattern &other) {
        Copy(other);
    }
    virtual ~CMotionPattern() {}
    virtual void Copy(const CResourceBase<MotionPattern> &other);

    /* Sets the node whose element supplies the values that are neither overridden nor computed
     * (name inferred). */
    void SetNode(CNode *node) {
        m_node = node;
    }

    /* Sets the aspect ratio of the scene (name inferred). */
    void SetAspect(f32 aspect) {
        m_aspect = aspect;
    }

    /* Stores the entry's own values for the hidden flag, the translation and the scale (names
     * inferred): unlike the setters below, they do not override the channel but replace the
     * entry's current value, and mark the entry's channels as needing an update. */
    void SetEntryHidden(s32 hidden) {
        GetData()->channels.named.hidden = hidden;
        GetData()->flags &= ~(1 << CHANNEL_HIDDEN);
        GetData()->flags &= ~ENTRY_ALL_CHANNELS_SET;
    }
    void SetEntryTranslation(f32 x, f32 y);
    void SetEntryScale(f32 x, f32 y);

    /* Brings an entry without quads up to date: its hidden flag, tint and matrix, for the
     * screen as it is now (name inferred). */
    void UpdateTransform();

    /* The accessors (names inferred). A getter returns the override, the entry's computed value
     * or the element's default, in that order. */
    void SetHidden(s32 hidden);
    void ClearHidden();
    s32 GetHidden() const;
    void SetTranslation(f32 x, f32 y);
    void SetTranslateX(f32 x);
    void SetTranslateY(f32 y);
    Vector2 GetTranslation() const;
    void SetRotation(f32 rotation);
    f32 GetRotation() const;
    void SetScaleX(f32 scaleX);
    void SetScaleY(f32 scaleY);
    Vector2 GetScale() const;
    void SetPattern(f32 pattern);
    f32 GetPattern() const;
    void SetTint(const u32 &tint);
    void ClearTint();
    u32 GetTint() const;
    void SetColor(int corner, const u32 &color);
    void ClearColor(int corner);
    u32 GetColor(int corner) const;
    void SetValue(int index, s32 value);
    s32 GetValue(int index) const;

    /* 0x0C */ CNode *m_node;
    /* 0x10 */ f32 m_aspect;
    /* 0x14 */ RCPtr<MatrixValue> m_pool;
};
CHECK_SIZEOF(Chao::CSD::CMotionPattern, 0x18);

} // namespace CSD
} // namespace Chao

#endif
