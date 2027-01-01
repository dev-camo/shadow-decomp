#ifndef GAME_EVENT_PJSEVENTACTIONSCENE_H
#define GAME_EVENT_PJSEVENTACTIONSCENE_H

#include <dolphin/types.h>
#include "Game/Event/PjsEventCamera.h"
#include "Game/Event/PjsEventCenter.h"
#include "Game/Event/PjsEventLight.h"
#include "Game/Event/PjsEventObjectList.h"
#include "Game/Event/PjsEventPlayerList.h"
#include "Game/System/Task.h"
#include "Game/Event/PjsEventActionData.h"
#include "layout_check.h"

struct TextureChangeNode;
struct RwTexDictionary;
class TOneFile;

/* TPjsEventActionScene (class name from RTTI; vtable at USA 0x8052BA24): a 0x1C60-byte task that
 * plays one scene of an event. Its constructor is at USA 0x80171A68. */
class TPjsEventActionScene : public TPjsEventActionData, public Task {
  public:
    /* How far the scene has loaded. The names come from the texts of s_loadStateNames. From
     * LOAD_STATE_LOADING_ONE on each text stands one entry before the state that it describes,
     * because LOAD_STATE_START, which has no text (name inferred), was added later: in the E3 2005
     * prototype (G9SJ8P) the constructor sets 0 (0x801BA4E4), requests the archive and sets 1
     * (0x801BA590), and the numbers there, up to 7 for an error (0x801B9F04), fit the texts. ONE is
     * the scene's archive (.one), TXD its textures and SCENE all its other parts. */
    enum LoadState {
        /* Nothing sets it. In the prototype it is the state before the archive is requested. */
        LOAD_STATE_NONE = 0,
        /* The archive has still to be requested (StartLoadArchive). */
        LOAD_STATE_START = 1,
        LOAD_STATE_LOADING_ONE = 2,
        /* LoadTextures requests the textures and the texture changes next. */
        LOAD_STATE_LOAD_ONE_FINISH = 3,
        LOAD_STATE_LOADING_TXD = 4,
        /* LoadSceneEntries requests the other parts next. */
        LOAD_STATE_LOAD_TXD_FINISH = 5,
        LOAD_STATE_LOADING_SCENE = 6,
        LOAD_STATE_LOAD_SCENE_FINISH = 7,
        /* The archive had not loaded when its entries were to be requested (LoadTextures,
         * LoadSceneEntries). */
        LOAD_STATE_ERROR = 8
    };
    /* The texts of the load states (name inferred). The North American Xbox release has the table
     * at 0x51B04C, with nine entries and a null as the last one, and reads it by the load state for
     * the list of scene files that TPjsEventActionManager::Update prints there (0x2288C4,
     * 0x228937). This release prints no list: the linker dropped the table, and the longer texts
     * are left in the file's .rodata (USA (GUPE8P) 0x804C36B4). */
    static const char *s_loadStateNames[LOAD_STATE_ERROR + 1];

    /* Scene number sceneId of the running event (0 is scene A) under parent. */
    TPjsEventActionScene(Task *parent, int sceneId);
    /* Releases the parts and the resources of the scene, and gives the texture changes their own
     * time again (ResetTextureChangeTime). */
    virtual ~TPjsEventActionScene();

    static const char *s_name;
    /* Whether name has the extension .ADB, .CEN, .SNN, .SNB or .TXD (nFileName::CheckFileExt); they
     * read nothing of the scene (names inferred). */
    bool IsAdbFile(const char *name);
    bool IsCenFile(const char *name);
    bool IsSnnFile(const char *name);
    bool IsSnbFile(const char *name);
    bool IsTxdFile(const char *name);
    /* Whether name contains "ASOBI" (name inferred). The North American Xbox release has it as a
     * function of its own (0x22AC50). Here LoadSceneEntries, its only caller, expands it, and the
     * linker drops the copy. */
    bool IsAsobiFile(const char *name);
    /* Takes the next step of the scene's loading when the one before it has ended. Once every part
     * has loaded, deletes the archive and stores the end of the camera motion in m_endFrame (name
     * inferred). */
    void UpdateLoad();
    /* Task::Update override (slot 3 of the vtable): per-frame update by dt seconds. While loading
     * it runs UpdateLoad; once ready (and unless m_isPaused is set) it advances the event time and
     * updates every part of the scene. */
    virtual void Update(float dt);
    /* In LOAD_STATE_START, starts reading the scene's archive (OnArchiveLoaded is called when the
     * read ends). When the event has a next scene, the archive gets a buffer that is large enough
     * for either. Returns false while its allocation from HEAP_ETC (AllocateMemory) fails; from the
     * 30th failure on it also tries HEAP_EVENT (name inferred). */
    bool StartLoadArchive();
    /* In LOAD_STATE_LOAD_ONE_FINISH, requests the archive's .TXD entries (OnTexturesLoaded) and its
     * .ADB entries (OnTextureChangeLoaded), for which the North American Xbox release prints "%s
     * ... texture change loading start" (0x22B6B6). In another state, or without the archive, sets
     * LOAD_STATE_ERROR and returns false (name inferred). */
    bool LoadTextures();
    /* Hides the scene and releases its texture changes, texture dictionary and archive (name
     * inferred). */
    void UnloadResources();
    /* In LOAD_STATE_LOAD_TXD_FINISH, requests every entry from index 2 on, except the .TXD entries,
     * from the part that loads its kind. In another state, or without the archive, sets
     * LOAD_STATE_ERROR and returns false (name inferred). */
    bool LoadSceneEntries();
    /* Shows or hides the players and objects when visible changes. Those of m_asobi stay hidden
     * while m_asobiStartFrame is negative (USA 0x801712F4; name inferred). */
    void SetVisible(bool visible);
    /* Whether the scene has loaded, runs (m_isPaused is clear) and its camera motion has ended (USA
     * 0x80171124; name inferred). */
    bool IsFinished();
    /* For every actor of m_player and m_object that has a frame with id frameId, starts effect
     * effectId at the frame's matrix when start is set; the effect handle is dropped (USA
     * 0x80170C58; name inferred). */
    void SpawnFrameEffect(int frameId, bool start, u32 effectId);

