#ifndef GAME_TVEHICLECARMOVE_H
#define GAME_TVEHICLECARMOVE_H

#include "Game/UnkBitFlags_80014E04.h"
#include "Game/AttackHitList.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class CollisionEffect;
struct RpClump;
struct RwFrame;
struct UnkSphere_80021C04;
class UnkVehicleAttack_801B4EBC;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Vehicle {

class TVehicleCar;
class TVehicleBase;
class TVehicleCamera;

/* A position with its rotation (placeholder name). Vehicle::TVehicleCarMove keeps one at 0x284;
 * its constructor, which zeroes the rotation, has an out-of-line copy at USA (GUPE8P)
 * 0x801BF6F4. */
struct UnkCarMoveTransform_801B92D8 {
    /* 0x0 */ Vector3 m_position;
    /* 0xC */ UnkRotation3 m_rotation;
};
CHECK_SIZEOF(Vehicle::UnkCarMoveTransform_801B92D8, 0x18);

/* One of the two 0x34-byte entries at 0xB4 of each UnkCarMoveBody_801BF70C (placeholder name;
 * the out-of-line copy of its constructor is at USA (GUPE8P) 0x801BF774). */
struct UnkCarMoveWheel_801BF774 {
    /* 0x00 */ Vector3 field_0x0;
    /* 0x0C */ Vector3 field_0xC;
    /* fn_801B9B18 compares it with the body's vector at 0x1C. */
    /* 0x18 */ Vector3 field_0x18;
    /* Bit 0 is tested by fn_801B9B18. */
    /* 0x24 */ UnkBitFlags_80014E04 field_0x24;
    /* 0x28 */ float field_0x28;
    /* 0x2C */ float field_0x2C;
    /* fn_801BE8B0 tests the second wheel's against 0.1f. */
    /* 0x30 */ float field_0x30;
};
CHECK_SIZEOF(Vehicle::UnkCarMoveWheel_801BF774, 0x34);

/* The 0x20-byte object at 0x6C of each body (placeholder name; its empty constructor has an
 * out-of-line copy at USA (GUPE8P) 0x801BF7BC). */
struct UnkCarMoveSub_801BF7BC {
    /* 0x00 */ float field_0x0;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ u8 field_0x10;
    /* 0x14 */ Vector3 field_0x14;
};
CHECK_SIZEOF(Vehicle::UnkCarMoveSub_801BF7BC, 0x20);

/* The 0x28-byte object at 0x8C of each body (placeholder name; its constructor, which zeroes the
 * rotation at 0x1C, has an out-of-line copy at USA (GUPE8P) 0x801BF7A8). */
struct UnkCarMoveSub_801BF7A8 {
    /* fn_801BDFA8 indexes it with the four parts it turns. */
    /* 0x00 */ float field_0x0[4];
    /* 0x10 */ Vector3 field_0x10;
    /* 0x1C */ UnkRotation3 field_0x1C;
};
CHECK_SIZEOF(Vehicle::UnkCarMoveSub_801BF7A8, 0x28);

/* The 0x18 bytes at 0x54 of each body (placeholder name): fn_801BE8B0 clears them in state 1 and
 * the body's assignment copies them whole. */
struct UnkCarMoveBlock_54 {
    /* fn_801BCE58 scales its result by the negated value. */
    /* 0x00 */ float field_0x0;
    /* 0x04 */ u8 field_0x4;
    /* 0x05 */ u8 field_0x5;
    /* 0x06 */ u8 field_0x6;
    /* 0x07 */ u8 field_0x7;
    /* fn_801BC224 and fn_801BDFA8 pass it to fn_801BA618. */
    /* 0x08 */ u8 field_0x8;
    /* 0x09 */ u8 field_0x9[0xC - 0x9];
    /* fn_801BD2F4 scales its pushes by these. */
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* fn_801BCEF4 and fn_801BD0C8 scale param's float at 0x30 by it. */
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(Vehicle::UnkCarMoveBlock_54, 0x18);

/* One of the two 0x11C-byte bodies at 0x4 of Vehicle::TVehicleCarMove (placeholder name; the
 * out-of-line copy of its constructor is at USA (GUPE8P) 0x801BF70C). */
struct UnkCarMoveBody_801BF70C {
    /* The car move's state in the first body (fn_801BEE58 changes it). */
    /* 0x000 */ int field_0x0;
    /* Vehicle::TVehicleCar::Update stores these as its position and rotation. */
    /* 0x004 */ Vector3 m_position;
    /* 0x010 */ UnkRotation3 m_rotation;
    /* fn_801B9B18 compares the wheels' vectors at 0x18 with it. */
    /* 0x01C */ Vector3 field_0x1C;
    /* 0x028 */ Vector3 field_0x28;
    /* 0x034 */ float field_0x34;
    /* The row of the car's parts in use (fn_801BA6D4). */
    /* 0x038 */ int field_0x38;
    /* 0x03C */ float field_0x3C;
    /* Bit 0 is tested by fn_801BC224. */
    /* 0x040 */ int field_0x40;
    /* 0x044 */ float field_0x44;
    /* 0x048 */ float field_0x48;
    /* 0x04C */ float field_0x4C;
    /* 0x050 */ float field_0x50;
    /* 0x054 */ UnkCarMoveBlock_54 field_0x54;
    /* 0x06C */ UnkCarMoveSub_801BF7BC field_0x6C;
    /* 0x08C */ UnkCarMoveSub_801BF7A8 field_0x8C;
    /* 0x0B4 */ UnkCarMoveWheel_801BF774 m_wheels[2];
};
CHECK_SIZEOF(Vehicle::UnkCarMoveBody_801BF70C, 0x11C);

/* The 0x20-byte object at 0x23C of Vehicle::TVehicleCarMove (placeholder name; its empty
 * constructor has an out-of-line copy at USA (GUPE8P) 0x801BF708). */
struct UnkCarMoveSub_801BF708 {
    /* fn_801BC90C copies the body's speed here. */
    /* 0x00 */ float field_0x0;
    /* fn_801BC90C stores fn_801BCE58's result here; fn_801BDFA8 turns the front parts by it. */
    /* 0x04 */ float field_0x4;
    /* fn_801BC90C copies the body's velocity here. */
    /* 0x08 */ Vector3 field_0x8;
    /* fn_801BDA84 plays sound 0x2030 while it is set and clears it. */
    /* 0x14 */ u8 field_0x14;
    /* 0x15 */ u8 field_0x15[0x18 - 0x15];
    /* OnHitBefore stores fn_801BB698's result here and passes it on as the attack's damage. */
    /* 0x18 */ int field_0x18;
    /* OnHitAfter sets it, or clears it when the result is ATTACK_RESULT_DAMAGED. */
    /* 0x1C */ u8 field_0x1C;
    /* 0x1D */ u8 field_0x1D[0x20 - 0x1D];
};
CHECK_SIZEOF(Vehicle::UnkCarMoveSub_801BF708, 0x20);

/* The 0x1C-byte object at 0x2A8 of Vehicle::TVehicleCarMove (placeholder name; its empty
 * constructor has an out-of-line copy at USA (GUPE8P) 0x801BF6F0). */
struct UnkCarMoveSub_801BF6F0 {
    /* fn_801BEE58 passes it to the camera as its position. */
    /* 0x00 */ Vector3 field_0x0;
    /* 0x0C */ u8 field_0xC;
    /* fn_801BEE58 sets it to 1. */
    /* 0x0D */ u8 field_0xD;
    /* fn_801BE8B0 tests it before probing at field_0x10. */
    /* 0x0E */ u8 field_0xE;
    /* 0x0F */ u8 field_0xF;
    /* 0x10 */ Vector3 field_0x10;
};
CHECK_SIZEOF(Vehicle::UnkCarMoveSub_801BF6F0, 0x1C);

/* Vehicle::TVehicleCarMove (class name from the type names of the shared pointer that
 * Vehicle::TVehicleCar keeps it in, USA (GUPE8P) 0x804CE1A4 and 0x804CE238): the 0x2F0-byte
 * object that moves a car (Game/TVehicleCarMove.cpp). Member names are placeholders after their
 * offsets or their functions' addresses unless noted. */
class TVehicleCarMove {
  public:
    /* Keeps car at 0x264 and index at 0x25C; index is the result of fn_801BA558 for the car's kind.
     * */
    TVehicleCarMove(TVehicleCar *car, int index);
    ~TVehicleCarMove();

