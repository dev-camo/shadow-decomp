#ifndef GAME_FN_80051528_H
#define GAME_FN_80051528_H

/* Functions of Game/fn_80051528.cpp (placeholder names; behaviour from their bodies). */
#ifdef __cplusplus
extern "C" {
#endif

/* Sets lbl_80575CF0 to its defaults (application name "RenderWare Application", sizes 0, the three
 * input device slots unused) and returns fn_80050F3C's result. */
int fn_80051528(void);

/* Starts RenderWare on displayID, passing commands 0x1E, 3, 9, 4, 0xF and 0xA to fn_80051850 on
 * the way, and opens the charset toolkit. Returns 1, or 0 after closing what it had opened when a
 * step fails. */
int fn_80051598(void *displayID);

/* Closes the charset toolkit, destroys every texture dictionary, closes the file systems and
 * stops, closes and terminates RenderWare. */
void fn_800517A0(void);

/* Called with an error text (fn_80048E90 passes "Error initializing RenderWare." and "Cannot
 * create raster charset."), which it does not read. It calls the empty fn_800513DC and then
 * passes commands 0x14 and 0x13 to the first input device's handler while that slot is used. */
void fn_80051A10(const char *message);

#ifdef __cplusplus
}
#endif

#endif
