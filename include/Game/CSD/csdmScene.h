#ifndef GAME_CSD_CSDMSCENE_H
#define GAME_CSD_CSDMSCENE_H

#include "Game/CSD/csdm.h"
#include <map>

/* The scene and the classes it is made of. The handles of a scene's parts are CResourceBase
 * instances (csdmResourceBase.h), each with an owning class that adds CBase, whose deleting
 * destructor frees the object through the current allocator. */
namespace Chao {
namespace CSD {

/* A handle of one motion of a scene (the table Scene::motions points to). The class name is
 * inferred: one of the library's files is called csdmMotion.cpp. */
class CMotion : public CResourceBase<Motion>, public CBase {
  public:
    CMotion(const CMotion &other) {
        Copy(other);
    }
    /* ref counts the motion's block. */
    CMotion(Motion *motion, const RCPtr<unsigned char> &ref) {
        Attach(motion, ref);
    }
    virtual ~CMotion() {}
};
CHECK_SIZEOF(Chao::CSD::CMotion, 0xC);

/* A handle of the fonts of a project. */
class CFontCollection : public CResourceBase<FontCollection>, public CBase {
  public:
    CFontCollection(const CFontCollection &other) {
        Copy(other);
    }
    /* ref counts the block that holds the fonts. */
    CFontCollection(FontCollection *fonts, const RCPtr<unsigned char> &ref) {
        Attach(fonts, ref);
    }
    virtual ~CFontCollection() {}
};
CHECK_SIZEOF(Chao::CSD::CFontCollection, 0xC);

/* The three objects a scene creates in the block it allocates for them (placed with new, destroyed
 * through the destructor; the scene keeps pointers to them, so they come and go as the scene's
 * fonts, palette and motion are set). */
struct SceneObjects {
    /* 0x00 */ CFontCollection fonts;
    /* 0x0C */ CMotionPalette palette;
    /* 0x18 */ CMotion motion;
};
CHECK_SIZEOF(Chao::CSD::SceneObjects, 0x24);

class CScene;
class CProject;
class CTexList;

/* What a scene reports to its observers (event names inferred). The first two events are the last
 * frame at positive speed and the first frame at negative speed, the next two come before and
 * after the update of the palette, the last two before and after drawing. The destructor takes the
 * observer out of the scenes it observes. The scene's six callback lists hold another interface,
 * CSceneCallback. */
class CSceneObserver : public CObserverBase<CScene>, public CBase {
  public:
    CSceneObserver() {}
    virtual ~CSceneObserver();
    virtual void OnReachEnd(CScene *scene) {}
    virtual void OnReachStart(CScene *scene) {}
    virtual void OnBeforeUpdate(CScene *scene) {}
    virtual void OnAfterUpdate(CScene *scene) {}
    virtual void OnBeforeDraw(CScene *scene) {}
    virtual void OnAfterDraw(CScene *scene) {}
};
CHECK_SIZEOF(Chao::CSD::CSceneObserver, 0x10);

/* What a scene does when its motion reaches the first or the last frame (names inferred; every
 * scene starts with MOTION_REPEAT_LOOP for both). */
enum MotionRepeatType {
    MOTION_REPEAT_ONCE = 0,    /* pause the scene */
    MOTION_REPEAT_LOOP = 1,    /* set both frame positions to the opposite boundary */
    MOTION_REPEAT_REVERSE = 2, /* reverse the direction of the playback */
    MOTION_REPEAT_REMOVE = 3   /* remove the scene from its project */
};

/* A scene's own observer, which reacts to the ends of the scene's motion. */
class CSceneMotionRepeat : public CSceneObserver {
  public:
    CSceneMotionRepeat()
        : m_endRepeatType(MOTION_REPEAT_LOOP), m_startRepeatType(MOTION_REPEAT_LOOP) {}
    virtual void OnReachEnd(CScene *scene);
    virtual void OnReachStart(CScene *scene);

    /* Copies the two types, not the connections with subjects (names inferred; the Xbox version
     * has both functions, the second one returning its object). */
    void Copy(const CSceneMotionRepeat &other) {
        m_endRepeatType = other.m_endRepeatType;
        m_startRepeatType = other.m_startRepeatType;
    }
    CSceneMotionRepeat &operator=(const CSceneMotionRepeat &other) {
        Copy(other);
        return *this;
    }

