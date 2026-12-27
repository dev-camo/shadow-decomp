#ifndef GAME_TPJSEVENTACTIONMANAGER_H
#define GAME_TPJSEVENTACTIONMANAGER_H

#include "Game/Singleton.h"
#include "Game/Task.h"
#include "Game/TPjsEventActionData.h"
#include "Game/EventLightLoader.h"
#include "Game/PjsEventCen.h"
#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "layout_check.h"

/* TPjsEventActionManager (class name from RTTI): the 0x90-byte task that StartEvent creates
 * (USA 0x80174330-0x80174350). Its RTTI base list names Task and then TPjsEventActionData, both at
 * offset 0, which is what the compiler writes when the empty class is the first base and Task the
 * second. Its vtable (USA 0x8052BA7C) has Task's two slots; its constructor is at USA
 * 0x80173B10. */
class TPjsEventActionManager : public TPjsEventActionData, public Task {
  public:
    /* What Update does. INIT, INIT_WAIT and FINISH are named after texts in the code of these
     * states in the North American Xbox release: the first two print "Init" and "Init Wait" as
     * debug text, and the last passes "EVENT FINISH" to an empty function. The other names are
     * inferred from the code. Nothing sets 6. */
    enum State {
        /* Creates the first scene. */
        STATE_INIT = 0,
        /* Waits until the scene has loaded, and for one update more. */
        STATE_INIT_WAIT = 1,
        /* Waits for two updates and for the stage's blocks (TBlockManage), then starts the song. */
        STATE_START_SONG = 2,
        /* Waits for the song, for at most 100 updates, then shows the scene. */
        STATE_WAIT_FOR_SONG = 3,
        /* Creates the next scene, if there is one, in the other slot. */
        STATE_CREATE_NEXT_SCENE = 4,
        /* Plays the scene. When it has ended, changes to the next one as soon as that has loaded;
         * without a next one, goes on with STATE_FINISH. */
        STATE_PLAY = 5,
        /* Waits until the running scene has loaded. It is not reached: STATE_PLAY, which would set
         * it, already waits for that before the change. Where the Xbox release sets it (0x228D31),
         * it passes a text to that empty function, too: the loading was not in time, and the sound
         * will be out of step. */
        STATE_WAIT_FOR_NEXT_SCENE = 7,
        /* Ends the task. */
        STATE_FINISH = 8
    };

    /* Starts event eventId under parent: lists its scenes, queues its script, starts the frame
     * effects and registers the task as "EventManager". */
    TPjsEventActionManager(Task *parent, int eventId);
    static const char *s_name;
    virtual ~TPjsEventActionManager();
    /* Steps the event: the skip check, scene loading and switching, the song and the end. The body
     * does not use dt. */
    virtual void Update(float dt);

    /* The slot of the running scene. Matching workaround: an inferred inline function (name and
     * const inferred, no copy known). GetNextSlot, which uses it, stays a call in Update (USA
     * (GUPE8P) 0x80173118 and 0x801731C8), where this compiler expands a function of that size
     * unless it contains a call that could be expanded as well. The PS2 release (SLUS-21261) has
     * the same two calls (0x380248, 0x3802F4). Revisit when a copy of the function is found. */
    int GetSlot() const {
        return m_slot;
    }

    /* Stores the player, 0 or 1, that the event presents. Matching workaround: an inferred inline
     * function (name inferred, no copy known). In StageAction::ShowAction the original calls the
     * copy of UnkObject_801723E0::GetManager in front of this store (USA (GUPE8P) 0x80348A4C and
     * 0x80348C18), and so does the PS2 release (SLUS-21261, 0x65A20C and 0x65A2F0). This compiler
     * leaves a call unexpanded in the object expression of an inline call that is a whole
     * statement; in front of a plain store it expands GetManager. Revisit when a copy of the
     * function is found. */
    void SetPlayer(int player) {
        m_player = player;
    }

