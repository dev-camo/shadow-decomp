#ifndef GAME_FN_802BEB68_H
#define GAME_FN_802BEB68_H

extern "C" {
/* Returns 1 while the NowLoading task exists and its word at 0x28 is not 0, otherwise 0
 * (behaviour from its body at USA (GUPE8P) 0x802BEB68; the NowLoading constructor stores the task
 * in the static pointer it reads). */
int fn_802BEB68(void);
}

#endif
