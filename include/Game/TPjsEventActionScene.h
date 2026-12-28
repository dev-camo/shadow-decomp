#ifndef GAME_TPJSEVENTACTIONSCENE_H
#define GAME_TPJSEVENTACTIONSCENE_H

#include <dolphin/types.h>
#include "Game/EventLightLoader.h"
#include "Game/PjsEventCamera.h"
#include "Game/PjsEventCen.h"
#include "Game/PjsEventObjectList.h"
#include "Game/PjsEventPlayerList.h"
#include "Game/Task.h"
#include "Game/TPjsEventActionData.h"
#include "layout_check.h"

struct UnkManagerNode_80013BC4;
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
        /* LoadTextures requests the textures and texture animations next. */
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

    /* Scene number scene of the running event (0 is scene A) under parent. */
    TPjsEventActionScene(Task *parent, int scene);
    /* Releases the parts, the scene's loading and the texture animation nodes. */
    virtual ~TPjsEventActionScene();

    static const char *s_name;
    /* Whether name has the extension .ADB, .CEN, .SNN, .SNB or .TXD (nFileName::CheckFileExt); they
     * read nothing of the scene (names inferred). */
    bool IsAdbFile(const char *name);
    bool IsCenFile(const char *name);
    bool IsSnnFile(const char *name);
    bool IsSnbFile(const char *name);
    bool IsTxdFile(const char *name);
    /* Takes the next step of the scene's loading when the one before it has ended. Once every part
     * has loaded, stores the end time of the camera motion in field_0x30 (name inferred). */
    void UpdateLoad();
    /* Task::Update override (slot 3 of the vtable): per-frame update by dt seconds. While loading
     * it runs UpdateLoad; once ready (and unless field_0x68 is set) it advances the event time and
     * updates every part of the scene. */
    virtual void Update(float dt);
    /* In LOAD_STATE_START, starts reading the scene's archive (fn_801716E0 is called when the read
     * ends). When the event has a next scene, the archive gets a buffer that is large enough for
     * either. Returns false while its allocation from HEAP_ETC (AllocateMemory) fails; from the
     * 30th failure on it also tries HEAP_EVENT (name inferred). */
    bool StartLoadArchive();
    /* In LOAD_STATE_LOAD_ONE_FINISH, requests the archive's .TXD entries (fn_80171580) and .ADB
     * texture animation entries (fn_80171544). In another state, or without the archive, sets
     * LOAD_STATE_ERROR and returns false (name inferred). */
    bool LoadTextures();
    /* Hides the scene and releases its texture animation node, texture dictionary and archive
     * (name inferred). */
    void UnloadResources();
    /* In LOAD_STATE_LOAD_TXD_FINISH, requests every entry from index 2 on, except the .TXD entries,
     * from the part that loads its kind. In another state, or without the archive, sets
     * LOAD_STATE_ERROR and returns false (name inferred). */
    bool LoadSceneEntries();
    /* Shows or hides the scene's actor tables when visible changes; the third table follows when
     * field_0x3C >= 0 and is hidden otherwise (USA 0x801712F4; name inferred). */
    void SetVisible(bool visible);
    /* Whether the scene has loaded, runs (field_0x68 is clear) and its camera motion has ended
     * (USA 0x80171124; name inferred). */
    bool IsFinished();
    /* For every actor of the first two tables that has a frame with id frameId, starts effect
     * effectId at the frame's matrix when start is set; the effect handle is dropped (USA
     * 0x80170C58; name inferred). */
    void SpawnFrameEffect(int frameId, bool start, u32 effectId);

    /* The scene number (a letter code) the manager compares with its list. */
    /* 0x28 */ s32 field_0x28;
    /* In frames of s_frame: where the scene starts, which is where the one before it ended (0 for
     * the first); where its camera motion ends; and how far the scene is. When the last scene has
     * less than 50 frames left, the manager's Update sets its own field_0x50 (meanings
     * inferred). */
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ float field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* 0x3C */ float field_0x3C;
    /* The archive path, event\eventNNNN_sceneX.one (StartLoadArchive). */
    /* 0x40 */ char field_0x40[0x20];
    /* 0x60 */ LoadState m_loadState;
    /* The event archive while it is open; released once it has no pending reads. */
    /* 0x64 */ TOneFile *field_0x64;
    /* While it is set, Update does not advance the scene once it has loaded. The manager's
     * SetScenePaused and Update set and clear it. */
    /* 0x68 */ bool field_0x68;
    /* The visibility SetVisible last applied. */
    /* 0x69 */ bool field_0x69;
    /* 0x6A */ u8 field_0x6A[0x6C - 0x6A];
    /* The archive buffer size: the larger of this scene's and the next scene's archive, rounded
     * up to 32 bytes, kept across retries. */
    /* 0x6C */ s32 field_0x6C;
    /* The number of failed buffer allocations. */
    /* 0x70 */ s32 field_0x70;
    /* The scene's texture dictionary (fn_80171580). */
    /* 0x74 */ RwTexDictionary *field_0x74;
    /* What the entries of the archive belong to. The North American Xbox release prints it for each
     * one that it requests: "%s ... center loading", "camera", "light", "player", "object" and
     * "asobi" (0x22ACB0, USA (GUPE8P) 0x80171378). */
    /* 0x78 */ UnkCenFile_80329514 m_center;
    /* 0x180 */ UnkSceneTrack_80171B38 m_camera;
    /* 0x1E0 */ EventLightLoader m_light;
    /* The actor tables (SpawnFrameEffect reads the actors of the first two). */
    /* 0x234 */ UnkSceneTableA_80170C58 m_player;
    /* 0x1040 */ UnkSceneTableB_80170C58 m_object;
    /* 0x164C */ UnkSceneTableB_80170C58 m_asobi;
    /* The texture animation node the scene's actors attach to their main clumps (OnClumpLoaded);
     * may be null. */
    /* 0x1C58 */ UnkManagerNode_80013BC4 *field_0x1C58;
    /* 0x1C5C */ u8 field_0x1C5C[0x1C60 - 0x1C5C];
};
CHECK_SIZEOF(TPjsEventActionScene, 0x1C60);

/* The archive read callback of StartLoadArchive: gives the scene (user)
 * LOAD_STATE_LOAD_ONE_FINISH. */
void fn_801716E0(void *user);

/* Archive callbacks of the scene's loading (user is the scene): fn_80171580 stores the texture
 * dictionary (data) and sets its filter mode, fn_80171544 registers the texture animation data
 * (data) and stores the node. */
void fn_80171580(void *data, void *user);
void fn_80171544(void *data, void *user);

#endif