    /* The two types (names inferred). */
    void SetEndRepeatType(MotionRepeatType type) {
        m_endRepeatType = type;
    }
    MotionRepeatType GetEndRepeatType() const {
        return m_endRepeatType;
    }
    void SetStartRepeatType(MotionRepeatType type) {
        m_startRepeatType = type;
    }

    /* 0x10 */ MotionRepeatType m_endRepeatType;
    /* 0x14 */ MotionRepeatType m_startRepeatType;
};
/* On the PS2 the library has enumerations of a word and the game's files have enumerations of one
 * byte (see RCPtr::ReleaseMode). This class and CScene are 4 bytes shorter for the game's files,
 * which does no harm because none of them reads a member behind the two types. csdmScene.cpp
 * checks the library's layout. */
CHECK_SIZEOF_GC(Chao::CSD::CSceneMotionRepeat, 0x18);

/* The callback interface held by the scene's reference-counted lists
 * (class and method names inferred).
 * The update calls the first virtual slot and removes callbacks returning false; the native
 * reference release invokes the deleting destructor in the following slot. Only this virtual
 * interface is recovered; the declaration is not used to allocate or copy callback objects. */
class CSceneCallback {
  public:
    virtual bool Invoke(CScene *scene) = 0;
    virtual ~CSceneCallback() {}
};
CHECK_SIZEOF(Chao::CSD::CSceneCallback, 0x4);

/* Key of the node cache: the two indices copied from the node entry when creating or finding a
 * node (name inferred). */
struct SceneNodeKey : public CBase {
    /* 0x00 */ s32 layer;
    /* 0x04 */ s32 element;

    SceneNodeKey(s32 layerIndex, s32 elementIndex) : layer(layerIndex), element(elementIndex) {}
    SceneNodeKey(const SceneNodeKey &other) : layer(other.layer), element(other.element) {}