    /* The running scene, or null. Matching workaround: an inferred inline function (name and const
     * inferred), of which no copy is known. UnkManager_80170D8C::fn_80173CD4 replaces a null scene
     * by a null (USA (GUPE8P) 0x80173E28-0x80173E34; 0x380CA8-0x380CB0 in the PS2 release,
     * SLUS-21261). It does the same with the manager, whose accessor GetManager has such a
     * conditional and a copy. Five forms that read s_scenes directly give other code: into a local
     * with m_slot, with GetSlot() or with the slot in a local of its own, into a variable that the
     * condition declares, and twice without a variable. Revisit when a copy of the function is
     * found. */
    TPjsEventActionScene *GetScene() const {
        return s_scenes[m_slot] != 0 ? s_scenes[m_slot] : 0;
    }

    /* Sets or clears field_0x68 of the running scene, if there is one, which stops the scene or
     * lets it go on (USA 0x80172F48; name inferred). */
    void SetScenePaused(bool paused);
    /* Returns the slot that the running scene does not use (USA 0x80172F80; name inferred). */
    int GetNextSlot();
    /* Creates scene sceneId in slot (the slot not in use when slot is negative) unless the slot is
     * taken, and returns whether it did (USA 0x80172F9C; name inferred). */
    bool CreateScene(int sceneId, int slot);
    /* Sets field_0x34 when g_gameState.sequence.canSkipEvent is set (USA 0x801738C4; name
     * inferred). */
    void RequestSkip();
    /* Releases every pack that UnkPackList_801702E4 registered (USA 0x801738E4; name inferred). */
    void ReleasePacks();
    /* Resets the scene list and the state, then lists which of the scene files A to L of the event
     * exist; with none, the state becomes STATE_FINISH (USA 0x80173908; name inferred). */
    void ScanScenes();
    /* Whether the event plays sng_Battle1.adx or sng_Battle2.adx, by player, and not a song of its
     * own (name inferred from these songs): 950 and the even numbers from 970 to 978, with which
     * StageAction::ShowAction presents the two players of a battle, and 951. The North American
     * Xbox release has it as a member function without parameters (0x2285E0). Here Update, its only
     * caller, expands it, and the linker drops the copy. */
    bool IsBattleEvent();

    /* 0x28 */ State m_state;
    /* The slot (0 or 1) of s_scenes that holds the running scene. */
    /* 0x2C */ s32 m_slot;
    /* The frame (of s_frame) at which the running scene ends and the next one starts. */
    /* 0x30 */ float field_0x30;
    /* Set by RequestSkip when g_gameState.sequence.canSkipEvent is set, and by Update on Start,
     * near the end of the last scene, or in STATE_WAIT_FOR_NEXT_SCENE once the awaited scene has
     * loaded. While set in STATE_PLAY, Update ends the event (at once when s_eventId < 1000,
     * otherwise once the screen is covered and no next scene is loading); StageTriggerEventTask's
     * Update starts its fade only while it is clear. */
    /* 0x34 */ bool field_0x34;
    /* 0x35 */ u8 field_0x35[0x38 - 0x35];
    /* g_gameState.frameTime.frameInterval when the manager started, put back when it ends. */
    /* 0x38 */ s32 field_0x38;
    /* 0x3C */ u8 field_0x3C[0x40 - 0x3C];
    /* The updates left to wait in STATE_INIT_WAIT and STATE_START_SONG. */
    /* 0x40 */ s32 field_0x40;
    /* The updates in which the last scene had less than 50 frames left; at the third one Update
     * sets field_0x50. */
    /* 0x44 */ s32 field_0x44;
    /* The updates that STATE_WAIT_FOR_SONG has waited. */
    /* 0x48 */ s32 field_0x48;
    /* The player that the event presents (SetPlayer), which picks the song of a battle event. */
    /* 0x4C */ s32 m_player;
    /* The last scene is at its end; Update sets it at the third update counted in field_0x44. The
     * destructor stops the music unless this and g_gameState.sequence.keepBgm are set. */
    /* 0x50 */ bool field_0x50;
    /* 0x51 */ u8 field_0x51[0x54 - 0x51];
    /* The letters (0 = A) of the event's scene files that exist, in order; field_0x84 counts
     * them. */
    /* 0x54 */ s32 field_0x54[12];
    /* 0x84 */ s32 field_0x84;
    /* The index in field_0x54 of the next scene to create. */
    /* 0x88 */ s32 field_0x88;
    /* 0x8C */ u8 field_0x8C[0x90 - 0x8C];
};
CHECK_SIZEOF(TPjsEventActionManager, 0x90);

