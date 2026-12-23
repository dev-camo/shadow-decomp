/* RenderWare particle tank plugin (plugin ID 0x12F), GameCube: the constants of the particle
 * kernels, the ten files ptankgcn_nc_*.c and ptankgcn_cc_*.c. Each kernel writes the four corners
 * of every active particle straight to the GX vertex FIFO, inside the GXBegin of the tank's render
 * callback (_rxPTankGameCubeRenderCallBack); PTankGameCubeSetupRenderCallback selects one kernel
 * per tank from its data flags. The kernels are hand-written assembly rather than compiler output:
 * each saves the condition register and every non-volatile register by hand, at the bottom of its
 * frame where MWCC's prologues put them at the top, keeps nop instructions in its schedule and
 * computes in paired singles.
 *
 * The file names tell the cases apart: nc and cc are without and with a center, ppm is a matrix per
 * particle, cs the constant size, pps a size per particle, nr no rotation and ppr a rotation per
 * particle.
 *
 * All ten follow one scheme:
 * - They take the particle count, the tank's platform flags and its streams. The streams are the
 *   publicData member of the tank's RpPTankAtomicExtPrv, so the tank's constants (center, size,
 *   corner colors and texture coordinates) are read relative to it (PTANKCONSTANT).
 * - The condition register and the non-volatile registers are saved in a 0xE8-byte frame.
 * - The platform flags are tested once into condition fields: cr7 any colors
 *   (PTANKPLATFLAGCOLORSTREAMS), cr2 a color per particle (PTANKPLATFLAGCOLOR), cr1 a color per
 *   corner (PTANKPLATFLAGVTXCOLOR), r10 the constant corner colors (PTANKPLATFLAGCNSVTXCOLOR);
 *   cr6 any texture coordinates (0xF00000, the four PTANKPLATFLAG*TEXCOORDS flags), cr4 two per
 *   particle (PTANKPLATFLAGVTX2TEXCOORDS), cr3 four per particle (PTANKPLATFLAGVTX4TEXCOORDS), r8
 *   the constant two (PTANKPLATFLAGCNSVTX2TEXCOORDS), r9 the constant four
 *   (PTANKPLATFLAGCNSVTX4TEXCOORDS); cr5 normals (PTANKPLATFLAGNORMAL).
 * - Stream pointers and strides: r23/r19 the positions (or matrices), r24/r20 the colors,
 *   r25/r21 the texture coordinates and r26/r22 the normals; where used, r18/r17 the sizes and
 *   r16/r15 the rotations. r27 holds the vertex FIFO address, r11 the camera axes, r12 the
 *   {0.5, -0.5} pair and r14 the rotation constants.
 * - For each particle, f24-f31 receive the four corner positions (x and y paired, then z),
 *   r28-r31 the four colors, f20-f23 the four texture coordinates and f18/f19 the normal. The
 *   render callback sets GQR6 and GQR7 to the vertex format, so positions are written quantized
 *   with GQR6 and normals with GQR7; colors and texture coordinates are written as they are.
 * - With two texture coordinates per particle, the other two corners combine their components.
 *   That path jumps straight to the vertex writes and skips the normal load, so with normals the
 *   previous particle's normal (for the first particle, whatever f18/f19 hold) is written (the
 *   stream pointer still advances); this is the original's behavior. */
#include "rw/rpptank.h"

/* the offsets of a particle's corners from its center, in particle sizes */
const RwReal _rwNnumber1[2] = {0.5f, -0.5f};

/* the address of the GX vertex FIFO (the write-gather pipe) */
const RwUInt32 _rwFifo = 0xCC008000;

/* The constants of the rotating kernels' sine and cosine, as paired singles. Lane 1 computes cos a
 * as the sine of a - pi/2 -/+ pi (the pi brings the angle back into [-pi, pi]), and both lanes use
 * sin x ~ 4 / pi^2 * x * (pi - |x|) for x in [-pi, pi]. */
const RwReal _rwConstants[4][2] = {
    {0.0f, 3.14159274f}, {0.0f, -1.57079637f}, {1.0f, 1.0f}, {0.405284703f, 1.0f}};

/* the kernels load the two tables through these pointers */
const RwReal *_rwPNumber1 = _rwNnumber1;
const RwReal *_rwConst = _rwConstants[0];
