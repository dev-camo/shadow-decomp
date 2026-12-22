#ifndef GAME_VECTOR3_H
#define GAME_VECTOR3_H

#include "Game/Vector2.h"
#include "layout_check.h"

struct Vector3 {
    Vector3() {}
    /* The original has an out-of-line copy of this constructor at 0x80008E1C in USA (GUPE8P), Japan
     * (GUPJ8P) and PAL (GUPP8P), directly after CameraModeMtnViewer's UnkSlot2 (0x80008DA8,
     * fn_80008DA8.cpp), which has its two lowest calls. It calls the copy at 48 places and stores
     * the components in place everywhere else. What follows each of the 48 calls fits a vector
     * constructed in the arguments of an inline function called as a statement of its own (the
     * expressions are inferred): the function that adds or subtracts a vector (26 places,
     * fn_8040CFF8 or fn_8040CE04 follows), the member-by-member assignment of a rotation (12), a
     * matrix copy (5, fn_8040C148 follows), a returned transform (2, fn_8040B67C is called with the
     * function's own result pointer), and wrappers of fn_8000A5D4 (2) and of fn_80010010 (1, not
     * identified). Measured with this compiler on DashPanel's hit callback and the AddVector and
     * SetPoints statements: an inline call that is the whole statement is expanded and the calls in
     * its arguments stay calls, while in a statement whose outermost call is this vector's copy
     * constructor or assignment (neither is expanded, see below) the vector constructor is
     * expanded. DashPanel's hit callback has both forms: the offset it adds to the position is
     * constructed by a call (0x800FFCCC), and the two vectors whose transformed copies initialise
     * named vectors are stored in place (0x800FFD8C, 0x800FFDBC). */
    Vector3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    /* The original calls the copy constructor (USA (GUPE8P) 0x800091EC) where a vector is
     * initialised from another, for example in the segment's copy constructor (0x80021DE4), and
     * the assignment (0x800091D0) where an existing vector is overwritten, for example in the
     * segment's assignment (0x8002CCF0) and when PopFooting's UpdateCharInfoPosition stores a
     * transformed result (0x8022BD28); which of the two is which is inferred from the segment's
     * members. Not every copy goes through them: fn_800C9F14 copies a position component by
     * component (0x800C9F18-0x800C9F34).
     * Both are inline functions that the original calls out of line. Their copies directly
     * follow CameraModeMtnViewer's UnkSlot1 (0x80008E2C, fn_80008DA8.cpp), which has the lowest
     * call of each in the game, and together with the copy of operator*(vector, float)
     * (0x800091A4) they are in reverse order of their first calls in it (0x80009040, 0x80008ED4,
     * 0x80008E94). This compiler puts the out-of-line copies of inline functions there: after
     * the function that first calls them.
     * Matching workaround: both bodies store the components through Set. The game is compiled
     * with an inline depth of one, where a function whose body calls an inline function is not
     * expanded at its uses (measured: at a depth of two both members are expanded at every use
     * and have no copies). With the stores written in the bodies, both are expanded at every
     * use. That the inner call is to Set is inferred: Set is the type's own inline member with
     * these stores, and it gives the seven instructions of each copy. Inline functions that
     * copy or assign a vector then stay calls as well, as in the original:
     * ContainerBehavior::GetPosition (0x800EF448), the assignment of ScatteringRing's record
     * (0x8011B0F0) and the constructor of EggBalloon's parameter block (0x80145B58). Revisit
     * when the original vector header or a name source for its members is found. */
    Vector3(const Vector3 &other) {
        Set(other.x, other.y, other.z);
    }
    Vector3 &operator=(const Vector3 &other) {
        Set(other.x, other.y, other.z);
        return *this;
    }
    /* Stores the three components (name inferred): the arguments are evaluated before the first
     * store, as the original does where a vector is assigned in place. */
    void Set(float x_, float y_, float z_) {
        x = x_;
        y = y_;
        z = z_;
    }
    /* Whether all three components are equal (name inferred): fn_8001E9F8 compares triangle
     * vertices this way, each test giving a bool that it then branches on. */
    bool operator==(const Vector3 &other) const {
        return x == other.x && y == other.y && z == other.z;
    }

    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
};
CHECK_SIZEOF(Vector3, 0xC);

/* Three components about the x, y and z axes (placeholder name; the original type name is
 * unknown). Their unit depends on the use: radians in CharInfo::m_rotation, degrees in
 * UnkOwnerRecord_800C9D24::rotation (fn_800C9ED4 converts them), angular rates in
 * UnkMeteorsParams_8021FCE4::m_rotateSpeed. It is a type of its own because the original copies
 * these values inline, member by member, in places where it copies positions and directions
 * through the out-of-line copy members of Vector3: for example by value to fn_8001DB08,
 * in the rotation-vector interpolation fn_8040F16C, and in the EnergyCoreTask constructor, which
 * does both one after the other. This is not universal: fn_804173A8 copies the angles it stores
 * through the assignment (0x800091D0 at 0x804173E8). */
struct UnkRotation3 {
    UnkRotation3() {}
    UnkRotation3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    UnkRotation3(const Vector2 &angles, float z_) : x(angles.x), y(angles.y), z(z_) {}
    /* Stores the three components (name inferred), as Vector3::Set does. */
    void Set(float x_, float y_, float z_) {
        x = x_;
        y = y_;
        z = z_;
    }

    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
};
CHECK_SIZEOF(UnkRotation3, 0xC);

#endif
