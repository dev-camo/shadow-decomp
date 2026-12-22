#ifndef GAME_CSD_CSDM_H
#define GAME_CSD_CSDM_H

#include <dolphin/types.h>
#include <list>
#include <map>
#include "Game/CSD/MotionPalette.h"
#include "Game/CSD/csdBase.h"
#include "Game/CSD/csdRCObject.h"
#include "layout_check.h"

/* The classes of the csdm* files, the library's object layer over the records of MotionPalette.h.
 * The original headers' names are unknown except csdmProject.h; this header stands in for them.
 *
 * This game's RTTI names CBase, CProject, CResourceBase<Project> and RCPtr, and CNode, CScene,
 * CSceneList and CTexList as what an RCPtr counts. The names CSceneObserver, CNodeObserver,
 * CSceneMotionRepeat, CMotionPattern, CMotionPalette and CFontCollection, and those of the data
 * types Scene, Node and MotionPattern, are the ones the library has in later games (see
 * Attribution in README.md). Other class names and the member names are inferred. Members without
 * a supported meaning keep their offset.
 *
 * The node, node-listener source and element-data reference are defined in csdmNode.cpp. The other
 * out-of-line virtual functions are in csdmScene.cpp, except CMotionPattern's Copy, which is in
 * csdmMotionPattern.cpp with its vtable. CMotionPattern's destructor is inline; the game's copy
 * is in csdmScene.cpp. */
namespace Chao {
namespace CSD {

/* A resource handle: a counted reference to a block and the block's address (inferred). The
 * handles of the library share this shape; each is its own class with its own virtual
 * destructor and Copy. */
class CMotionPaletteRef {
  public:
    CMotionPaletteRef();
    virtual ~CMotionPaletteRef();
    /* Takes over the other handle's reference and block. */
    virtual void Copy(const CMotionPaletteRef &other);

    /* Drops the reference and the block. */
    void Clear();

    /* 0x04 */ RCPtr<unsigned char> m_ref;
    /* 0x08 */ MotionPalette *m_palette;
};
CHECK_SIZEOF(Chao::CSD::CMotionPaletteRef, 0xC);

/* The handle of a scene's file data (inferred). */
class CSceneDataRef {
  public:
    CSceneDataRef();
    virtual ~CSceneDataRef();
    virtual void Copy(const CSceneDataRef &other);

    /* Drops the reference and the data. */
    void Clear();

    /* Takes the data and the reference that counts its block. */
    void Attach(const Scene *scene, const RCPtr<unsigned char> &ref);

    /* The scene's aspect ratio (name inferred; 1.3333 for data without one). */
    f32 GetAspect() const;

    /* The attached file data; placement on this data-reference base is inferred. */
    const Scene *fn_8036679C() const;

    /* 0x04 */ RCPtr<unsigned char> m_ref;
    /* 0x08 */ const Scene *m_scene;
};
CHECK_SIZEOF(Chao::CSD::CSceneDataRef, 0xC);

/* The handle of a project's fonts (inferred). */
class CFontListRef {
  public:
    CFontListRef();
    virtual ~CFontListRef();
    virtual void Copy(const CFontListRef &other);

    /* Drops the reference and the fonts. */
    void Clear();

    /* Takes the fonts and the reference that counts their block (name inferred). */
    void Attach(const FontCollection *fonts, const RCPtr<unsigned char> &ref);

    /* 0x04 */ RCPtr<unsigned char> m_ref;
    /* 0x08 */ const FontCollection *m_fonts;
};
CHECK_SIZEOF(Chao::CSD::CFontListRef, 0xC);

/* The handle of an element's runtime entry (inferred). */
class CMotionPatternRef {
  public:
    CMotionPatternRef();
    virtual ~CMotionPatternRef();
    virtual void Copy(const CMotionPatternRef &other);

    /* Drops the reference and the entry. */
    void Clear();

