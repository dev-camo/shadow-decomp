#ifndef GAME_TPAUSEMANAGER_H
#define GAME_TPAUSEMANAGER_H

#include <dolphin/types.h>
#include "Game/HandleUser.h"
#include "Game/Task.h"
#include "layout_check.h"

/* The two selection words at 0x34 of TPauseManager (placeholder name). They are one record: the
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

/* TPauseManager (class name and bases from RTTI): the 0x58-byte task whose address fn_800BADE8
 * returns from a static pointer. fn_801E3F24, the only function that sets the pointer, allocates
 * it and runs its constructor (0x801E3FF4 in the USA release), which installs its vtable at 0x18
 * with HandleUser's part at 0x28. Only the word at 0x30, the record at 0x34 and the bytes at 0x3D
 * and 0x4D are mapped. */
class TPauseManager : public Task, public HandleUser {
  public:
    TPauseManager(Task *parent);
    virtual ~TPauseManager();
    virtual void Update(float dt);

    /* WarpHole's ManagerTask sets it to 0 while it takes a character's control; its destructor
     * sets it to 1, and its update does so when fn_802E5810 returns false. The SAVEPOINT gadget
     * sets it to 0 when it opens a SavePointSelectTask and to 1 in that task's cancel callback
     * (meaning unknown). folderPause opens while it is 2 or 3 and folderStoryRoute while it is
     * 4. */
    /* 0x30 */ s32 field_0x30;
    /* 0x34 */ UnkPair_800BADE8 field_0x34;
    /* 0x3C */ u8 field_0x3C[0x3D - 0x3C];
    /* When it is clear, folderPause hides the "restart" node of the pause text and places the
     * "resume" and "quit" nodes for two entries (meaning unknown). */
    /* 0x3D */ u8 field_0x3D;
    /* 0x3E */ u8 field_0x3E[0x4D - 0x3E];
    /* When its projects are loaded and the object exists, TGiPause's update sets it to 0 when the
     * update of its folderPause or its folderStoryRoute returns true, otherwise to 1; without
     * loaded projects the update only sets the task's finished flag and leaves it unchanged
     * (meaning unknown). */
    /* 0x4D */ u8 field_0x4D;
    /* 0x4E */ u8 field_0x4E[0x58 - 0x4E];
};
CHECK_SIZEOF(TPauseManager, 0x58);

/* The static pointer that fn_800BADE8 returns (placeholder name; 0x805EF9F4 in the USA release),
 * null until fn_801E3F24 creates the object. TGiPause's update reads it directly. */
extern TPauseManager *lbl_805EF9F4;

extern "C" {
TPauseManager *fn_800BADE8(void);
/* Clears byte 0x180A of the object fn_8003A840 returns and, when the byte at 0x4C is set, plays
 * sound 0xE001 through fn_801D560C and clears the byte (behaviour inferred from its body). */
void fn_801E2F28(TPauseManager *manager);
/* Stores 2 at 0x48, clears byte 0x84 of lbl_8057D6A0, calls fn_801D51EC with the sound manager
 * and clears byte 0xB5 of lbl_8057D6A0 (behaviour inferred from its body). */
void fn_801E2EDC(TPauseManager *manager);
}

#endif
