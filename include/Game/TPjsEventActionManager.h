#ifndef GAME_TPJSEVENTACTIONMANAGER_H
#define GAME_TPJSEVENTACTIONMANAGER_H

#include "Game/TPjsEventActionData.h"
#include "Game/Task.h"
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

#endif
