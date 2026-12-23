/* RenderWare GameCube driver: testing whether the GPU has passed a draw sync token. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

volatile RwUInt16 _RwDlTokenLastSeen;

/* The next draw sync token (declared volatile in rpworld.h) */
volatile RwUInt16 _RwDlTokenCurrent = 1;

/* Whether the GPU has passed the draw that issued token. Tokens are issued in increasing order from
 * _RwDlTokenCurrent and wrap below rwGAMECUBEMAXSYNCTOKEN, so a token has been passed if it lies in
 * the range from the next token to be issued up to the last token GX read back, taking the wrap
 * into account. A read back value outside the token range means no issued token has been passed
 * yet. */
RwBool _rwDlTokenQueryDone(RwUInt16 token) {
    _RwDlTokenLastSeen = GXReadDrawSync();
    if (_RwDlTokenLastSeen >= rwGAMECUBEMAXSYNCTOKEN) {
        return FALSE;
    }

    if (_RwDlTokenCurrent >= _RwDlTokenLastSeen) {
        /* the issued tokens have not wrapped since the token that was read back */
        return token <= _RwDlTokenLastSeen || token > _RwDlTokenCurrent;
    }
    return token > _RwDlTokenCurrent && token <= _RwDlTokenLastSeen;
}
