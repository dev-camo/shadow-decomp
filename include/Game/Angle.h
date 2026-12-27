#ifndef GAME_ANGLE_H
#define GAME_ANGLE_H

#include "layout_check.h"

/* Two angles in radians: the pitch (about the x axis) and the yaw (about the y axis) of a direction
 * (name inferred, see Angle3).
 *
 * This is not Vector2, although both are two floats: the game has two functions that clear two
 * floats. Vector2's is at 0x8040CC5C in USA (GUPE8P); this one is at 0x8040E988, beside Angle3's,
 * and its six call sites all clear angles. In one of them, Player::Shadow::HeadRotation::Update,
 * the value that is cleared also receives ForwardToAngles's result. The zero values are two
 * variables as well: g_zeroVector2 is Vector2's, and g_zeroRotation2 lies beside Angle3's. */
struct Angle2 {
    /* Sets both angles to zero, as Angle3's does. That it does is inferred: every value that Clear
     * is called on has been set to zero before. */
    Angle2() : x(0.0f), y(0.0f) {}
    void Clear();

    /* 0x00 */ float x;
    /* 0x04 */ float y;
};
CHECK_SIZEOF(Angle2, 0x8);

/* Three angles about the x, y and z axes. The name is inferred: the game's SetAngleCommand (class
 * name from RTTI) carries one of these, and an unstripped PS2 binary of Sonic Heroes has a type of
 * three float angles with the name sRealAngle3.
 *
 * The unit depends on the use: radians in CharInfo::m_rotation, degrees in
 * SetAdapterRecord::rotation (SetAdapter::GetRotation converts them), angular rates in
 * UnkMeteorsParams_8021FCE4::m_rotateSpeed. It is a type of its own because the original copies
 * these values inline, member by member, in places where it copies positions and directions through
 * the out-of-line copy members of Vector3: for example by value to LoadTransformedPath, in the
 * interpolation SlerpRotation, and in the EnergyCoreTask constructor, which does both one after the
 * other. This is not universal: stMtnSetPositionAndRotation copies the angles it stores through the
 * assignment (0x800091D0 at 0x804173E8). */
struct Angle3 {
    /* Unlike Vector3's, this default constructor sets the components to zero. Its copy is at
     * 0x80147830 in USA (GUPE8P), where EggBalloon and BkChaos pass it to __construct_array, and at
     * 0x291AE0 in the PS2 release (SLUS-21261). */
    Angle3() : x(0.0f), y(0.0f), z(0.0f) {}
    Angle3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    Angle3(const Angle2 &angles, float z_) : x(angles.x), y(angles.y), z(z_) {}
    /* Stores the three components (name inferred), as Vector3::Set does. */
    void Set(float x_, float y_, float z_) {
        x = x_;
        y = y_;
        z = z_;
    }
    /* A member function, like Angle2's: in the North American Xbox release both take the object in
     * ecx (0x3272D0 and 0x3272C0). Vector3::Clear and Vector2::Clear are the same two functions
     * there, because that release's linker folds functions with equal code. The names are
     * inferred. */
    void Clear();

    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
};
CHECK_SIZEOF(Angle3, 0xC);

/* The rotation whose three angles are 0, built at startup (name inferred). Beside it lies the same
 * for two angles, g_zeroRotation2, which nothing uses. */
extern Angle3 g_zeroRotation;

/* Single angles in radians (names inferred). */

/* Returns the angle wrapped by whole turns into the range from -pi to pi. */
float NormalizeAngle(float angle);
/* Returns the angle wrapped by whole turns into the range from 0 to 2 * pi. */
float NormalizeAnglePositive(float angle);

#endif