struct UnkManagerNode_80013BC4;
struct UnkCameraMotion_80012510;
struct RwTexDictionary;
class TOneFile;
class UnkActor_80170A9C;

/* The event model that an actor belongs to, an index into lbl_804C39E0 (names inferred). The PS2
 * release (SLUS-21261) reads and returns it as a signed byte (0x3008B4, 0x300F04), its compiler's
 * type for an enumeration with a negative enumerator. */
enum UnkEventModelId_80172E24 { EVENT_MODEL_NONE = -1, EVENT_MODEL_COUNT = 0x38 };

/* The part of a face that an actor is, an index into lbl_8052BA58 (names inferred from the tags
 * there). The PS2 release reads and returns it as an unsigned byte (0x3008C4, 0x300DE4). */
enum UnkFacePart_80172D90 {
    FACE_PART_NONE,
    FACE_PART_CHEEK,
    FACE_PART_EYEL,
    FACE_PART_HEAD,
    FACE_PART_COUNT
};

/* Records of a scene's two kinds of actor tables (placeholder names). */
struct UnkSceneActorA_80170C58 {
    /* The actor's name; empty for a free record (fn_801726A0). */
    /* 0x00 */ char field_0x0[0x2C];
    /* The first model of lbl_804C39E0 whose name the actor's name contains. */
    /* 0x2C */ UnkEventModelId_80172E24 field_0x2C;
    /* The face part whose tag the actor's name contains; parts update after the other actors
     * (fn_80172560). */
    /* 0x30 */ UnkFacePart_80172D90 field_0x30;
    /* The record's actor, or null. */
    /* 0x34 */ UnkActor_80170A9C *field_0x34;
};
CHECK_SIZEOF(UnkSceneActorA_80170C58, 0x38);

struct UnkSceneActorB_80170C58 {
    /* The actor's name; empty for a free record (fn_801720D8). */
    /* 0x00 */ char field_0x0[0x2C];
    /* The record's actor, or null. */
    /* 0x2C */ UnkActor_80170A9C *field_0x2C;
};
CHECK_SIZEOF(UnkSceneActorB_80170C58, 0x30);

/* The scene object at 0x180 (placeholder name; its methods fn_80171B38, fn_80171DB8 and
 * fn_80171DDC are in the scene code). */
struct UnkSceneTrack_80171B38 {
    UnkSceneTrack_80171B38();
    ~UnkSceneTrack_80171B38();

    /* The camera motion of the loaded .SNB file (kind 2 of fn_80011CE8). */
    /* 0x00 */ const UnkCameraMotion_80012510 *field_0x0;
    /* The loaded .SNB file. */
    /* 0x04 */ void *field_0x4;
    /* 0x08 */ float field_0x8;
    /* Set when the camera motion reports its end (fn_80171BA0). */
    /* 0x0C */ bool field_0xC;
    /* Set once the camera mode and its request exist (fn_80171BA0). */
    /* 0x0D */ bool field_0xD;
    /* The name of the .SNB entry (fn_80171DEC). */
    /* 0x0E */ char field_0xE[0x50 - 0xE];
    /* 0x50 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> field_0x50;
    /* 0x58 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> field_0x58;

    /* The camera motion's end time, or 0 without a motion. */
    float fn_80171B38();
    /* Whether no camera motion has loaded yet. */
    bool fn_80171DDC();
    /* Sets the time and updates the camera (fn_80171BA0). */
    void fn_80171DB8(float time);
    void fn_80171BA0();
    /* Releases the camera request, the camera mode and the loaded file, if any. */
    void fn_80171ECC();
    /* When archive entry index is a .SNB file, keeps its name, requests it (fn_80171B54) and
     * returns true. */
    bool fn_80171DEC(TOneFile *archive, int index);
};
CHECK_SIZEOF(UnkSceneTrack_80171B38, 0x60);

