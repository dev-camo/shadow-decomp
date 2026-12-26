#ifndef GAME_UNKEFFECTPARAMS_8015F0B8_H
#define GAME_UNKEFFECTPARAMS_8015F0B8_H

/* Nothing in this header uses EffectLauncher.h. The include is inferred: the two files that call
 * fn_8015D93C and keep their whole .rodata, FleetHolder.cpp and DefenseSystem.cpp, have the zero
 * template of EffectLauncher.h (USA (GUPE8P) 0x804B67E8 and 0x804F0F70), and so have the nine such
 * files of the E3 2005 prototype (G9SJ8P). */
#include "Game/EffectLauncher.h"
#include "Game/RotateOrder.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class Task;
struct RpClump;

/* A 0x5C-byte parameter block, constructed in many places in the game (placeholder name; the
 * original class is unknown). For a kind below 0x20 the constructor first copies a 0x5C-byte entry
 * of a table; then it stores TaskManager::Instance()->GetTaskRoot(11) at 0x00 and copies
 * the position, the rotation and the rotate order of the character info (behaviour inferred).
 * fn_8015D93C passes it to the GadgetCrash3D::TObjEffCrash3DR it creates (that constructor in
 * GadgetCrash3D.cpp shows how the members are used). The members are the ones that the implicit
 * copy assignment (0x8015F140, USA (GUPE8P)) copies: it skips the bytes at 0x4B and 0x55-0x57,
 * which are padding. */
struct UnkEffectParams_8015F0B8 {
    /* The constructor at 0x8015F2C4: the defaults of the table entries (zero vectors, a scale of
     * 1 in each axis at 0x28, 0x12C at 0x4C, zero elsewhere). */
    UnkEffectParams_8015F0B8();
    UnkEffectParams_8015F0B8(const boost::shared_ptr<CharInfo> &charInfo, int kind);
    /* The constructor at 0x8015F200 (inferred: it returns the object and stores the same members
     * from the character info as the one above). Without a table entry it stores defaults in the
     * other members, among them 0x12C at 0x4C and the character info's y position at 0x40. */
    UnkEffectParams_8015F0B8(const boost::shared_ptr<CharInfo> &charInfo);

    /* The constructor stores task root 11 here. */
    /* 0x00 */ Task *field_0x0;
    /* 0x04 */ Vector3 field_0x4; /* the constructor copies the character info's position */
                                  /* The constructor copies the character info's rotation here. */
    /* 0x10 */ Vector3 field_0x10;
    /* 0x1C */ Vector3 field_0x1C;
    /* 0x28 */ Vector3 field_0x28;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ u32 field_0x38;
    /* 0x3C */ float field_0x3C;
    /* 0x40 */ float field_0x40;
    /* 0x44 */ RpClump *field_0x44;
    /* 0x48 */ s16 lightNum; /* the entry of the light table (CLIGHT) for the clump */
    /* 0x4A */ u8 field_0x4A;
    /* 0x4C */ u32 field_0x4C;
    /* 0x50 */ u32 field_0x50;
    /* 0x54 */ u8 field_0x54;
    /* 0x58 */ RotateOrder rotateOrder; /* the constructors copy the character info's */
};
CHECK_SIZEOF(UnkEffectParams_8015F0B8, 0x5C);

extern "C" {
/* Allocates a GadgetCrash3D::TObjEffCrash3DR and constructs it from params; does nothing more
 * when the allocation fails. */
void fn_8015D93C(UnkEffectParams_8015F0B8 *params);
}

#endif
