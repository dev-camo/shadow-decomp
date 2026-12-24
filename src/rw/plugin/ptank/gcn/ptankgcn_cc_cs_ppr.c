/* RenderWare particle tank plugin (plugin ID 0x12F), GameCube: the particle kernel for the constant
 * size, a rotation per particle and a center. ptankgcntransforms.c describes the scheme of the
 * kernels. */
#include "rw/rpptank.h"

/* Writes the particles of a tank with a rotation per particle, the constant size and a center: as
 * _rpPTankGameCubeAsmVtxRender_NC_CS_PPR, with each quad moved back by the tank's center along its
 * rotated axes. */
asm void _rpPTankGameCubeAsmVtxRender_CC_CS_PPR(register RwUInt16 count,
                                                register RwUInt32 platFlags,
                                                register RpPTankData *ptankGlobal) {
#ifdef __MWERKS__ // clang-format off
    nofralloc
    /* save the condition register and the non-volatile registers */
    stwu     r1, -0xe8(r1)
    mfcr     r0
    stw      r0, 0x8(r1)
    stw      r14, 0x10(r1)
    stw      r15, 0x14(r1)
    stw      r16, 0x18(r1)
    stw      r17, 0x1c(r1)
    stw      r18, 0x20(r1)
    stw      r19, 0x24(r1)
    stw      r20, 0x28(r1)
    stw      r21, 0x2c(r1)
    stw      r22, 0x30(r1)
    stw      r23, 0x34(r1)
    stw      r24, 0x38(r1)
    stw      r25, 0x3c(r1)
    stw      r26, 0x40(r1)
    stw      r27, 0x44(r1)
    stw      r28, 0x48(r1)
    stw      r29, 0x4c(r1)
    stw      r30, 0x50(r1)
    stw      r31, 0x54(r1)
    stfd     f14, 0x58(r1)
    stfd     f15, 0x60(r1)
    stfd     f16, 0x68(r1)
    stfd     f17, 0x70(r1)
    stfd     f18, 0x78(r1)
    stfd     f19, 0x80(r1)
    stfd     f20, 0x88(r1)
    stfd     f21, 0x90(r1)
    stfd     f22, 0x98(r1)
    stfd     f23, 0xa0(r1)
    stfd     f24, 0xa8(r1)
    stfd     f25, 0xb0(r1)
    stfd     f26, 0xb8(r1)
    stfd     f27, 0xc0(r1)
    stfd     f28, 0xc8(r1)
    stfd     f29, 0xd0(r1)
    stfd     f30, 0xd8(r1)
    stfd     f31, 0xe0(r1)
    /* the stream selections of platFlags, tested once for the whole loop */
    rlwinm   r8, platFlags, 0, 9, 9
    rlwinm   r9, platFlags, 0, 8, 8
    rlwinm   r10, platFlags, 0, 13, 13
    rlwinm   r11, platFlags, 0, 13, 15
    rlwinm   r12, platFlags, 0, 15, 15
    rlwinm   r14, platFlags, 0, 14, 14
    rlwinm   r15, platFlags, 0, 8, 11
    rlwinm   r16, platFlags, 0, 11, 11
    rlwinm   r17, platFlags, 0, 10, 10
    rlwinm   r18, platFlags, 0, 7, 7
    cmplwi   cr7, r11, 0
    cmplwi   cr6, r15, 0
    cmplwi   cr5, r18, 0
    cmplwi   cr4, r16, 0
    cmplwi   cr3, r17, 0
    cmplwi   cr2, r12, 0
    cmplwi   cr1, r14, 0
    /* f1 = half the size, f0 = -center, the positions and angles, and the sine constants in
     * f10-f13 */
    lwz      r12, _rwPNumber1
    lwz      r11, RpPTankData.userData(ptankGlobal)
    lwz      r14, _rwConst
    psq_l    f0, 0(r12), 1, 0
    psq_l    f1, RpPTankData.cSize(ptankGlobal), 0, 0
    lwz      r23, RpPTankData.clusters[PTANKCLUSTERPOSITION].data(ptankGlobal)
    lwz      r19, RpPTankData.clusters[PTANKCLUSTERPOSITION].stride(ptankGlobal)
    lwz      r18, RpPTankData.clusters[PTANKCLUSTERSIZE].data(ptankGlobal)
    lwz      r17, RpPTankData.clusters[PTANKCLUSTERSIZE].stride(ptankGlobal)
    lwz      r16, RpPTankData.clusters[PTANKCLUSTER2DROTATE].data(ptankGlobal)
    lwz      r15, RpPTankData.clusters[PTANKCLUSTER2DROTATE].stride(ptankGlobal)
    ps_muls0 f1, f1, f0
    psq_l    f0, RpPTankData.cCenter(ptankGlobal), 0, 0
    psq_l    f10, 0(r14), 0, 0
    psq_l    f11, 0x8(r14), 0, 0
    psq_l    f12, 0x10(r14), 0, 0
    psq_l    f13, 0x18(r14), 0, 0
    ps_neg   f0, f0
    /* colors: one per particle, one per corner, or the constant four */
    beq      cr7, texcoords
    beq      cr2, colors_per_vertex
    lwz      r24, RpPTankData.clusters[PTANKCLUSTERCOLOR].data(ptankGlobal)
    lwz      r20, RpPTankData.clusters[PTANKCLUSTERCOLOR].stride(ptankGlobal)
    b        texcoords
colors_per_vertex:
    beq+     cr1, colors_constant
    lwz      r24, RpPTankData.clusters[PTANKCLUSTERVTXCOLOR].data(ptankGlobal)
    lwz      r20, RpPTankData.clusters[PTANKCLUSTERVTXCOLOR].stride(ptankGlobal)
    b        texcoords
colors_constant:
    cmplwi   r10, 0
    beq+     texcoords
    lwz      r31, RpPTankData.cVtxColor[0](ptankGlobal)
    lwz      r30, RpPTankData.cVtxColor[1](ptankGlobal)
    lwz      r29, RpPTankData.cVtxColor[2](ptankGlobal)
    lwz      r28, RpPTankData.cVtxColor[3](ptankGlobal)
    /* texture coordinates: two or four per particle, or the constant two or four */
texcoords:
    beq+     cr6, normals
    beq+     cr4, texcoords_per_vertex
    lwz      r25, RpPTankData.clusters[PTANKCLUSTERVTX2TEXCOORDS].data(ptankGlobal)
    lwz      r21, RpPTankData.clusters[PTANKCLUSTERVTX2TEXCOORDS].stride(ptankGlobal)
    b        normals
texcoords_per_vertex:
    beq+     cr3, texcoords_constant2
    lwz      r25, RpPTankData.clusters[PTANKCLUSTERVTX4TEXCOORDS].data(ptankGlobal)
    lwz      r21, RpPTankData.clusters[PTANKCLUSTERVTX4TEXCOORDS].stride(ptankGlobal)
    b        normals
texcoords_constant2:
    cmplwi   r8, 0
    beq+     texcoords_constant4
    psq_l    f23, RpPTankData.cUV[0](ptankGlobal), 0, 0
    psq_l    f21, RpPTankData.cUV[1](ptankGlobal), 0, 0
    nop
    nop
    ps_merge01 f22, f23, f21
    ps_merge01 f20, f21, f23
    b        normals
texcoords_constant4:
    cmplwi   r9, 0
    beq      normals
    psq_l    f23, RpPTankData.cUV[0](ptankGlobal), 0, 0
    psq_l    f22, RpPTankData.cUV[1](ptankGlobal), 0, 0
    psq_l    f21, RpPTankData.cUV[2](ptankGlobal), 0, 0
    psq_l    f20, RpPTankData.cUV[3](ptankGlobal), 0, 0
    /* normals: one per particle */
normals:
    beq+     cr5, setup_done
    lwz      r26, RpPTankData.clusters[PTANKCLUSTERNORMAL].data(ptankGlobal)
    lwz      r22, RpPTankData.clusters[PTANKCLUSTERNORMAL].stride(ptankGlobal)
    /* the vertex FIFO; nothing to do without particles */
setup_done:
    cmpwi    count, 0
    lwz      r27, _rwFifo
    mtctr    count
    ble      done
particle:
    /* the sine and cosine of the particle's angle a: f17 = (a, a - pi/2), wrapped into [-pi, pi] by
     * -/+ pi, then 4 / pi^2 * x * (pi - |x|) */
    psq_l    f17, 0(r16), 1, 0
    ps_neg   f14, f10
    nop
    ps_madds0 f17, f12, f17, f11
    psq_l    f9, PTANKCAMERAAXIS(0, x)(r11), 0, 0
    psq_l    f8, PTANKCAMERAAXIS(0, z)(r11), 1, 0
    ps_sel   f16, f17, f14, f10
    psq_l    f7, PTANKCAMERAAXIS(1, x)(r11), 0, 0
    psq_l    f6, PTANKCAMERAAXIS(1, z)(r11), 1, 0
    ps_add   f17, f17, f16
    nop
    nop
    ps_nabs  f16, f17
    ps_muls0 f17, f17, f13
    nop
    ps_madds1 f16, f12, f10, f16
    psq_l    f19, RwV3d.x(r23), 0, 0
    psq_l    f18, RwV3d.z(r23), 1, 0
    ps_mul   f17, f16, f17
    /* the rotated axes r = axes[0] * cos a - axes[1] * sin a and u = axes[0] * sin a + axes[1] *
     * cos a; pos -= center.x * r + center.y * u; r *= size.x / 2 and u *= size.y / 2; the corners
     * are pos - (r + u), pos + (r - u), pos + (r + u) and pos - (r - u) */
    ps_neg   f5, f7
    ps_neg   f4, f6
    ps_muls1 f31, f9, f17
    ps_muls1 f30, f8, f17
    ps_muls0 f29, f9, f17
    ps_muls0 f28, f8, f17
    ps_madds0 f31, f5, f17, f31
    ps_madds0 f30, f4, f17, f30
    ps_madds1 f29, f7, f17, f29
    ps_madds1 f28, f6, f17, f28
    ps_muls0 f3, f31, f0
    ps_muls0 f2, f30, f0
    ps_madds1 f3, f29, f0, f3
    ps_madds1 f2, f28, f0, f2
    ps_muls0 f31, f31, f1
    ps_muls0 f30, f30, f1
    ps_muls1 f29, f29, f1
    ps_muls1 f28, f28, f1
    ps_add   f19, f19, f3
    ps_add   f18, f18, f2
    ps_add   f15, f31, f29
    ps_add   f14, f30, f28
    ps_sub   f17, f31, f29
    ps_sub   f16, f30, f28
    ps_sub   f31, f19, f15
    ps_sub   f30, f18, f14
    ps_add   f29, f19, f17
    ps_add   f28, f18, f16
    ps_add   f27, f19, f15
    ps_add   f26, f18, f14
    ps_sub   f25, f19, f17
    ps_sub   f24, f18, f16
    /* this particle's colors, texture coordinates and normal */
    beq      cr7, load_texcoords
    beq      cr2, load_colors_per_vertex
    lwz      r31, 0(r24)
    lwz      r30, 0(r24)
    lwz      r29, 0(r24)
    lwz      r28, 0(r24)
    b        load_texcoords
load_colors_per_vertex:
    beq+     cr1, load_texcoords
    lwz      r31, 0(r24)
    lwz      r30, 0x4(r24)
    lwz      r29, 0x8(r24)
    lwz      r28, 0xc(r24)
load_texcoords:
    beq+     cr6, load_normal
    beq+     cr4, load_texcoords_per_vertex
    psq_l    f23, 0(r25), 0, 0
    psq_l    f21, 0x8(r25), 0, 0
    nop
    nop
    ps_merge01 f22, f23, f21
    ps_merge01 f20, f21, f23
    b        vertex0
load_texcoords_per_vertex:
    beq+     cr3, load_normal
    psq_l    f23, 0(r25), 0, 0
    psq_l    f22, 0x8(r25), 0, 0
    psq_l    f21, 0x10(r25), 0, 0
    psq_l    f20, 0x18(r25), 0, 0
load_normal:
    beq+     cr5, vertex0
    psq_l    f19, 0(r26), 0, 0
    psq_l    f18, 0x8(r26), 1, 0
    /* write the four corners: position, then normal, color and texture coordinate if present */
vertex0:
    psq_st   f31, 0(r27), 0, 6
    psq_st   f30, 0(r27), 1, 6
    beq+     cr5, vertex0_color
    psq_st   f19, 0(r27), 0, 7
    psq_st   f18, 0(r27), 1, 7
vertex0_color:
    beq      cr7, vertex0_texcoord
    stw      r31, 0(r27)
vertex0_texcoord:
    beq+     cr6, vertex1
    psq_st   f20, 0(r27), 0, 0
vertex1:
    psq_st   f29, 0(r27), 0, 6
    psq_st   f28, 0(r27), 1, 6
    beq+     cr5, vertex1_color
    psq_st   f19, 0(r27), 0, 7
    psq_st   f18, 0(r27), 1, 7
vertex1_color:
    beq      cr7, vertex1_texcoord
    stw      r30, 0(r27)
vertex1_texcoord:
    beq+     cr6, vertex2
    psq_st   f23, 0(r27), 0, 0
vertex2:
    psq_st   f27, 0(r27), 0, 6
    psq_st   f26, 0(r27), 1, 6
    beq+     cr5, vertex2_color
    psq_st   f19, 0(r27), 0, 7
    psq_st   f18, 0(r27), 1, 7
vertex2_color:
    beq      cr7, vertex2_texcoord
    stw      r29, 0(r27)
vertex2_texcoord:
    beq+     cr6, vertex3
    psq_st   f22, 0(r27), 0, 0
vertex3:
    psq_st   f25, 0(r27), 0, 6
    add      r16, r16, r15
    psq_st   f24, 0(r27), 1, 6
    add      r23, r23, r19
    beq+     cr5, vertex3_color
    psq_st   f19, 0(r27), 0, 7
    psq_st   f18, 0(r27), 1, 7
    add      r26, r26, r22
vertex3_color:
    beq      cr7, vertex3_texcoord
    stw      r28, 0(r27)
    add      r24, r24, r20
vertex3_texcoord:
    beq+     cr6, next_particle
    psq_st   f21, 0(r27), 0, 0
    add      r25, r25, r21
next_particle:
    bdnz     particle
    /* restore the registers */
done:
    lwz      r0, 0x8(r1)
    mtcrf    255, r0
    lwz      r14, 0x10(r1)
    lwz      r15, 0x14(r1)
    lwz      r16, 0x18(r1)
    lwz      r17, 0x1c(r1)
    lwz      r18, 0x20(r1)
    lwz      r19, 0x24(r1)
    lwz      r20, 0x28(r1)
    lwz      r21, 0x2c(r1)
    lwz      r22, 0x30(r1)
    lwz      r23, 0x34(r1)
    lwz      r24, 0x38(r1)
    lwz      r25, 0x3c(r1)
    lwz      r26, 0x40(r1)
    lwz      r27, 0x44(r1)
    lwz      r28, 0x48(r1)
    lwz      r29, 0x4c(r1)
    lwz      r30, 0x50(r1)
    lwz      r31, 0x54(r1)
    lfd      f14, 0x58(r1)
    lfd      f15, 0x60(r1)
    lfd      f16, 0x68(r1)
    lfd      f17, 0x70(r1)
    lfd      f18, 0x78(r1)
    lfd      f19, 0x80(r1)
    lfd      f20, 0x88(r1)
    lfd      f21, 0x90(r1)
    lfd      f22, 0x98(r1)
    lfd      f23, 0xa0(r1)
    lfd      f24, 0xa8(r1)
    lfd      f25, 0xb0(r1)
    lfd      f26, 0xb8(r1)
    lfd      f27, 0xc0(r1)
    lfd      f28, 0xc8(r1)
    lfd      f29, 0xd0(r1)
    lfd      f30, 0xd8(r1)
    lfd      f31, 0xe0(r1)
    addi     r1, r1, 0xe8
    blr
#endif // clang-format on
}