/* The scene's actor tables (placeholder names): 64 or 32 records and the scene that owns them,
 * which the actors receive as their owner. */
struct UnkSceneTableA_80170C58 {
    /* Empties the records and zeroes the times; the scene sets the owner. */
    UnkSceneTableA_80170C58();
    ~UnkSceneTableA_80170C58();

    /* 0x000 */ UnkSceneActorA_80170C58 field_0x0[64];
    /* The previous and the current time of the actors' update. */
    /* 0xE00 */ float field_0xE00;
    /* 0xE04 */ float field_0xE04;
    /* 0xE08 */ TPjsEventActionScene *field_0xE08;

    /* Whether any actor is still loading (fn_8016FEC4). */
    bool fn_80172C30();
    /* Destroys the actor of record index and empties its name, if it has one.
     * Game/TPjsEventActionScene.h defines it, behind the actor's class.
     *
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * fn_80172C98, the loop over the records, stays a call in the destructor (USA (GUPE8P)
     * 0x80172D20), which the compiler does only to a function that contains a call that could be
     * expanded as well. The North American Xbox release expands this one too, but begins it with a
     * check of the index against 64 (0x22CB50). Inside the loop that check is pointless, so it is
     * that of a function that takes the index. Revisit when a release with a copy turns up. */
    void ReleaseActor(int index);
    /* Destroys the actors of the named records and empties the names. */
    void fn_80172C98();
    void fn_80172560(float time);
    void fn_8017262C(bool visible);
    /* Gives archive entry index to the actor its name belongs to: .DFF as its model, with the world
     * index and opacity of its event model (fn_80170730), .MTN as the motion of the clone after
     * "CLONE" for the cut after "_CT" (fn_80170540), .BON (fn_801703EC), .DMA (fn_8017061C).
     * Returns false for other kinds. */
    bool fn_801729F0(TOneFile *archive, int index);
    /* Returns the record of the actor that fileName belongs to, creating the actor in the first
     * free record when none has its name; null when the table is full. */
    UnkSceneActorA_80170C58 *fn_801726A0(const char *fileName);
    /* The first face part whose tag name contains (also without its pack prefix), or
     * FACE_PART_NONE. */
    UnkFacePart_80172D90 fn_80172D90(const char *name);
    /* The two-digit number after "CLONE" in name up to its first '.', or 0 without the tag. */
    int fn_80172868(const char *name);
    /* The actor of a record other than record with record's event model that is not a face part, or
     * null (name inferred). The North American Xbox release has it as a function of its own
     * (0x22CAB0), which fn_80172930 calls there too (0x22CB1C). */
    UnkActor_80170A9C *FindModelActor(const UnkSceneActorA_80170C58 *record) {
        for (int i = 0; i < 64; i++) {
            if (field_0x0[i].field_0x0[0] != 0 && &field_0x0[i] != record &&
                record->field_0x2C == field_0x0[i].field_0x2C &&
                field_0x0[i].field_0x30 == FACE_PART_NONE) {
                return field_0x0[i].field_0x34;
            }
        }
        return 0;
    }
    /* Attaches each named actor to node 0x1E of the actor of another record with the same event
     * model that is not a face part (fn_8016F7D0). */
    void fn_80172930();
};
CHECK_SIZEOF(UnkSceneTableA_80170C58, 0xE0C);

struct UnkSceneTableB_80170C58 {
    /* Empties the records and zeroes the times; the scene sets the owner. */
    UnkSceneTableB_80170C58();
    ~UnkSceneTableB_80170C58();

    /* 0x000 */ UnkSceneActorB_80170C58 field_0x0[32];
    /* The previous and the current time of the actors' update. */
    /* 0x600 */ float field_0x600;
    /* 0x604 */ float field_0x604;
    /* 0x608 */ TPjsEventActionScene *field_0x608;

