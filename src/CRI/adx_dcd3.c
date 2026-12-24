/* CRI ADX (adx_dcd3.c): the decoder in floating point. Nothing is left of it in this game but the
 * switch that makes the decoder for stereo sound (adx_dcd5.c) mix both channels into one. */
#include "CRI/adx_dcd.h"

Sint32 adx_decode_output_mono_flag = 0;

/* Nothing in this game calls this function, so the linker dropped it. The PS2 release has nothing
 * of this file; an unstripped PS2 binary of Sonic Heroes has the function. */
void ADX_SetDecodeSteAsMonoSw(Sint32 flag) {
    adx_decode_output_mono_flag = flag;
}
