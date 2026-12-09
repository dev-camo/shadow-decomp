#ifndef GAME_TVEHICLECARMOVE_H
#define GAME_TVEHICLECARMOVE_H

#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;

namespace Vehicle {

class TVehicleCar;

/* A position with its rotation, as Vehicle::TVehicleCarMove keeps it at 0x284 (placeholder name).
 * Matching workaround (inferred layout): the accessor's out-of-line copy (0x801B92D8) returns the
 * address of a member at 0x284, and Vehicle::TVehicleCar::GetPosition, the only reader
 * reconstructed, copies a vector from its start and a rotation from 0xC. Its end is inferred:
 * this sub-object stops after the two values the car reads, and the car's code does not depend on
 * it. Revisit when the car move's file is reconstructed. */
struct UnkCarMoveTransform_801B92D8 {
    /* 0x0 */ Fn8040Vector3 m_position;
    /* 0xC */ UnkRotation3 m_rotation;
};
CHECK_SIZEOF(Vehicle::UnkCarMoveTransform_801B92D8, 0x18);

/* Vehicle::TVehicleCarMove (class name from the type names of the shared pointer that
 * Vehicle::TVehicleCar keeps it in, USA (GUPE8P) 0x804CE1A4 and 0x804CE238): the 0x2F0-byte
 * object that moves a car. Its code is in the file after Game/TVehicleCar.cpp, which is not
 * reconstructed yet; this is a partial view with only the members that the car uses, named
 * after their addresses. The parameter types are inferred from the car's calls. */
class TVehicleCarMove {
  public:
    /* Keeps car at 0x264 (0x801BF65C); index is the result of fn_801BA558 for the car's type. */
    TVehicleCarMove(TVehicleCar *car, int index);
    ~TVehicleCarMove();

    /* Returns 0, 1, 2 and 3 for the vehicle types 1 to 4 and 0 for any other type. */
    static int fn_801BA558(int type);
    /* Empty; the car types' first hooks call it with their type. */
    static void fn_801BF7C0(int type);

    /* The car passes its new position and rotation here after storing them; the car move's own
     * code passes two null pointers (0x801BF568). */
    void fn_801BABF8(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* The car passes every command here before its own handling. */
    void fn_801BDD84(CharCommand *command);
    void fn_801BDFA8();
    void fn_801BE8B0(float dt);
    /* Changes the state to state when it differs (the car passes 1 when it is left and 2 when it
     * is entered, each with 0 as arg). */
    void fn_801BEE58(int state, int arg);
    /* The car's first update calls it once. */
    void fn_801BF52C();

    /* Returns the address of field_0x284 (the out-of-line copy at 0x801B92D8; name after it). */
    const UnkCarMoveTransform_801B92D8 *fn_801B92D8() const {
        return &field_0x284;
    }

    /* 0x000 */ u8 field_0x0[0x8 - 0x0];
    /* Vehicle::TVehicleCar::Update stores these as its position and rotation. */
    /* 0x008 */ Fn8040Vector3 field_0x8;
    /* 0x014 */ UnkRotation3 field_0x14;
    /* 0x020 */ u8 field_0x20[0x284 - 0x20];
    /* Vehicle::TVehicleCar::GetPosition returns these as its position and rotation. */
    /* 0x284 */ UnkCarMoveTransform_801B92D8 field_0x284;
    /* 0x29C */ u8 field_0x29C[0x2F0 - 0x29C];

  private:
    /* Reconstruction safeguard: this partial view must not be copied. */
    TVehicleCarMove(const TVehicleCarMove &);
    TVehicleCarMove &operator=(const TVehicleCarMove &);
};
CHECK_SIZEOF(Vehicle::TVehicleCarMove, 0x2F0);

} // namespace Vehicle

#endif
