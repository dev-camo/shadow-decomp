#ifndef GAME_FN_801BFC28_H
#define GAME_FN_801BFC28_H

#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"

/* Passes 0, 0 and its arguments to USA (GUPE8P) fn_801BFC68 (0x801BFC68; Japan (GUPJ8P) 0x801BFFCC,
 * PAL (GUPP8P) 0x801C0008), which clears bit 0 of flags, reads bit 1, passes position and movement
 * on to its own tests and can set bit 0 again (behaviour inferred from the bodies; what the tests
 * do and the original name are unknown). The HEALING_UNIT gadget's unit passes 0 for arg0 and arg4,
 * the address of a copy of its previous position, its movement since then and 10 for radius;
 * fn_802CB9F0 passes its own object as arg0, whose pointee type is not established. The parameter
 * types, names and pointer spellings are inferred.
 *
 * The seven callers that pass 0 for arg0 (the calls at USA 0x800EE8DC, 0x800F7028, 0x800FA110,
 * 0x800FD424, 0x80107FD8, 0x80278448 and 0x80292BE4) all call fn_80021B08 first and discard its
 * result, then load the arguments in the same order, which suggests a shared inline wrapper that is
 * not recovered. The recovered callers among them (Bomb::Bomb::UpdateMotion at 0x800EE8DC,
 * Container::ContainerNormal::UpdateMotion at 0x800F7028, Container::ContainerHard::UpdateMotion
 * at 0x800FA110, Container::ContainerWeapon::UpdateMotion at 0x800FD424,
 * HealingUnit::HealingUnit::UpdateMotion at 0x80107FD8,
 * Container::ContainerSecret::UpdateMotion at 0x80278448 and Parachute::Parachute::UpdateMotion at
 * 0x80292BE4) write the getter call as its own statement. */
/* movement is not const: fn_801BFC68 passes it on to fn_801BFFD8, which zeroes it, adds to it and
 * assigns it on some paths (USA (GUPE8P) 0x801C0240, 0x801C02B0 and 0x801C02C0). */
extern "C" bool fn_801BFC28(void *arg0, Fn8040Vector3 *position, Fn8040Vector3 *movement,
                            UnkBitFlags_80014E04 *flags, int arg4, float radius);
/* The function fn_801BFC28 calls, with its first two arguments. fn_801BFC68 passes them on to
 * fn_801BFDD0, which assigns its probe's hit point to arg0 and the hit's vector at 0x20 to arg1
 * when the probe hits, skipping a null pointer (behaviour from its body); the vector pointer
 * types follow from those assignments. */
extern "C" bool fn_801BFC68(Fn8040Vector3 *arg0, Fn8040Vector3 *arg1, void *arg2,
                            Fn8040Vector3 *position, Fn8040Vector3 *movement,
                            UnkBitFlags_80014E04 *flags, int arg6, float radius);

#endif