    /* Returns 0, 1, 2 and 3 for the vehicle kinds 1 to 4 and 0 for any other kind. */
    static int fn_801BA558(int kind);
    /* Empty; the car kinds' first hooks call it with their kind. */
    static void fn_801BF7C0(int kind);

    /* The car passes its new position and rotation here after storing them; the car move's own
     * code passes two null pointers (0x801BF568). */
    void fn_801BABF8(const Vector3 *position, const UnkRotation3 *rotation);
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

  private:
    /* The segment is passed by value (inferred from the one caller): fn_801BB01C copy-constructs
     * the argument from its named segment (USA (GUPE8P) 0x801BB318). A pointer to a
     * copy-initialised local gives other stack slots for the temporary and the copy. Returns
     * whether fn_80021E24 returned a node; *point and *kind are written only when the node has a
     * hit (its pointer at 0x14), and the caller reads *kind whenever this returns true. With the
     * flags 3 used here, every node fn_80021E24 can return has one: fn_80021678 (bit 0, 0x80021EE0)
     * allocates the hit at 0x80021874 and the node constructor at 0x800218AC stores it at 0x14, and
     * FindNearestHit (bit 1) is called with withHit set (0x80021F80), which selects the branch that
     * allocates the hit (0x800C5C1C) before the node constructor stores it (0x800C53F0); nothing
     * later writes 0x14 (what RunAttackCallbacks calls only reads it). The one exception is the
     * hit's operator new (0x8001FC88) returning null when its fallback allocator fails; the
     * original does not handle that case either, since operator new stores to the block's words at
     * 0x0 and 0x4 even when the block is null. */
    bool fn_801B995C(Sonicteam::System::Geometry::Line segment, Vector3 *point, u32 *kind);
    bool fn_801B9B18(const UnkCarMoveBody_801BF70C *body, const UnkCarMoveWheel_801BF774 *wheel);
    bool fn_801B9BAC(Vector3 *hitPoint, Vector3 *ground, TVehicleBase *vehicle, Vector3 *position,
                     Vector3 *movement, UnkBitFlags_80014E04 *flags, const Vector3 *defaultGround,
                     float radius);
    void fn_801BC0E0(UnkCarMoveWheel_801BF774 *wheel, Vector3 *position, float dt);
    void fn_801BA5A8();
    void fn_801BA854(int flags, int group, float scaleX, float scaleY, float scaleZ);
    void fn_801BA770();
    void fn_801BAA4C();
    void fn_801BC284();
    void fn_801BF4E8();
    /* Clears the attack's third callback and releases its probe. Matching workaround: an inferred
     * inline member (name inferred), of which no copy is known. Three functions make the two calls
     * one after the other (USA (GUPE8P) 0x801BA5DC, 0x801BC440 and 0x801BF500), and one of them,
     * the short fn_801BF4E8, stays a call in the destructor (0x801BF59C), which the compiler does
     * only to a function that contains a call that could be expanded as well. It is a member of
     * this class and not of the attack's: the North American Xbox release loads the attack's
     * pointer for each of the two calls (0x242DBE and 0x242DD1). Revisit when a release with a
     * copy turns up. */
    void StopAttack();
    /* Lower and raise the first body's tilt, the angle at 0x6C + 0xC (fn_801BDFA8 turns by its
     * negative about the x axis), by 0x78 of the car kind's record per unit of dt: down to 0 and up
     * to the record's 0x74.
     * Matching workaround: two inferred inline members (names inferred), of which no copy is known.
     * fn_801BD55C has them expanded: at each of the three places it loads m_index and forms the
     * record's address again although it has that address in a register (USA (GUPE8P) 0x801BD5F4,
     * 0x801BD6B8 and 0x801BD770). The PS2 release (SLUS-21261, 0x40A180, 0x40A00C and 0x40A0D4) and
     * the North American Xbox release (0x243ED6, and 0x243F7B for the other two) do so too. Written
     * out with param, fn_801BD55C has 154 words instead of 169, and with s_params[m_index] it has
     * 172. With a second pointer to the record at each place 12 words differ. The code is the same
     * only when each place reads the body as m_bodies[0] as well, although body points to it: the
     * start of a function of its own, written out three times. Revisit when a release with
     * copies turns up. */
    void LowerTilt(float dt);
    void RaiseTilt(float dt);
    void fn_801BB01C();
    void fn_801BA618(u8 arg) const;
    RwFrame *fn_801BA6D4(int part) const;
    /* The clump of the model that part belongs to: a body model or a model of the row in use, by
     * the car kind's part table (name inferred). In the North American Xbox release it is a
     * function of its own (0x241770), which fn_801BA618 and fn_801BA6D4 call. Here both have it
     * expanded. fn_801BA6D4 stays a call in fn_801BA618 (USA (GUPE8P) 0x801BA690), because it
     * contains a call that could be expanded as well. */
    RpClump *GetPartClump(int part) const;
    float fn_801BCE58();
    Vector3 fn_801BD2F4(UnkCarMoveWheel_801BF774 *wheel, const Matrix34 *matrix);
    void fn_801BD55C(float dt);
    void fn_801BCEF4(UnkCarMoveWheel_801BF774 *wheel, const Vector3 *acceleration,
                     const Vector3 *normal, float dt);
    void fn_801BD0C8(UnkCarMoveWheel_801BF774 *wheel, const Vector3 *acceleration,
                     const Vector3 *normal, float dt);
    int fn_801BB698() const;
    void fn_801BB750();
    void fn_801BBFB0(UnkSphere_80021C04 *sphere, Vector3 *motion, const UnkSphere_80021C04 *other);
    void fn_801BC224(RpClump *clump);
    void fn_801BB3A8();
    void fn_801BB3F0(float dt);
    void fn_801BB834(float dt);
    void fn_801BC3F8();
    void fn_801BC484(float dt);
    void fn_801BC90C(float dt);
    void fn_801BD800(float dt);
    void fn_801BDA84();