    /* Orders by layer, then by element. A member function with one argument in the North American
     * Xbox release (0x2BCB20). */
    bool operator<(const SceneNodeKey &other) const {
        if (layer == other.layer) {
            return element < other.element;
        }
        return layer < other.layer;
    }
};
CHECK_SIZEOF(Chao::CSD::SceneNodeKey, 0x8);

/* A scene: its file data (the CResourceBase base), a palette of runtime entries built from it and
 * the playback of one of its motions. SubjectBase is its second base at 0xC; the six
 * callback lists and node cache are constructed separately by the native scene constructor. The
 * names of its functions and members are inferred. */
class CScene : public CResourceBase<Scene>,
               public SubjectBase<CSceneObserver, CScene>,
               public CBase {
  public:
    typedef std::list<RCPtr<CSceneCallback> > CallbackList;
    typedef std::map<SceneNodeKey, RCPtr<CNode> > NodeMap;

    CScene() : m_objects(NULL) {
        Initialize();
    }
    /* Not in the game (see csdmScene.cpp). */
    CScene(Scene *scene, const RCPtr<unsigned char> &ref, const char *name, CProject *project,
           const CFontCollection *fonts);
    virtual ~CScene();
    /* other must be a CScene (inferred from the derived playback and handle fields read). */
    virtual void Copy(const CResourceBase<Scene> &other);

    /* Frame update, drawing and the subject its observers are told about, in the order of the
     * vtable. The update reacts to a reached end before it updates the palette and advances the
     * frame. */
    virtual void Update(f32 step);
    virtual void Draw(const RCPtr<CTexList> &textures);
    virtual CScene *GetSubject() {
        return this;
    }

    /* The update with the library's default step (SetDefaultStep). */
    void Update();

    /* Initializes playback state and allocates the placement-object block when absent. */
    void Initialize();
    /* Attaches the scene's data, its name in the project and optional fonts (signature
     * inferred). */
    void Attach(Scene *scene, const RCPtr<unsigned char> &ref, const char *name, CProject *project,
                const CFontCollection *fonts);
    /* Replaces fonts in this scene and its cached nodes, then rebuilds with non-null fonts. */
    void SetFonts(const CFontCollection *fonts);

    /* The keys of the project's two maps of scenes. */
    const char *GetName() const;
    f32 GetDrawOrder() const;

    /* The node of an element, by the element's name or by its entry in the scene's node table. The
     * scene creates a node when it is first asked for and keeps it. A name the scene does not have
     * and a null entry give a pointer that holds none. */
    RCPtr<CNode> GetNode(const char *name);
    RCPtr<CNode> GetNode(const NodeEntry *elementRef);
    /* A copy of the entry of that name, or an entry with a null name (signature inferred). */
    NodeEntry FindNodeEntry(const char *name);

    /* The first and last frame of a motion (by name or by its index in the scene's data); a name
     * the scene does not have, or data older than version 2, gives the frame range of the motion
     * that is set (names inferred). */
    f32 GetMotionStart(const char *name);
    f32 GetMotionStart(int index) const;
    f32 GetMotionEnd(const char *name);
    f32 GetMotionEnd(int index) const;

    /* The scene's aspect ratio (name inferred; 1.3333 for data without one). */
    f32 GetAspect() const;

    /* The pattern of the scene's own element, created when first needed (name inferred). */
    CMotionPattern *GetRootPattern();

    /* Drops the old root pattern and the parent node, then copies pattern unless it is null (name
     * inferred). */
    void SetRootPattern(const CMotionPattern *pattern);

    /* Returns 1 if any layer's root palette entry has a non-null matrix.sub0, otherwise 0. */
    int HasRootMatrix() const;

    /* The same for one layer (name inferred; a function of its own in the Xbox version). */
    int HasRootMatrix(const MotionPaletteLayer &layer, const LayerData &data) const {
        if (layer.entries[data.rootIndex].matrix.sub0) {
            return 1;
        }
        return 0;
    }

    /* Attaches the scene to a node of another scene (its only caller attaches the icon scenes of
     * EggLastMechSlotDisp2D to a node of the scene "DisplaySml"): the node's pattern takes the
     * place of the root pattern, which is deleted, as the parent of the scene's entries. When the
     * scene has a root matrix, the palette of the node's scene is rebuilt
     * (CNode::AllocExtraMatrices), which needs that scene's fonts (see RebuildPalette). A pointer
     * that holds none detaches the scene. */
    void SetParent(const RCPtr<CNode> &node);

    /* The node the scene is attached to, or a pointer that holds none (inferred; not in the game,
     * see csdmScene.cpp). */
    RCPtr<CNode> GetParent() const;

    /* Set the root pattern's hidden flag, translation (in screen units) and scale (names
     * inferred). */
    void SetHidden(s32 hidden);
    void SetTranslation(f32 x, f32 y);
    void SetTranslation(const Vector2 &translation);
    void SetScale(f32 x, f32 y);

    /* Builds the palette again from the scene's data and fonts. The scene must have fonts: nothing
     * here tests m_fonts for null, in the game either (USA (GUPE8P) 0x8036450C passes it on, and
     * CMotionPalette::Rebuild reads the collection's data). */
    void RebuildPalette();

    /* Replaces the palette by a new one for the scene's data and fonts (name inferred). */
    void CreatePalette();

    /* The index of the scene's motion of that name, or -1 (name inferred). */
    int FindMotion(const char *name);

    /* Sets the motion by name (ignored when the scene has none of that name) or by index (ignored
     * when it is the current index or not below the motion count), and takes its frame range when
     * the data has one (names inferred). */
    void SetMotion(const char *name);
    void SetMotion(int index);

    /* The frame range of the motion that is set, the frame before the last update and the frame
     * set by SetFrame, which also becomes the previous one (names inferred). The game has no copy
     * of the two setters, which its compiler expanded in their callers; the Xbox version has. */
    void SetMotionStart(f32 frame);
    f32 GetMotionStart() const;
    void SetMotionEnd(f32 frame);
    f32 GetMotionEnd() const;
    f32 GetLastFrame() const;
    void SetFrame(f32 frame);

    /* Initialises the frame range and both frame positions from the attached data. */
    void ResetFrames();

    /* The speed the frame advances at (name inferred). */
    f32 GetSpeed() const;
    void SetSpeed(f32 speed);

    /* The motion plays while the scene is not paused (names inferred from the update, which
     * advances the frame only then).
     * Matching workaround: IsPaused is an inferred inline member (name inferred), of which no copy
     * is known. Where a condition is just its call on a pointer variable or member, the RCPtr's
     * operator-> stays a call (the copy at USA (GUPE8P) 0x801FE710, called at 0x801FE120, for
     * example), as GC/2.7 leaves the calls in the object expression of an inline call. It returns
     * the flag as it is: two callers (0x802C2238 and 0x803508EC) keep it in a register while they
     * destroy the temporary pointer from GetScene, and a bool result would add a conversion there.
     * Revisit when a release with a copy turns up. */
    void Resume();
    void Pause();
    s32 IsPaused() const {
        return m_paused;
    }

    /* The project the scene belongs to, or null (names inferred). ClearProject is not inline: the
     * North American Xbox release has it between RemoveScene and GetScene (0x2B50F0), where
     * csdmProject.cpp defines it, and not behind ~CProject, its first caller, where the copy of an
     * inline function would be. The game has no copy, because the compiler expanded it. */
    CProject *GetProject() const {
        return m_project;
    }
    void ClearProject();

    /* What happens at the two ends of the motion (names and signatures inferred). */
    void SetStartRepeatType(MotionRepeatType type);
    void SetEndRepeatType(MotionRepeatType type);
    MotionRepeatType GetEndRepeatType() const;

    /* Puts an observer into the scene's list (inferred; not in the game, see csdmScene.cpp). */
    void AddObserver(CSceneObserver *observer);

    /* 0x1C */ CallbackList m_endCallbacks;
    /* 0x28 */ CallbackList m_startCallbacks;
    /* 0x34 */ CallbackList m_beforeUpdateCallbacks;
    /* 0x40 */ CallbackList m_afterUpdateCallbacks;
    /* 0x4C */ CallbackList m_beforeDrawCallbacks;
    /* 0x58 */ CallbackList m_afterDrawCallbacks;
    /* 0x64 */ CMotion *m_motion;
    /* 0x68 */ CFontCollection *m_fonts;
    /* 0x6C */ CMotionPalette *m_palette;
    /* 0x70 */ f32 m_lastFrame;
    /* 0x74 */ f32 m_frame;
    /* 0x78 */ f32 m_speed;
    /* 0x7C */ f32 m_startFrame;
    /* 0x80 */ f32 m_endFrame;
    /* 0x84 */ RCPtr<CNode> m_parent;
    /* 0x88 */ CMotionPattern *m_rootPattern;
    /* 0x8C */ s32 m_paused;
    /* 0x90 */ CSceneMotionRepeat m_motionRepeat;
    /* 0xA8 */ s32 m_motionIndex;
    /* 0xAC */ f32 m_drawOrder;
    /* 0xB0 */ NodeMap m_nodes;
    /* The project compares this key with strcmp (type inferred). */
    /* 0xC0 */ const char *m_name;
    /* 0xC4 */ RCPtr<UnkNodePayload_80364C40> field_0xC4;
    /* The project the scene was created by, set while it belongs to one (name inferred: the
     * project's destructor clears it in each of its scenes). */
    /* 0xC8 */ CProject *m_project;
    /* 0xCC */ SceneObjects *m_objects;
};
CHECK_OFFSETOF(Chao::CSD::CScene, m_motion, 0x64);
CHECK_OFFSETOF(Chao::CSD::CScene, m_endCallbacks, 0x1C);
CHECK_OFFSETOF_GC(Chao::CSD::CScene, m_nodes, 0xB0);
CHECK_OFFSETOF(Chao::CSD::CScene, m_endFrame, 0x80);
CHECK_OFFSETOF(Chao::CSD::CScene, m_parent, 0x84);
CHECK_OFFSETOF(Chao::CSD::CScene, m_rootPattern, 0x88);
CHECK_OFFSETOF(Chao::CSD::CScene, m_paused, 0x8C);
CHECK_OFFSETOF(Chao::CSD::CScene, m_motionRepeat, 0x90);
CHECK_OFFSETOF_GC(Chao::CSD::CScene, m_motionIndex, 0xA8);
CHECK_OFFSETOF_GC(Chao::CSD::CScene, m_name, 0xC0);
CHECK_OFFSETOF_GC(Chao::CSD::CScene, field_0xC4, 0xC4);
CHECK_OFFSETOF_GC(Chao::CSD::CScene, m_project, 0xC8);
CHECK_SIZEOF_GC(Chao::CSD::CScene, 0xD0);
CHECK_SIZEOF(Chao::CSD::CScene::CallbackList, 0xC);
CHECK_SIZEOF(Chao::CSD::CScene::NodeMap, 0x10);

/* Sets the step of the scenes' update without an argument (name inferred). */
void SetDefaultStep(f32 step);

} // namespace CSD
} // namespace Chao

#endif
