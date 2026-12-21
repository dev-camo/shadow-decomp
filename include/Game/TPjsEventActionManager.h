#ifndef GAME_TPJSEVENTACTIONMANAGER_H
#define GAME_TPJSEVENTACTIONMANAGER_H

#include "Game/Task.h"
#include "Game/UnkSnnLoader_8022873C.h"
#include "Game/PjsEventCen.h"
#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "layout_check.h"

/* TPjsEventActionData (class name from RTTI): a base class of TPjsEventActionManager. The manager's
 * RTTI base list gives it offset 0, the same as Task, so it has no data members and no virtual
 * functions; its member functions are unknown. TPjsEventActionScene's RTTI base list (USA
 * 0x8052BA10) also names it at offset 0, so that class, which has no source yet, derives from
 * this one too. */
class TPjsEventActionData {};
/* An empty class has size 1 on its own; as a base of the manager it takes no room. */
CHECK_SIZEOF(TPjsEventActionData, 0x1);

/* TPjsEventActionManager (class name from RTTI): the 0x90-byte task that fn_8017430C creates
 * (USA 0x80174330-0x80174350). Its RTTI base list names Task and then TPjsEventActionData, both at
 * offset 0, which is what the compiler writes when the empty class is the first base and Task the
 * second. Its vtable (USA 0x8052BA7C) has Task's two slots; its constructor is at USA
 * 0x80173B10. */
class TPjsEventActionManager : public TPjsEventActionData, public Task {
  public:
    /* Starts event eventId under parent: lists its scenes, queues its script, starts the frame
     * effects and registers the task as "EventManager". */
    TPjsEventActionManager(Task *parent, int eventId);
    static const char *s_name;
    /* Steps the event: the skip check, scene loading and switching, the song and the end. */
    void Update();
    virtual ~TPjsEventActionManager();
    virtual void Update(float dt);

    /* Event state polled by StageAction::GoalAction (5 = ready/playing; meaning inferred). */
    /* 0x28 */ s32 field_0x28;
    /* The scene slot (0 or 1) in use; fn_80172F80 returns the other one. */
    /* 0x2C */ s32 field_0x2C;
    /* Cleared by fn_80173908 (meaning unknown). */
    /* 0x30 */ float field_0x30;
    /* Set by fn_801738C4 when lbl_8057D6A0.field_0xCC.field_0x5 is set; StageTriggerEventTask's
     * Update starts its fade only while it is clear (meaning unknown). */
    /* 0x34 */ bool field_0x34;
    /* 0x35 */ u8 field_0x35[0x38 - 0x35];
    /* lbl_8057D6A0.field_0xC.field_0x4 when the manager started, put back when it ends. */
    /* 0x38 */ s32 field_0x38;
    /* 0x3C */ u8 field_0x3C[0x40 - 0x3C];
    /* Frame countdown used by states 1 and 2 of Update. */
    /* 0x40 */ s32 field_0x40;
    /* Cleared by the constructor (meaning unknown). */
    /* 0x44 */ s32 field_0x44;
    /* Frames state 3 has waited for the song to start. */
    /* 0x48 */ s32 field_0x48;
    /* Player index (0 or 1) stored by StageAction::ShowAction (meaning inferred). */
    /* 0x4C */ s32 field_0x4C;
    /* Cleared by the constructor; when set, the destructor leaves the sound alone while
     * lbl_8057D6A0.field_0xCC.field_0x58 is set (meaning unknown). */
    /* 0x50 */ bool field_0x50;
    /* 0x51 */ u8 field_0x51[0x54 - 0x51];
    /* The letters (0 = A) of the event's scene files that exist, in order; field_0x84 counts them. */
    /* 0x54 */ s32 field_0x54[12];
    /* 0x84 */ s32 field_0x84;
    /* Cleared by fn_80173908 (meaning unknown). */
    /* 0x88 */ s32 field_0x88;
    /* 0x8C */ u8 field_0x8C[0x90 - 0x8C];
};
CHECK_SIZEOF(TPjsEventActionManager, 0x90);

struct UnkManagerNode_80013BC4;
struct UnkCameraMotion_80012510;
struct RwTexDictionary;
class UnkFile_8004CFB0;
class UnkActor_80170A9C;

class TPjsEventActionScene;