    /* 0x04 */ RCPtr<unsigned char> m_ref;
    /* 0x08 */ MotionPattern *m_entry;
};
CHECK_SIZEOF(Chao::CSD::CMotionPatternRef, 0xC);

/* The handle of an element's file data (inferred). */
class CElementDataRef {
  public:
    CElementDataRef();
    virtual ~CElementDataRef();
    virtual void Copy(const CElementDataRef &other);

    /* Drops the reference and the data. */
    void Clear();

    /* Takes the data and the reference that counts its block. */
    void Attach(Node *element, const RCPtr<unsigned char> &ref);

    /* 0x04 */ RCPtr<unsigned char> m_ref;
    /* 0x08 */ Node *m_element;
};
CHECK_SIZEOF(Chao::CSD::CElementDataRef, 0xC);

class CMotionPattern;
class CMotionPalette;
class CFontCollection;
class CScene;
class CNode;
class CNodeObserver;
class CNodeCallback;
struct UnkNodePayload_80364C40;
struct NodeObjects;

/* The node's second base, containing its raw listener pointers (class and method names inferred).
 * The native constructor and destructor own the list; GetSubject returns null in the base and
 * the node in CNode. The pure destructor has a native definition used by CNode's destructor. */
class CNodeListenerSource {
  public:
    CNodeListenerSource();
    virtual ~CNodeListenerSource() = 0;
    virtual CNode *GetSubject() {
        return NULL;
    }

    /* Dispatches the selected member to every persistent listener (signature inferred). */
    void fn_8036AAC8(void (CNodeObserver::*event)(CNode *), CNode *node);

    /* Number of persistent listeners; the scene's update uses it to select the final node pass. */
    size_t fn_80366F78();

    /* 0x04 */ std::list<CNodeObserver *> m_observers;
};
CHECK_SIZEOF(Chao::CSD::CNodeListenerSource, 0x10);

/* The node an element belongs to (class name from its reference holder's RTTI): it holds the
 * element's file data and the CMotionPattern of its entry, and forwards the accessors to it. The
 * conversions between the node's coordinates and the entry's are those of the screen (Screen.h).
 * Only the members that are known have names. */
class CNode : public CElementDataRef, public CNodeListenerSource, public CBase {
  public:
    typedef std::list<RCPtr<CNodeCallback> > CallbackList;
    /* The channel key type is inferred from the channel switch; its original spelling is unknown. */
    typedef std::map<EntryChannel, RCPtr<CNode> > ChannelMap;

    /* Argument types are inferred from the scene's native node construction. */
    CNode(Node *element, const RCPtr<unsigned char> &ref, CMotionPalette *palette,
          const UnkNodeEntry_80366640 &elementRef, CScene *scene, const CFontListRef *fonts);
    virtual ~CNode();
    virtual CNode *GetSubject();

    /* Passes called before the palette update and, when listeners exist, after frame advancement. */
    void fn_8036A728();
    void fn_8036A954();
    /* Transfers the selected channel from the referenced node (signature inferred). */
    void fn_8036A44C(ChannelMap::iterator &node);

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
    f32 GetRotation() const;
    void SetScaleX(f32 scaleX);
    void SetScaleY(f32 scaleY);
    f32 GetScaleX() const;
    f32 GetScaleY() const;
    void SetPattern(int pattern);
    void SetTint(const u32 &tint);
    void ClearTint();
    u32 GetTint() const;
    void SetColor(int corner, const u32 &color);
    void ClearColor(int corner);
    u32 GetColor(int corner) const;
    s32 GetValue(int index) const;

    /* The element's own value of a channel (or the channel's default when the element does not
     * store one), which the accessors of CMotionPattern return when neither an override nor a
     * computed value exists (name inferred). */
    ChannelValue GetInitialValue(int channel) const;

    /* Sets the element's field_0x8 (placeholder name: DrawElement draws only elements where it is
     * nonzero). */
    void fn_8036AEE0(u32 value);

