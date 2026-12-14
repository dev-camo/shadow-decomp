#ifndef GAME_FN_80051850_H
#define GAME_FN_80051850_H

/* Runs command with payload and returns a status (placeholder name; defined in
 * Game/fn_80051528.cpp). It returns fn_80050EBC's result unless that is 2. Otherwise it passes
 * command and payload to fn_80048E90 (Game/fn_80048E90.h), sets lbl_80575CF0.quit for command
 * 0x15 and returns fn_80048E90's result unless that is 2; then its own case for the command gives
 * the result, and commands without one return 2. Some cases read payload as a string (one
 * compares it with strcmp) or pass it on, so it is a pointer here; the types are inferred. */
#ifdef __cplusplus
extern "C" {
#endif
int fn_80051850(int command, void *payload);
#ifdef __cplusplus
}
#endif

#endif