/* Records of a scene's two kinds of actor tables (placeholder names). */
struct UnkSceneActorA_80170C58 {
    /* The actor's name; empty for a free record (fn_801726A0). */
    /* 0x00 */ char field_0x0[0x2C];
    /* The index of the actor's model in lbl_804C39E0, or -1. */
    /* 0x2C */ s32 field_0x2C;
    /* The face part tag of lbl_8052BA58 the name contains (1 to 3), or 0; parts update after
     * the other actors (fn_80172560). */
    /* 0x30 */ s32 field_0x30;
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
    /* fn_80171124 reports the scene ready while it is set (meaning inferred). */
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
    /* Truncates the time to a whole frame and applies the camera motion at it with offset (inferred
     * inline helper, name inferred; see fn_80171BA0). */
    void ApplyMotion(const Fn8040Vector3 &offset) {
        field_0x8 = static_cast<int>(field_0x8);
        fn_80010010(field_0x0, field_0x8, &offset);
    }
    /* Releases the camera request, the camera mode and the loaded file, if any. */
    void fn_80171ECC();
    /* When archive entry index is a .SNB file, keeps its name, requests it (fn_80171B54) and
     * returns true. */
    bool fn_80171DEC(UnkFile_8004CFB0 *archive, int index);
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
    /* Destroys the actors of the named records and empties the names. */
    void fn_80172C98();
    void fn_80172560(float time);
    void fn_8017262C(bool visible);
    /* Gives archive entry index to the actor its name belongs to: .DFF as its model, with the
     * world index and opacity of its event model (fn_80170730), .MTN as a motion of the CLONE part
     * for the slot after "_CT" (fn_80170540), .BON (fn_801703EC), .DMA (fn_8017061C). Returns
     * false for other kinds. */
    bool fn_801729F0(UnkFile_8004CFB0 *archive, int index);
    /* Returns the record of the actor that fileName belongs to, creating the actor in the first
     * free record when none has its name; null when the table is full. */
    UnkSceneActorA_80170C58 *fn_801726A0(const char *fileName);
    /* The index (1 to 3) of the face part tag of lbl_8052BA58 that name contains (also without
     * its pack prefix), or 0. */
    int fn_80172D90(const char *name);
    /* The two-digit number after "CLONE" in name up to its first '.', or 0 without the tag. */
    int fn_80172868(const char *name);
    /* The actor of a record other than record with record's event model that is not a face part,
     * or null (inferred inline helper, name inferred; fn_80172930 tests record for null). */
    UnkActor_80170A9C *FindModelActor(const UnkSceneActorA_80170C58 *record) {
        if (record != 0) {
            for (int i = 0; i < 64; i++) {
                const UnkSceneActorA_80170C58 *other = &field_0x0[i];
                if (other->field_0x0[0] != 0 && other != record &&
                    record->field_0x2C == other->field_0x2C && other->field_0x30 == 0) {
                    return other->field_0x34;
                }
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
    /* Destroys the actors of the named records and empties the names. */
    void fn_80172468();
    void fn_80171FE0(float time);
    void fn_80172064(bool visible);
    /* Gives archive entry index to the actor its name belongs to: .DFF as its model (fn_80170730),
     * .MTN as a motion for the slot after "_CT" (fn_80170540), .BON (fn_801703EC). Returns false
     * for other kinds. */
    bool fn_80172248(UnkFile_8004CFB0 *archive, int index);
    /* Returns the record of the actor that fileName belongs to, creating the actor in the first
     * free record when none has its name; null when the table is full. */
    UnkSceneActorB_80170C58 *fn_801720D8(const char *fileName);
};
CHECK_SIZEOF(UnkSceneTableB_80170C58, 0x60C);

/* TPjsEventActionScene (class name from RTTI; vtable at USA 0x8052BA24): a 0x1C60-byte task that
 * plays one scene of an event. Its constructor is at USA 0x80171A68. */
class TPjsEventActionScene : public TPjsEventActionData, public Task {
  public:
    /* Scene number scene of the running event (0 is scene A) under parent; loading starts at
     * state 1. */
    TPjsEventActionScene(Task *parent, int scene);
    /* Releases the parts, the scene's loading and the effect nodes. */
    virtual ~TPjsEventActionScene();

    static const char *s_name;
    /* Whether name has the extension .ADB, .CEN, .SNN, .SNB or .TXD (HasExtension); they read
     * nothing of the scene. */
    bool fn_80170DF8(const char *name);
    bool fn_80170E5C(const char *name);
    bool fn_80170EC4(const char *name);
    bool fn_80170F2C(const char *name);
    bool fn_80170F94(const char *name);
    /* Advances the scene's loading by its load state: 1 opens the archive (fn_801717BC), 3 and 5
     * request its entries, 6 waits for every part and then sets 7 (ready) and the end time
     * (behaviour from its body). */
    void fn_80170FF8();
    /* Task::Update override (slot 3 of the vtable): per-frame update by dt frames. While loading
     * it runs fn_80170FF8; once ready (and unless field_0x68 is set) it advances the event time and
     * updates every part of the scene. */
    virtual void Update(float dt);
    /* At state 1, allocates a buffer for the scene's archive and starts reading it (fn_801716E0
     * is called when the read ends); returns false while the allocation fails (up to 30 tries,
     * then it allocates from the other heap). */
    bool fn_801717BC();
    /* At state 3, requests the archive's .TXD entries (fn_80171580) and .ADB entries
     * (fn_80171544) and sets state 4, or 5 without a .TXD entry; otherwise sets state 8 and
     * returns false. */
    bool fn_801715C8();
    /* Hides the scene and releases its effect node, texture dictionary and archive. */
    void fn_801716EC();
    /* Once the archive is open (state 5), requests every entry from index 2 on from the part
     * that loads its kind and sets state 6; otherwise sets state 8 and returns false. */
    bool fn_80171378();
    /* The scene number (a letter code) the manager compares with its list. */
    /* 0x28 */ s32 field_0x28;
    /* Frame values: 0x2C is set from the manager's running frame when the scene starts, 0x30 is
     * added to it when the scene ends, and Update ends the scene when 0x30 - 0x34 - 0x2C drops
     * below 50 (meanings inferred). */
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ float field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* 0x3C */ float field_0x3C;
    /* The archive path, event\eventNNNN_sceneX.one (fn_801717BC). */
    /* 0x40 */ char field_0x40[0x20];
    /* Load state; Update waits for 7 (ready) and drops the scene at 8 (meanings inferred). */
    /* 0x60 */ s32 field_0x60;
    /* The event archive while it is open; released once it has no pending reads. */
    /* 0x64 */ UnkFile_8004CFB0 *field_0x64;
    /* Set and cleared by fn_80172F48 (meaning unknown). */
    /* 0x68 */ bool field_0x68;
    /* The visibility fn_801712F4 last applied. */
    /* 0x69 */ bool field_0x69;
    /* 0x6A */ u8 field_0x6A[0x6C - 0x6A];
    /* The archive buffer size: the larger of this scene's and the next scene's archive, rounded
     * up to 32 bytes, kept across retries. */
    /* 0x6C */ s32 field_0x6C;
    /* The number of failed buffer allocations. */
    /* 0x70 */ s32 field_0x70;
    /* The scene's texture dictionary (fn_80171580). */
    /* 0x74 */ RwTexDictionary *field_0x74;
    /* 0x78 */ UnkCenFile_80329514 field_0x78;
    /* 0x180 */ UnkSceneTrack_80171B38 field_0x180;
    /* 0x1E0 */ UnkSnnLoader_8022873C field_0x1E0;
    /* The actor tables (fn_80170C58 reads the actors of the first two). */
    /* 0x234 */ UnkSceneTableA_80170C58 field_0x234;
    /* 0x1040 */ UnkSceneTableB_80170C58 field_0x1040;
    /* 0x164C */ UnkSceneTableB_80170C58 field_0x164C;
    /* The node the scene's actors attach their main clumps' effects to (fn_8017066C); may be
     * null. */
    /* 0x1C58 */ UnkManagerNode_80013BC4 *field_0x1C58;
    /* 0x1C5C */ u8 field_0x1C5C[0x1C60 - 0x1C5C];
};
CHECK_SIZEOF(TPjsEventActionScene, 0x1C60);

/* The two scene slots (USA 0x805EF2AC in .sbss; defined in Game/fn_80172560.cpp). */
extern TPjsEventActionScene *lbl_805EF2AC[2];

/* Event state defined in Game/fn_80172560.cpp (placeholder names; USA .sbss): set while a manager
 * is running, and whether the event number is below 950 (meanings inferred). */
extern bool lbl_805EF2B5;
extern bool lbl_805EF2BC;

/* The object that fn_801723E0 returns (placeholder name; USA 0x80580208 in .bss). Its size is
 * unknown. */
class UnkObject_801723E0 {
  public:
    /* fn_8017430C stores the manager it creates here. */
    /* 0x00 */ TPjsEventActionManager *field_0x0;
    /* The parent task fn_8017430C creates the manager under; no manager is created while null. */
    /* 0x04 */ Task *field_0x4;
    /* fn_8017430C sets it when the event's movie had not been watched before (meaning inferred). */
    /* 0x08 */ bool field_0x8;
};
/* Checks only the mapped prefix, not the object's size. */
CHECK_SIZEOF(UnkObject_801723E0, 0xC);

/* The object fn_801723E0 returns and the pointer it caches (placeholder names; USA 0x80580208
 * in .bss and 0x805EF294 in .sbss). They lie in the scene file's data, while fn_801723E0 itself is
 * in the second actor table's file. */
extern UnkObject_801723E0 lbl_80580208;
extern UnkObject_801723E0 *lbl_805EF294;

/* Set while the event's frame value is being reset (meaning unknown; placeholder name; USA
 * 0x805EF2B4 in .sbss, defined in Game/fn_80172560.cpp). */
extern u8 lbl_805EF2B4;

/* Returns obj's manager (name inferred; same body as the out-of-line copy fn_80348F40 in
 * Game/StageActionShowAction.cpp, USA (GUPE8P) 0x80348F40, Japan (GUPJ8P) 0x8034951C, PAL (GUPP8P)
 * 0x80349D48). StageAction::GoalAction, StageTriggerEventTask::Update and fn_80328DDC in
 * Game/TPjsEventActionFade.cpp expand this null-checked read in line; a plain member read does not
 * produce that branch. */
inline TPjsEventActionManager *GetEventActionManager(UnkObject_801723E0 *obj) {
    return obj->field_0x0 != 0 ? obj->field_0x0 : 0;
}

extern "C" {
/* Returns the address of the object at USA 0x80580208, which it stores in a static pointer on the
 * first call (behaviour inferred from its body). */
UnkObject_801723E0 *fn_801723E0(void);
/* Formats a debug message and discards it (Game/TPjsEventActionManager.cpp). */
void fn_80174250(UnkObject_801723E0 *obj, const char *format, ...);
/* Allocates and starts a TPjsEventActionManager for eventId on obj->field_0x4 when non-null,
 * storing the created manager in obj->field_0x0 (USA 0x8017430C; requires obj to be non-null). */
void fn_8017430C(UnkObject_801723E0 *obj, int eventId);
/* Does nothing (USA 0x801743B8; empty body; the parameter follows the StageManager teardown,
 * which passes fn_801723E0's result). */
void fn_801743B8(UnkObject_801723E0 *obj);
/* Creates a TPjsEventFolder under task layer 3 and keeps it at 0x4 of obj (USA 0x801743BC;
 * see Game/TPjsEventFolder.h). */
void fn_801743BC(UnkObject_801723E0 *obj);
/* Stops/clears the active TPjsEventActionManager on obj (USA 0x801742E0; requires obj non-null). */
void fn_801742E0(UnkObject_801723E0 *obj);
/* Sets pause/hold state on a TPjsEventActionManager (USA 0x80172F48; requires manager non-null). */
void fn_80172F48(TPjsEventActionManager *manager, bool arg1);
/* Clears the event's shared state (in the scene code; behaviour from its body). */
void fn_80172EE8(TPjsEventActionManager *manager);
/* Resets the manager's slots and state, then lists which of the scene files A to L of the current
 * event (lbl_805EF2A0) exist; with none, sets field_0x28 to 8 (behaviour from the body). */
void fn_80173908(TPjsEventActionManager *manager);
/* Whether eventId is below 1000 (meaning unknown). */
bool fn_80174234(int eventId);
/* Scene functions in the scene code (behaviour from the calls in Update; names unknown). */
bool fn_80171124(TPjsEventActionScene *scene);
/* Shows or hides the scene's actor tables when visible changes; the third table only follows
 * while field_0x3C is not negative (behaviour from its body). */
void fn_801712F4(TPjsEventActionScene *scene, bool visible);
/* Event state defined in Game/fn_80172560.cpp (placeholder name; USA .sbss): a frame value that
 * Update clears when the first scene is ready. */
extern float lbl_805EF2A8;

/* For every actor of the scene that has a frame with id frameId, starts effect effectId at the
 * frame's matrix when start is set (behaviour from its body; the effect handle is dropped). */
void fn_80170C58(TPjsEventActionScene *scene, int frameId, bool start, int effectId);
/* Releases every pack that UnkPackList_801702E4 registered; manager is not read. */
void fn_801738E4(TPjsEventActionManager *manager);
/* Sets manager->field_0x34 when lbl_8057D6A0.field_0xCC.field_0x5 is set. */
void fn_801738C4(TPjsEventActionManager *manager);
/* Returns the scene slot other than manager->field_0x2C. */
int fn_80172F80(TPjsEventActionManager *manager);
/* Creates a scene for eventId in slot (the other slot when slot is negative) unless the slot is
 * taken, and returns whether it did. */
bool fn_80172F9C(TPjsEventActionManager *manager, int eventId, int slot);
/* Calls UnkManager_80044254::FadeIn on the fade with value and arg2. The float and the integer
 * arrive in different registers, so the code does not show which parameter comes first. */
void fn_80173834(float value, int arg2);
/* Calls UnkManager_80044254::FadeOut on the fade with value, arg2 and arg3. As for fn_80173834, the
 * code does not show where the float stands among the parameters. */
void fn_80173878(float value, int arg2, int arg3);
}

#endif
