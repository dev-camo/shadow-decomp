#ifndef GAME_TPAUSEMANAGER_H
#define GAME_TPAUSEMANAGER_H

#include <dolphin/types.h>
#include "Game/HandleUser.h"
#include "Game/Task.h"
#include "layout_check.h"

/* The two selection words of the pause menu (placeholder name). They are one record: the
 * constructors of folderPause and folderStoryRoute copy it whole, loading both words before storing
 * either. The array member is inferred. */
struct UnkPair_800BADE8 {
    /* [0]: folderPause compares it with its own copy to play the arrow motions, switches on its
     * values 0, 1 and 2 for the selection motions of the dark, normal and hero icons, and uses
     * it as the index of the entry in UnkRecord_80176C3C::field_0x1C and as the second number
     * for fn_80049BC0. [1]: folderPause switches on its values 0, 1 and 2 for the "Resume",
     * "Restart" and "Quit" motions of the pause text (meanings unknown). */
    /* 0x0 */ s32 field_0x0[2];
};
CHECK_SIZEOF(UnkPair_800BADE8, 0x8);

/* The status of the pause menu (placeholder name; member names inferred). TPauseManager holds it,
 * and folderPause and folderStoryRoute keep a copy of the one they last acted on. Their
 * constructors copy the whole record: that assignment is an implicit inline function, which is why
 * TPauseManager::Instance stays a call there. */
struct UnkPauseStatus_800BADE8 {
    /* The state that TPauseManager's Update switches on (it handles 0 to 9; other values only reach
     * the per-frame resets). 0: calls fn_801E2E88 when the byte at 0x805EF9F0 is set; 1: opens the
     * pause menu for the pad fn_801E3A28 returns; 2 and 3: the pause menu of the first or second
     * pad (fn_801E3404); 4: back to 2 when fn_801E3260 returns true; 5 and 6: act on fn_801E31E8
     * and fn_801E3120; 7: calls fn_801E2E30 when the byte at 0x805EF9F0 is set, otherwise
     * fn_801E30C4; 8: stores 1 in field_0x48 and goes to 7; 9: once fn_803560C8 returns false for
     * set 1 and the pad in field_0x50, calls fn_801E2EDC, goes to 1 and requests action 3.
     * folderPause opens while it is 2 or 3 and folderStoryRoute while it is 4. */
    /* 0x0 */ s32 state;
    /* 0x4 */ UnkPair_800BADE8 selections;
};
CHECK_SIZEOF(UnkPauseStatus_800BADE8, 0xC);

/* TPauseManager (class name and bases from RTTI): the 0x58-byte task that opens and runs the pause
 * menu. fn_801E3F24, the only function that sets s_instance, allocates it and runs its constructor
 * (0x801E3FF4 in USA (GUPE8P)), which installs its vtable at 0x18 with HandleUser's part at
 * 0x28. Update (0x801E3BBC) runs the state machine of m_status.state. Member names are
 * placeholders; their meanings are inferred from the code that uses them. */
class TPauseManager : public Task, public HandleUser {
  public:
    TPauseManager(Task *parent);
    virtual ~TPauseManager();
    virtual void Update(float dt);

    /* The manager, or null until fn_801E3F24 has created it (name inferred). It is an inline
     * function: the GameCube releases have its one copy behind folderPause's constructor
     * (0x800BADE8 in USA (GUPE8P)), the PS2 release (SLUS-21261) behind fn_801E1EB8 of
     * GameSystem.cpp (0x2CC9A0). */
    static TPauseManager *Instance() {
        return s_instance;
    }

