#ifndef GAME_UNKMEMORYCARD_8029BCC8_H
#define GAME_UNKMEMORYCARD_8029BCC8_H

#include "layout_check.h"
#include <dolphin/card.h>
#include <dolphin/types.h>
#include <cstdint>

class UnkCardImage_8029C00C;

/* The card work area and the file the access object works on (placeholder name; it has no
 * out-of-line functions, and the access object's constructor builds it inline). */
struct UnkMemoryCardFile_8029BCC8 {
    UnkMemoryCardFile_8029BCC8() {
        workAreaBuffer = new u8[CARD_WORKAREA_SIZE + 32];
        workArea =
            reinterpret_cast<void *>((std::uintptr_t(workAreaBuffer) + 31) & ~std::uintptr_t(31));
        for (int i = 0; i < CARD_FILENAME_MAX; i++) {
            fileName[i] = 0;
        }
        fileNo = 0;
        field_0xAC = 0;
        field_0xB0 = 0;
    }
    ~UnkMemoryCardFile_8029BCC8() {
        if (workAreaBuffer != NULL) {
            delete[] workAreaBuffer;
        }
    }

    /* 0x00 */ void *workArea;
    /* 0x04 */ u8 *workAreaBuffer;
    /* 0x08 */ char fileName[CARD_FILENAME_MAX];
    /* 0x28 */ CARDFileInfo fileInfo;
    /* 0x3C */ s32 fileNo;
    /* 0x40 */ CARDStat stat;
    /* The number of matching files the listing found. */
    /* 0x0AC */ int field_0xAC;
    /* The next directory entry the listing reads. */
    /* 0x0B0 */ s32 field_0xB0;
    /* 0x0B4 */ char company[2];
    /* 0x0B6 */ char gameName[4];
};
CHECK_SIZEOF(UnkMemoryCardFile_8029BCC8, 0xBC);

/* The memory-card access object that TMemoryCardCtrl owns (placeholder name after its constructor
 * at USA (GUPE8P) 0x8029BCC8; the class has no virtual functions, so no RTTI name). It runs one
 * asynchronous card request at a time through the SDK's CARD functions, as a sequence of states:
 * 3 mounts the card, 4 checks it, 5 opens the file, 6 reads its status, 7 formats the card,
 * 8 creates the file, 9 deletes it, 10 reads it, 11 writes it, 12 reads the free space, 13 writes
 * the file status and 14 lists the game's files. States 0 to 2 only probe the card. Each state
 * has a start function, which begins the SDK call, and a step function, which waits for its
 * result and moves to the next state or ends the request. */
class UnkMemoryCard_8029BCC8 {
  public:
    /* Allocates the object for card channel 0 or 1 and returns it, or null for another channel
     * or when the allocation fails. */
    static UnkMemoryCard_8029BCC8 *fn_8029BDB4(int channel);
    /* Clamps channel to 0 or 1. */
    UnkMemoryCard_8029BCC8(int channel);
    /* Unmounts the card and closes the file when they are open, then frees the work area. */
    ~UnkMemoryCard_8029BCC8();

    /* Copies the 2-byte company code and the 4-byte game code that the file must carry. */
    void fn_8029A228(const char *company, const char *game);
    /* Advances the running operation; called once per frame. Returns the word at 0x14, which is
     * set while a request runs. */
    int fn_8029B680();
    /* Each of the next seven starts request kind 7, 6, 5, 4, 3, 2 or 1 (in this order) through
     * fn_8029BB78, copying name for the five that take one. After the mount and the check, kind 1
     * formats the card, 2 creates the file, 3 deletes it, 4 reads it and 5 writes it (both after
     * opening it and reading its status), 6 reads the free space and 7 lists the game's files
     * whose names contain name. Each returns whether the request started. fn_8029B93C does not
     * read its image argument. */
    bool fn_8029B868();
    bool fn_8029B8BC(const char *name);
    bool fn_8029B93C(const char *name, u32 size, void *buffer, UnkCardImage_8029C00C *image);
    bool fn_8029B9B8(const char *name, u32 size, void *buffer);
    bool fn_8029BA34(const char *name);
    bool fn_8029BAA0(const char *name, u32 size, void *buffer, UnkCardImage_8029C00C *image);
    bool fn_8029BB24();
    /* Returns whether the card has at least size free bytes and a free file entry. */
    bool fn_8029BBDC(int size);
    /* Returns the number of the game's files the last listing found. */
    int fn_8029BC04();
    /* Returns the result of the last operation (the word at 0x1C; 0 is success). */
    int fn_8029BC10();
    /* Returns whether an operation is running (the word at 0x14). */
    int fn_8029BC18();
    /* Returns the card state from the last probe (the word at 0x8): 0 when a card is present,
     * 3 when there is none, 4 for another device and 2 otherwise. */
    int fn_8029BC20();

