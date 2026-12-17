#ifndef GAME_UNKMEMORYCARD_8029BCC8_H
#define GAME_UNKMEMORYCARD_8029BCC8_H

#include "layout_check.h"
#include <dolphin/types.h>

class UnkCardImage_8029C00C;

/* The memory-card access object that TMemoryCardCtrl owns (placeholder name after its constructor
 * at USA (GUPE8P) 0x8029BCC8; the class has no virtual functions, so no RTTI name). It runs one
 * asynchronous card request at a time through the SDK's CARD functions. Its file has no source
 * yet; only what TMemoryCardCtrl calls is declared, and the descriptions come from the bodies. */
class UnkMemoryCard_8029BCC8 {
  public:
    /* Allocates the 0x38-byte object for card channel 0 or 1 and returns it, or null for another
     * channel or when the allocation fails. */
    static UnkMemoryCard_8029BCC8 *fn_8029BDB4(int channel);
    /* Unmounts the card and closes the file when they are open, then frees the work area. */
    ~UnkMemoryCard_8029BCC8();

    /* Copies the 2-byte company code and the 4-byte game code that the file must carry. */
    void fn_8029A228(const char *company, const char *game);
    /* Advances the running operation; called once per frame. Returns the word at 0x14, which is
     * set while a request runs. */
    int fn_8029B680();
    /* Each of the next seven starts request kind 7, 6, 5, 4, 3, 2 or 1 (in this order) through
     * fn_8029BB78, copying name for the five that take one. Kind 1 formats the card (its stages
     * reach CARDFormatAsync). How TMemoryCardCtrl uses the others (inferred from what it does
     * with the results): kind 6 and then kind 7 with a name before it reads fn_8029BC04's file
     * count, kind 5 after a successful kind-4 read and check to write the file, kind 4 to read
     * the file into buffer, kind 3 for its operation 8, and kind 2 to create the file. Each
     * returns whether the request started. fn_8029B93C does not read its image argument. */
    bool fn_8029B868();
    bool fn_8029B8BC(const char *name);
    bool fn_8029B93C(const char *name, u32 size, void *buffer, UnkCardImage_8029C00C *image);
    bool fn_8029B9B8(const char *name, u32 size, void *buffer);
    bool fn_8029BA34(const char *name);
    bool fn_8029BAA0(const char *name, u32 size, void *buffer, UnkCardImage_8029C00C *image);
    bool fn_8029BB24();
    /* Returns whether the card has at least size free bytes and a free file entry. */
    bool fn_8029BBDC(int size);
    /* Returns the number of the game's files the last listing found (the word at 0xAC of the work
     * area). */
    int fn_8029BC04();
    /* Returns the result of the last operation (the word at 0x1C; 0 is success). */
    int fn_8029BC10();
    /* Returns whether an operation is running (the word at 0x14). */
    int fn_8029BC18();
    /* Returns the word at 0x8 (meaning unknown; TMemoryCardCtrl resets its slot states while it
     * is nonzero). */
    int fn_8029BC20();

    /* 0x00 */ u8 field_0x0[0x38];
};
CHECK_SIZEOF(UnkMemoryCard_8029BCC8, 0x38);

#endif