    /* Disable ends the pause and leaves state 0, in which no pad opens the menu; Enable goes to
     * state 1, which waits for one (names of both inferred). The manager's own constructor calls
     * the copy of Disable at 0x801E4094. The other files, which do not see the bodies of
     * fn_801E2F28 and fn_801E2EDC, have its three steps in place.
     *
     * Matching workaround: Enable is inferred, because no release has a copy. At six places,
     * SavePoint::OnCancel (USA (GUPE8P) 0x8011764C) and StageManager::UnkSlot1 (0x801786E8) among
     * them, Instance stays a call in front of the store of state 1. The compiler leaves it there
     * when the whole statement is one inline call, as with Disable. Revisit when a release with a
     * copy turns up. */
    void Disable() {
        fn_801E2F28();
        fn_801E2EDC();
        m_status.state = 0;
    }
    void Enable() {
        m_status.state = 1;
    }

    /* The methods below have placeholder names. That they are members is shown by the North
     * American Xbox release, which passes the manager in ecx (to fn_801E3EC4 at 0x5A1E0 and
     * fn_801E2F88 at 0x5A990, for example). The descriptions come from their bodies. */

    /* Creates the manager under the task of layer 0 unless it exists. */
    static void fn_801E3F24();
    /* Called by state 7: clears byte 0x84 of lbl_8057D6A0, goes to state 1, stores 2 in
     * field_0x48, passes lbl_8057D6A0's record at 0xA8 and false to fn_80203970 and requests action
     * 3. */
    void fn_801E2E30();
    /* Called by state 0: sets byte 0x84 of lbl_8057D6A0, goes to state 7, stores 1 in field_0x48,
     * passes the record at 0xA8 and true to fn_80203970 and requests action 5. */
    void fn_801E2E88();
    /* Stores 2 in field_0x48, clears byte 0x84 of lbl_8057D6A0, calls fn_801D51EC with the sound
     * manager and clears byte 0xB5 of lbl_8057D6A0. */
    void fn_801E2EDC();
    /* Clears byte 0x180A of UnkManager_8003A840 and, when field_0x4C is set, plays sound 0xE001
     * through fn_801D560C and clears field_0x4C. */
    void fn_801E2F28();
    /* Opens the pause menu: sets or clears field_0x3D, sets the two selections, calls fn_801FABE4,
     * sets the task system's flag, the bytes 0x84 and 0xB5 of lbl_8057D6A0 and 0x180A of
     * UnkManager_8003A840, starts the sound timer, calls fn_801D520C with the sound manager, sets
     * field_0x4C and requests action 5. */
    void fn_801E2F88();
    /* Stores 2 in field_0x48 and goes to state 8 when fn_8040D4AC returns an object for index 0 of
     * fn_80177D1C's manager and that object's halfword at 0x2 is 0x47. */
    void fn_801E30C4();
    /* Asks fn_802E58B4 about id 0x14 for the pad in field_0x50. For the answer 2 it stores 2 in the
     * word at 0x10 of UnkManager_80074470, requests action 10 (after copying a word into
     * UnkObject_800BB74C) when the byte at 0x125 of lbl_8057D6A0 is set and action 0x10 otherwise,
     * and returns 1; it returns 2 for the answer 1 and 0 otherwise. */
    int fn_801E3120();
    /* Asks fn_802E58B4 about id 0x13 for the pad in field_0x50: requests action 7 and returns 1 for
     * the answer 2, returns 2 for the answer 1 and 0 otherwise. */
    int fn_801E31E8();
    /* True when field_0x4D is set and bit 0x10 of the word at 0x8 of the first pad's element is
     * set. */
    bool fn_801E3260();
    /* Unless the byte at 0x125 of lbl_8057D6A0 is set, reads field_0x48 of the stage record
     * FindRecord returns for -1; when that field is positive, calls fn_801FABE4 and then passes the
     * field and the selected mission icon to fn_801FAF00. */
    void fn_801E32C4();
    /* Acts on the selected pause text entry (the second selection word): returns 1 for entry 0 and
     * 3 for entry 1; for entry 2 it does what fn_801E3120 does for the answer 2 and returns 4;
     * other values return 1. */
    int fn_801E333C() const;
    /* One frame of the pause menu for the pad of state 2 or 3: moves the selections and returns 0
     * to stay, 2 to go to state 4, or fn_801E333C's result (1, 3 or 4) for a confirmed entry. */
    int fn_801E3404();
    /* Returns -1 unless the word at 0x8 of UnkManager_80074470 is 3, its word at 0xC is 0,
     * fn_80044E10 returns STATE_CLEAR and the state is not 0. Then it returns 0 when field_0x4D is
     * set and bit 0x400 of the first pad's word at 0x8 is set, 1 when the byte at 0xB2 of
     * lbl_8057D6A0 and field_0x4D are set and that bit of the second pad's word is set, otherwise
     * field_0x54 when it is not negative, or -1. */
    int fn_801E3A28();
    /* Under the same conditions as fn_801E3A28's first checks, stores in field_0x54 1 when pad
     * equals the second pad's index (word 1 of UnkObject_80051734's field_0x11C) and 0
     * otherwise. */
    void fn_801E3B40(u32 pad);
    /* Sets the task system's flag (UnkTaskManager_8001C4F8::Pause) when field_0x48 is 1, clears it
     * (UnkTaskManager_8001C4F8::Resume) when it is 2, and stores 0 in field_0x48. */
    void fn_801E3EC4();

