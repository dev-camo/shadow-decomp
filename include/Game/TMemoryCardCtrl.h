#ifndef GAME_TMEMORYCARDCTRL_H
#define GAME_TMEMORYCARDCTRL_H

#include "Game/Task.h"
#include "layout_check.h"
#include <dolphin/types.h>

class UnkCardImage_8029C00C;
class UnkMemoryCard_8029BCC8;
struct UnkObject_801E55E0;

/* TMemoryCardCtrl (class name from the RTTI name of its vtable, USA (GUPE8P) 0x805528D8): the
 * memory-card task that UnkObject_802E4908 owns. It runs one save-file operation at a time on the
 * card in slot A and stores its result for the save-cycle phases. Method names are placeholders;
 * the descriptions come from the bodies. */
class TMemoryCardCtrl : public Task {
  public:
    TMemoryCardCtrl(Task *parent);
    virtual ~TMemoryCardCtrl();
    /* Advances the card object, resets the slot states while its word at 0x8 is nonzero, and runs
     * one step of the current operation. */
    virtual void Update(float dt);

    /* Creates the image object with the banner, the first icon and the two texts.
     * Matching workaround: an inferred inline member of the source file (name inferred).
     * fn_80298D88 stays a call there (USA (GUPE8P) 0x802992A8 and 0x802998B8), as the compiler
     * leaves a function of this size only if it contains a call that could be expanded as well.
     * Revisit when a release with a copy turns up. */
    void CreateImage(const char *title, const char *comment);
    /* Replaces the image object with one for the current language's title and comment. */
    void fn_80298D88();
    /* Returns fn_8029BC20 of the object at 0x28. */
    int fn_80298E5C() const;
    /* Stores flag in the byte at 0x27C (meaning unknown). The save phase clears it in state 13
     * before falling through to state 14 and sets it in state 15 once the task has finished.
     * While it is set, operations 4 and 9 also require the loaded save counter to equal the
     * stored one. */
    void fn_80298E80(bool flag);
    /* Returns fn_8029BBDC of the object at 0x28 and the word at 0xD4. */
    bool fn_80298E88() const;
    /* Returns the word at 0xCC. */
    int fn_80298EB4() const;
    /* Returns whether the word at 0xBC is nonzero. */
    int fn_80298EBC() const;
    /* Returns the word at 0xC4 while the word at 0xBC is 0, otherwise 0. */
    int fn_80299950() const;
    /* The next six start an operation: while the word at 0xBC is 0 and fn_8029BC18 of the object
     * at 0x28 returns 0, each calls fn_80298ECC(this, operation, 0) and returns true; otherwise it
     * returns false. Operations 8, 7, 5, 1, 4 and 2 in address order. */
    bool fn_8029996C();
    bool fn_802999CC();
    bool fn_80299A2C();
    bool fn_80299A8C();
    bool fn_80299AEC();
    bool fn_80299B4C();

    /* Stores the state of a save slot. Matching workaround: an inferred inline member (name
     * inferred), like CreateImage: fn_80298ECC, which uses it, stays a call at all 23 places of its
     * own file (USA (GUPE8P) 0x80299074, for example). Revisit when a release with a copy turns
     * up. */
    void SetSlotState(int slot, int state) {
        field_0xD8[slot] = state;
    }

    /* Starts operation (0 ends the current one) with the slot index that operation 6 reads. */
    void fn_80298ECC(int operation, int slot);
    /* One step of each operation; step is the word at 0xC0. Operations 9, 8, 4, 3, 2, 7, 6, 5
     * and 1 in address order: check, delete, save, verify, load, format, read a slot, list and
     * create (names inferred from what each does with the card's requests and results). */
    void fn_80298F98(int step);
    void fn_802990AC(int step);
    void fn_80299130(int step);
    void fn_8029937C(int step);
    void fn_802994A0(int step);
    void fn_80299598(int step);
    void fn_80299618(int step);
    void fn_80299780(int step);
    void fn_8029986C(int step);

    /* 0x28 */ UnkMemoryCard_8029BCC8 *field_0x28;
    /* 0x2C */ UnkCardImage_8029C00C *field_0x2C;
    /* The file name of the operations, printed from field_0x26C. */
    /* 0x30 */ char field_0x30[0x80];
    /* The file buffer: the image block, then the save data (field_0xB8), field_0xD4 bytes. */
    /* 0x0B0 */ u8 *field_0xB0;
    /* Slot buffers that operation 6 reads into when non-null (never set in this file). */
    /* 0x0B4 */ u8 *field_0xB4;
    /* 0x0B8 */ UnkObject_801E55E0 *field_0xB8;
    /* The current operation, 0 when none runs. */
    /* 0x0BC */ int field_0xBC;
    /* The step of the current operation. */
    /* 0x0C0 */ int field_0xC0;
    /* The file count of the last listing. */
    /* 0x0C4 */ int field_0xC4;
    /* The slot index of operation 6. */
    /* 0x0C8 */ int field_0xC8;
    /* The result of the last operation: the card object's result, 8 when the stored digest does
     * not match, 11 when the save counter differs, 0 on success. */
    /* 0x0CC */ int field_0xCC;
    /* The image block's size rounded up to 32 bytes. */
    /* 0x0D0 */ u32 field_0xD0;
    /* The file size: the image block and the save data rounded up to 0x2000 bytes. */
    /* 0x0D4 */ u32 field_0xD4;
    /* Slot states: 2 when unknown, 0, 1 or 3 after operation 6 (0 when the card result is 9, 1
     * when the data is intact, 3 otherwise). */
    /* 0x0D8 */ int field_0xD8[100];
    /* 1 while the save operation writes, after its check read. */
    /* 0x268 */ u32 field_0x268;
    /* 0x26C */ const char *field_0x26C;
    /* The name passed to the listing. */
    /* 0x270 */ const char *field_0x270;
    /* The buffer operation 6 reads into. */
    /* 0x274 */ u8 *field_0x274;
    /* The save counter before the save operation replaced it. */
    /* 0x278 */ u32 field_0x278;
    /* 0x27C */ bool field_0x27C;
};
CHECK_SIZEOF(TMemoryCardCtrl, 0x280);

/* Check and write the MD5 digest that the first 16 bytes of the save data hold over the rest
 * (0x1F4C bytes). */
extern "C" bool fn_8029A078(UnkObject_801E55E0 *save);
extern "C" void fn_8029A104(UnkObject_801E55E0 *save);
/* Encrypts (encrypt 1) or decrypts (0) the save data in place in 8-byte blocks, leaving its last
 * 4 bytes; does nothing for a null save. */
extern "C" void fn_8029A164(UnkObject_801E55E0 *save, int encrypt);

#endif
