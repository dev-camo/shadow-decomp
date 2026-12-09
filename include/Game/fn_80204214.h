#ifndef GAME_FN_80204214_H
#define GAME_FN_80204214_H

extern "C" {
/* Both functions use the object pointer in the .sbss word at 0x805EFC04 (USA, GUPE8P); their
 * file is not recovered. The bool returns are inferred from the 1 and 0 they return; FirstMeet,
 * the only caller reconstructed so far, ignores them.
 *
 * fn_80204214: when the pointer is not null, stores 1 in the object's byte at 0x80, clears the
 * pointer and returns true; otherwise returns false (behaviour from its body).
 * fn_80204240: when the pointer is null, allocates 0x90 bytes and, when that succeeds, constructs
 * them with fn_80203F60, passing the result of fn_801EB304 for fn_8001C4F8's result and 3, and
 * value; returns true. Returns false when the pointer is not null (behaviour from its body;
 * FirstMeet passes the word at 0x64 of its NPC as value). */
bool fn_80204214(void);
bool fn_80204240(int value);
}

#endif