  private:
    /* Probes the card until the SDK is no longer busy and returns the result. Matching workaround:
     * an inferred inline member (name inferred), of which no copy is known (the other consoles'
     * releases do not have this code). The twelve start functions begin with these statements, and
     * all of them stay calls in fn_8029B798 (USA (GUPE8P) 0x8029B7C8 to 0x8029B84C), down to the
     * 0x48 bytes of fn_8029A39C, which the compiler does to functions of that size only when they
     * contain a call that could be expanded as well. Revisit when a release with a
     * copy turns up. */
    s32 Probe() {
        s32 result;
        s32 memSize;
        s32 sectorSize;

        do {
            result = CARDProbeEx(channel, &memSize, &sectorSize);
        } while (result == CARD_RESULT_BUSY);
        return result;
    }
    /* State 14 step: reads the status of each directory entry and counts the files with the
     * game's company and game codes whose names contain the requested name. */
    void fn_8029A278();
    /* State 14 start. */
    bool fn_8029A39C();
    /* State 13 step. */
    void fn_8029A3E4();
    /* State 13 start: writes the file status. */
    bool fn_8029A468();
    /* State 12 step: stores the free bytes and file entries. */
    void fn_8029A4DC();
    /* State 12 start. */
    bool fn_8029A578();
    /* State 11 step: after creating the file, fills its status from the image and goes to
     * state 13. */
    void fn_8029A5C0();
    /* State 11 start: writes the buffer to the file. */
    bool fn_8029A728();
    /* State 10 step. */
    void fn_8029A7A0();
    /* State 10 start: reads the file into the buffer. */
    bool fn_8029A824();
    /* State 9 step. */
    void fn_8029A89C();
    /* State 9 start: deletes the file. */
    bool fn_8029A920();
    /* State 8 step: goes on to state 6 with the new file open. */
    void fn_8029A990();
    /* State 8 start: creates the file. */
    bool fn_8029AA70();
    /* State 7 step. */
    void fn_8029AAE8();
    /* State 7 start: formats the card. */
    bool fn_8029AB6C();
    /* State 6 step: goes on to state 10 or 11. */
    void fn_8029ABD4();
    /* State 6 start: reads the file status. */
    bool fn_8029AD00();
    /* State 5 step: goes on to state 6. */
    void fn_8029AD94();
    /* State 5 start: opens the file. */
    bool fn_8029AE7C();
    /* State 4 step: goes on to the state of the request kind. */
    void fn_8029AF10();
    /* State 4 start: checks the card. */
    bool fn_8029B020();
    /* State 3 step: goes on to state 4. */
    void fn_8029B088();
    /* State 3 start: mounts the card. */
    bool fn_8029B15C();
    /* States 2, 1 and 0 steps: probe the card and go to state 1 when a card is present (state 2)
     * or to state 2 when it is not (state 1); state 0 does either. */
    void fn_8029B1D0();
    void fn_8029B278();
    void fn_8029B320();
    /* Probes the card; when none is ready, ends the request with the card state as its result
     * and returns true. */
    bool fn_8029B3E0();
    /* Ends the request with the result for the SDK error code result. */
    void fn_8029B498(s32 result);
    /* Ends the request with failure (the result already stored) or success, unmounting the card
     * and closing the file, and goes to state 2 or 1. */
    void fn_8029B540();
    void fn_8029B5B4();
    /* Starts state; the word at 0x10 records whether its start function succeeded. */
    void fn_8029B62C(int state);
    /* Calls the step or the start function of state. */
    void fn_8029B6E8(int state);
    bool fn_8029B798(int state);
    /* Starts a request of kind when none is running: state 3 mounts the card first. */
    bool fn_8029BB78(int kind);

    /* 0x00 */ UnkMemoryCardFile_8029BCC8 *field_0x0;
    /* 0x04 */ s32 channel;
    /* 0x08 */ int field_0x8;
    /* The current state. */
    /* 0x0C */ int field_0xC;
    /* Whether the current state's start function has succeeded. */
    /* 0x10 */ int field_0x10;
    /* Whether a request is running. */
    /* 0x14 */ int field_0x14;
    /* The request kind. */
    /* 0x18 */ int field_0x18;
    /* The request result. */
    /* 0x1C */ int field_0x1C;
    /* 1: the card is mounted; 2: the file is open; 4: the file status is valid. */
    /* 0x20 */ u32 field_0x20;
    /* 0x24 */ u32 field_0x24;
    /* 0x28 */ void *field_0x28;
    /* 0x2C */ UnkCardImage_8029C00C *field_0x2C;
    /* 0x30 */ s32 field_0x30;
    /* 0x34 */ s32 field_0x34;
};
CHECK_SIZEOF(UnkMemoryCard_8029BCC8, 0x38);

#endif