    /* The attack callbacks fn_801BEE58 binds (0x801BB5F4 through fn_801B4D18, the other two
     * through fn_801B4D3C). */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

  public:
    /* fn_801BE8B0 adds one at the end of each update it does not skip; fn_801BB01C compares it
     * signed. */
    /* 0x000 */ int field_0x0;
    /* 0x004 */ UnkCarMoveBody_801BF70C m_bodies[2];
    /* 0x23C */ UnkCarMoveSub_801BF708 field_0x23C;
    /* The car kind's index into the parameter records (constructor argument). */
    /* 0x25C */ int m_index;
    /* The word of fn_80051734's object that fn_801BEE58 selects with its arg. */
    /* 0x260 */ u32 field_0x260;
    /* 0x264 */ TVehicleCar *m_car;
    /* 0x268 */ boost::shared_ptr<TVehicleCamera> field_0x268;
    /* 0x270 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> field_0x270;
    /* 0x278 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> field_0x278;
    /* Owned: fn_801BF4E8 deletes it. */
    /* 0x280 */ UnkVehicleAttack_801B4EBC *field_0x280;
    /* Vehicle::TVehicleCar::GetPosition returns these as its position and rotation. */
    /* 0x284 */ UnkCarMoveTransform_801B92D8 field_0x284;
    /* 0x29C */ int field_0x29C;
    /* The last value of field_0x29C that fn_801BC484 acted on. */
    /* 0x2A0 */ int field_0x2A0;
    /* A frame count that fn_801BC484 starts at 60 for value 5 of field_0x29C and counts down;
     * while it runs, no other value is acted on. */
    /* 0x2A4 */ int field_0x2A4;
    /* 0x2A8 */ UnkCarMoveSub_801BF6F0 field_0x2A8;
    /* Indexed by a slot (0x801BB34C). */
    /* 0x2C4 */ boost::shared_ptr<CollisionEffect> field_0x2C4[4];
    /* 0x2E4 */ AttackHitList m_hitList;

  private:
    /* Reconstruction safeguard: this object must not be copied. */
    TVehicleCarMove(const TVehicleCarMove &);
    TVehicleCarMove &operator=(const TVehicleCarMove &);
};
CHECK_OFFSETOF(Vehicle::TVehicleCarMove, m_hitList, 0x2E4);
CHECK_SIZEOF(Vehicle::TVehicleCarMove, 0x2F0);

} // namespace Vehicle

#endif