    /* Replaces the node's copy of a project's fonts, or removes it for null (name inferred). */
    void SetFonts(const CFontListRef *fonts);

    /* Rebuilds the scene's palette while the element's scale flags are cleared (they are restored
     * afterwards), then clears the entry's "transform set" and "all channels set" flags and marks
     * the entry dirty (placeholder name: the purpose is not known). */
    void fn_8036A20C();

    /* 0x1C */ CallbackList m_callbacks;
    /* 0x28 */ CMotionPattern *m_pattern;
    /* 0x2C */ CFontCollection *m_fonts;
    /* 0x30 */ const char *field_0x30;
    /* 0x34 */ CScene *m_scene;
    /* These handles share their native constructor and destructor with CScene+0xC4.
     * The payload is unrecovered; native deletion calls the global operator delete. */
    /* 0x38 */ RCPtr<UnkNodePayload_80364C40> field_0x38;
    /* 0x3C */ RCPtr<UnkNodePayload_80364C40> field_0x3C;
    /* 0x40 */ ChannelMap m_channels;
    /* 0x50 */ NodeObjects *m_objects;
};
CHECK_OFFSETOF(Chao::CSD::CNode, m_element, 0x8);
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

/* Returns a vector with components x and y (name inferred). CMotionPattern::GetTranslation
 * and CMotionPattern::GetScale use it to assemble their results. */
Vector2 MakeVector2(f32 x, f32 y);

/* The entry of an element with the accessors that override its animated values. An override
 * replaces the channel's computed value until it is cleared: the entry's overrides block holds the
 * values and its mask says which exist.
 * The CBase base is inferred: the game's deleting destructor of CMotionPattern (0x80365C6C in
 * the USA release) frees the object through the current allocator's FreeObject, while that of
 * CMotionPatternRef uses the global operator delete. */
class CMotionPattern : public CMotionPatternRef, public CBase {
  public:
    /* A new entry, reset to the state of a newly created element (aspect is the scene's). */
    CMotionPattern(f32 aspect);
    /* Wraps the entry of an element of a palette; ref counts the palette's block. */
    CMotionPattern(MotionPattern *entry, const RCPtr<unsigned char> &ref);
    /* A copy of another handle of an entry (the entry and its reference; name inferred). */
    explicit CMotionPattern(const CMotionPatternRef &other);
    virtual ~CMotionPattern() {}
    virtual void Copy(const CMotionPatternRef &other);

    /* Takes the entry and the reference to its block (name inferred). */
    void Attach(MotionPattern *entry, const RCPtr<unsigned char> &ref);

    /* Stores the entry's own values for the hidden flag, the translation and the scale (names
     * inferred): unlike the setters below, they do not override the channel but replace the
     * entry's current value, and mark the entry's channels as needing an update. */
    void SetEntryHidden(s32 hidden);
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

/* The palette of a scene's runtime entries, built from the scene's file data. As for
 * CMotionPattern, the CBase base is inferred from the deleting destructor (0x8036706C in the
 * USA release), which frees through FreeObject where CMotionPaletteRef's uses the global
 * operator delete. */
class CMotionPalette : public CMotionPaletteRef, public CBase {
  public:
    CMotionPalette(const Scene *scene, const FontCollection *fonts);
    virtual ~CMotionPalette();

    /* Builds the entries again for another scene and fonts, reusing the palette's block (name
     * inferred). */
    void Rebuild(const CSceneDataRef &scene, const CFontListRef &fonts);

    /* Constructs the entry of an element as a CMotionPattern in result and returns it (name
     * inferred). */
    CMotionPattern *GetPattern(CMotionPattern *result, const UnkNodeEntry_80366640 &element);
};
CHECK_SIZEOF(Chao::CSD::CMotionPalette, 0xC);

} // namespace CSD
} // namespace Chao

#endif