    /* 0x30 */ UnkPauseStatus_800BADE8 m_status;
    /* While it is set, Update skips the state machine and the per-frame resets after it; the
     * constructor clears it and nothing in this file sets it. */
    /* 0x3C */ u8 field_0x3C;
    /* fn_801E2F88 sets it when the byte at 0xB2 of lbl_8057D6A0 is clear and fn_8016EF84 returns a
     * positive value for the address of the word at 0x20 of entry 0 of UnkManager_80079808, and
     * clears it otherwise. While it is clear, fn_801E3404 skips entry 1 of the pause text, and
     * folderPause hides the "restart" node of the pause text and places the "resume" and "quit"
     * nodes for two entries. */
    /* 0x3D */ u8 field_0x3D;
    /* fn_801E2F88 clears it; Update plays sound 0xE000 and sets it once field_0x40 has counted down
     * to 0 or less. */
    /* 0x3E */ u8 field_0x3E;
    /* The time left before that sound: fn_801E2F88 stores 0.2 and Update subtracts dt while
     * field_0x3E is clear. */
    /* 0x40 */ float field_0x40;
    /* The constructor stores 0 and -1 in these halfwords; nothing in this file reads them. */
    /* 0x44 */ u16 field_0x44;
    /* 0x46 */ s16 field_0x46;
    /* A request for fn_801E3EC4, which sets the task system's flag for 1, clears it for 2 and then
     * stores 0. fn_801E2E88 and state 8 store 1; fn_801E2E30, fn_801E2EDC and fn_801E30C4 store
     * 2. */
    /* 0x48 */ s32 field_0x48;
    /* fn_801E2F88 sets it; fn_801E2F28 plays sound 0xE001 when it is set and clears it. */
    /* 0x4C */ u8 field_0x4C;
    /* The constructor sets it. When its projects are loaded and the object exists, TGiPause's
     * update sets it to 0 when the update of its folderPause or its folderStoryRoute returns true,
     * otherwise to 1; without loaded projects the update only sets the task's finished flag and
     * leaves it unchanged. fn_801E3404, fn_801E3A28 and fn_801E3260 read input only while it is
     * set. */
    /* 0x4D */ u8 field_0x4D;
    /* The pad index (an element index of UnkObject_80051734) of the menu: Update copies word 0 or
     * 1 of that object's field_0x11C here in states 2 and 3. */
    /* 0x50 */ u32 field_0x50;
    /* fn_801E3B40 stores 1 or 0 here; fn_801E3A28 returns it when it is not negative, and Update
     * stores -1 at the end of each frame it runs the state machine. */
    /* 0x54 */ s32 field_0x54;

    static TPauseManager *s_instance;
};
CHECK_SIZEOF(TPauseManager, 0x58);

#endif
