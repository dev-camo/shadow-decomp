/* CRI SFX (sfx_inf.c): the composition mode of a frame. The converter asks for the tag "COMPO" and
 * always gets the opaque mode in this version. */
#include "CRI/sfx.h"

Sint32 SFXINF_GetStmInf(SFX_SRCFRM *frm, const Char8 *tag) {
    return SFX_COMPO_OPAQ;
}