    /* Whether any actor is still loading (fn_8016FEC4). */
    bool fn_80172400();
    /* As UnkSceneTableA_80170C58::ReleaseActor.
     *
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * fn_80172468 stays a call in the destructor (USA (GUPE8P) 0x801724F0), and the North American
     * Xbox release checks the index against 32 (0x22C610). Revisit when a release with a copy turns
     * up. */
    void ReleaseActor(int index);
    /* Destroys the actors of the named records and empties the names. */
    void fn_80172468();
    void fn_80171FE0(float time);
    void fn_80172064(bool visible);
    /* Gives archive entry index to the actor its name belongs to: .DFF as its model (fn_80170730),
     * .MTN as a motion for the cut after "_CT" (fn_80170540), .BON (fn_801703EC). Returns false
     * for other kinds. */
    bool fn_80172248(TOneFile *archive, int index);
    /* Returns the record of the actor that fileName belongs to, creating the actor in the first
     * free record when none has its name; null when the table is full. */
    UnkSceneActorB_80170C58 *fn_801720D8(const char *fileName);
};
CHECK_SIZEOF(UnkSceneTableB_80170C58, 0x60C);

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
    /* The texture animation node the scene's actors attach to their main clumps (fn_8017066C); may
     * be null. */
    /* 0x1C58 */ UnkManagerNode_80013BC4 *field_0x1C58;
    /* 0x1C5C */ u8 field_0x1C5C[0x1C60 - 0x1C5C];
};
CHECK_SIZEOF(TPjsEventActionScene, 0x1C60);

/* The object that holds the running event (placeholder name after its accessor, USA (GUPE8P)
 * 0x801723E0; the class has no RTTI). It is 0xC to 0x10 bytes: the static object at 0x80580208 is
 * followed by another file's .bss at 0x80580218. */
class UnkObject_801723E0 : public Sonicteam::System::Singleton<UnkObject_801723E0> {
  public:
    /* The manager of the running event, or null (name and const inferred). The only copy is in
     * StageActionShowAction.cpp (USA (GUPE8P) 0x80348F40, Japan (GUPJ8P) 0x8034951C, PAL (GUPP8P)
     * 0x80349D48); the other callers expand the function with its null test. */
    TPjsEventActionManager *GetManager() const {
        return field_0x0 != 0 ? field_0x0 : 0;
    }

    /* Formats a message into a local buffer and drops it (USA 0x80174250; name inferred). The North
     * American Xbox release passes the buffer to its debug output, an empty function there
     * (0x226AA0, 0xE53B0). */
    void LogMessage(const char *format, ...);
    /* Calls RequestSkip for the manager, if there is one (USA 0x801742E0; name inferred). */
    void RequestSkip();
    /* Creates the manager for event eventId under the folder task, if there is one, and if eventId
     * maps to a movie bit records it as watched (USA 0x8017430C; name inferred). */
    void StartEvent(int eventId);
    /* Does nothing; StageManager::stageFinalize calls it (USA 0x801743B8). */
    void fn_801743B8();
    /* Creates the folder task on the Scene root, clears field_0x0 and sets field_0x8 to true;
     * StageManager::stageInitialize calls it (USA 0x801743BC; name inferred; see
     * Game/TPjsEventFolder.h). */
    void Initialize();

    /* StartEvent stores the manager it creates here. */
    /* 0x00 */ TPjsEventActionManager *field_0x0;
    /* The parent task StartEvent creates the manager under; no manager is created while null. */
    /* 0x04 */ Task *field_0x4;
    /* StartEvent sets it when the event's movie had not been watched before (meaning inferred). */
    /* 0x08 */ bool field_0x8;
};
/* Checks only the mapped prefix, not the object's size. */
CHECK_SIZEOF(UnkObject_801723E0, 0xC);

/* Whether eventId is below 1000 (meaning unknown; defined in Game/fn_80174234.cpp). */
extern "C" bool fn_80174234(int eventId);

#endif
