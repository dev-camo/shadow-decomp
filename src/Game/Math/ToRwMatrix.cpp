/* The one conversion of ToRwMatrix.h that is no inline function. Each release links it in another
 * place: USA (GUPE8P) between AdvRealSelectMode and ElecCircuitExit (0x802C8068), the PS2 release
 * (SLUS-21261) between NowLoading and DiablonController (0x5AD170), and the North American Xbox
 * release behind UpdateClumpUVAnim (0x273F0), with a copy of the header's inline ToMatrix34 in
 * front of it (0x27340). So it had a file of its own, whose name is not known. */
#include "Game/Math/ToRwMatrix.h"

Matrix34 ToMatrix34(RwFrame *frame) {
    RwMatrix *ltm = RwFrameGetLTM(frame);
    return ToMatrix34(ltm);
}