    /* The archive's callbacks; user is the scene (names inferred). OnArchiveLoaded goes on to
     * LOAD_STATE_LOAD_ONE_FINISH. OnTexturesLoaded keeps the texture dictionary (data), sets its
     * filter mode and goes on to LOAD_STATE_LOAD_TXD_FINISH. OnTextureChangeLoaded registers the
     * texture changes (data) and keeps what TTextureChangeManager returns. */
    static void OnArchiveLoaded(void *user);
    static void OnTexturesLoaded(void *data, void *user);
    static void OnTextureChangeLoaded(void *data, void *user);

    /* The scene's number in the event (0 is scene A). */
    /* 0x28 */ s32 m_sceneId;
    /* In frames of s_totalFrame: where the scene starts, which is where the one before it ended (0
     * for the first), and where its camera motion ends. */
    /* 0x2C */ float m_startFrame;
    /* 0x30 */ float m_endFrame;
    /* The frames since m_startFrame. The North American Xbox release shows them as "Sub   Flame"
     * (0x22B474). */
    /* 0x34 */ float m_subFrame;
    /* m_subFrame of the update before; nothing reads it. */
    /* 0x38 */ float m_previousSubFrame;
    /* The m_subFrame at which A was last pressed on the first pad, which starts the actors of
     * m_asobi from the beginning; -1 before that. */
    /* 0x3C */ float m_asobiStartFrame;
    /* The path of the scene's archive, event\eventNNNN_sceneX.one (StartLoadArchive). */
    /* 0x40 */ char m_archivePath[0x20];
    /* 0x60 */ LoadState m_loadState;
    /* The archive while it is open; deleted once it has no pending reads. */
    /* 0x64 */ TOneFile *m_archive;
    /* While it is set, Update does not advance the scene once it has loaded. A new scene has it
     * set; the manager's Update and SetScenePaused change it. */
    /* 0x68 */ bool m_isPaused;
    /* The visibility that SetVisible last applied. */
    /* 0x69 */ bool m_isVisible;
    /* The size of the archive's buffer: the larger of this scene's and the next scene's archive,
     * rounded up to 32 bytes, kept across retries. */
    /* 0x6C */ s32 m_bufferSize;
    /* The number of failed buffer allocations. */
    /* 0x70 */ s32 m_allocationFailures;
    /* The scene's texture dictionary (OnTexturesLoaded). */
    /* 0x74 */ RwTexDictionary *m_txd;
    /* What the entries of the archive belong to. The North American Xbox release prints it for each
     * one that it requests: "%s ... center loading", "camera", "light", "player", "object" and
     * "asobi" (0x22ACB0, USA (GUPE8P) 0x80171378). The files of m_asobi, Japanese for play, have
     * "ASOBI" in their names; none of the event archives on the discs of the GameCube releases has
     * one. */
    /* 0x78 */ PjsEventCenter m_center;
    /* 0x180 */ PjsEventCamera m_camera;
    /* 0x1E0 */ PjsEventLight m_light;
    /* 0x234 */ PjsEventPlayerList m_player;
    /* 0x1040 */ PjsEventObjectList m_object;
    /* 0x164C */ PjsEventObjectList m_asobi;
    /* The texture changes of the scene's .ADB file (OnTextureChangeLoaded), which the actors attach
     * to their main clumps (OnClumpLoaded); null without such a file. */
    /* 0x1C58 */ TextureChangeNode *m_textureChange;
};
CHECK_SIZEOF_GC(TPjsEventActionScene, 0x1C60);
CHECK_SIZEOF_PS2(TPjsEventActionScene, 0x1B60);

#endif
