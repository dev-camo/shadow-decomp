#ifndef GAME_FN_80051850_H
#define GAME_FN_80051850_H

/* Runs command with payload and returns a status (placeholder name; behaviour from its body, which
 * is not decompiled). It returns fn_80050FA8's result unless that is 2, then passes command and
 * payload to fn_80048EB8 and returns its result unless that is 2 and command (compared unsigned)
 * is at most 0x1C. Only then does the command's case of a jump table give the result. Some cases
 * read payload as a string (one compares it with strcmp) or pass it on, so it is a pointer here;
 * the types are inferred. */
#ifdef __cplusplus
extern "C" {
#endif
int fn_80051850(int command, void *payload);
#ifdef __cplusplus
}
#endif

#endif
