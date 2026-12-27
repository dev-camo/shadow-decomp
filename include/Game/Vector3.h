#ifndef GAME_VECTOR3_H
#define GAME_VECTOR3_H

#include "layout_check.h"

/* Three floats: a position, a direction or a scale.
 *
 * The name comes from the game's EffCmdVector3Exec class, which handles the vector values of effect
 * commands. The names of the functions are inferred from what they do. Which of them are members is
 * known from the Xbox version of the game, where a member function receives its object in ecx: in
 * the North American release, Length is at 0x30EE10, operator+= at 0x274D0, operator+ at 0x130F0
 * and the free Dot at 0x13170. Sum, Difference and Product take no object there, so they could also
 * be free functions.
 *
 * The operators are inline functions that call the named ones. That shows in the game's code: a
 * call in the operand of an operator that is a statement of its own stays a call when it could be
 * expanded, while the arguments of a named function are expanded. */
struct Vector3 {
    Vector3() {}
    Vector3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    /* Matching workaround: the copy constructor and the assignment store the components through
     * Set. The original calls both of them (USA (GUPE8P) 0x800091EC and 0x800091D0). The game is
     * compiled with one level of inlining, which leaves an inline function that calls another one
     * as a call; with the stores written here, both are expanded everywhere. That the inner call is
     * to Set is inferred. Revisit when a source for the class's inline functions is found. */
    Vector3(const Vector3 &other) {
        Set(other.x, other.y, other.z);
    }
    Vector3 &operator=(const Vector3 &other) {
        Set(other.x, other.y, other.z);
        return *this;
    }
    Vector3 &operator+=(const Vector3 &other) {
        Add(other);
        return *this;
    }
    Vector3 &operator-=(const Vector3 &other) {
        Subtract(other);
        return *this;
    }
    /* Inferred: with Scale called directly, BkChibiChaos::Update is 1,968 bytes long, not the
     * original's 1,980. */
    Vector3 &operator*=(float factor) {
        Scale(factor);
        return *this;
    }
    /* Inferred: CollisionResultList::Size stays a call in the divisor (USA (GUPE8P) 0x8026F060). */
    Vector3 &operator/=(float divisor) {
        Scale(1.0f / divisor);
        return *this;
    }
    /* Inferred from the size of its user: with the five comparisons written out, fn_8001E9F8 is
     * 932 bytes long, not the original's 1,012. No release has a copy. */
    bool operator==(const Vector3 &other) const {
        return x == other.x && y == other.y && z == other.z;
    }

    void Set(float x_, float y_, float z_) {
        x = x_;
        y = y_;
        z = z_;
    }
    void Clear();
    void Add(const Vector3 &other);
    void Subtract(const Vector3 &other);
    void Scale(float factor);
    /* Scales the vector to length 1 and returns its previous length. A vector shorter than 1e-6
     * becomes zero, and the result is 0. */
    float Normalize();
    Vector3 Normalized() const;

    float Length() const;
    float LengthSquared() const;
    float Dot(const Vector3 &other) const;
    Vector3 Cross(const Vector3 &other) const;

    static Vector3 Sum(const Vector3 &left, const Vector3 &right);
    static Vector3 Difference(const Vector3 &left, const Vector3 &right);
    static Vector3 Product(const Vector3 &vector, float factor);

    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
};
CHECK_SIZEOF(Vector3, 0xC);

inline Vector3 operator+(const Vector3 &left, const Vector3 &right) {
    return Vector3::Sum(left, right);
}

inline Vector3 operator-(const Vector3 &left, const Vector3 &right) {
    return Vector3::Difference(left, right);
}

inline Vector3 operator-(const Vector3 &vector) {
    return Vector3(-vector.x, -vector.y, -vector.z);
}

inline Vector3 operator*(const Vector3 &vector, float factor) {
    return Vector3::Product(vector, factor);
}

inline Vector3 operator*(float factor, const Vector3 &vector) {
    return Vector3::Product(vector, factor);
}

inline Vector3 operator/(const Vector3 &vector, float divisor) {
    return Vector3::Product(vector, 1.0f / divisor);
}

inline float Dot(const Vector3 &left, const Vector3 &right) {
    return left.Dot(right);
}

inline Vector3 Cross(const Vector3 &left, const Vector3 &right) {
    return left.Cross(right);
}

/* Rotate the vector about one axis by an angle in radians. */
Vector3 RotateX(const Vector3 &vector, float angle);
Vector3 RotateY(const Vector3 &vector, float angle);
Vector3 RotateZ(const Vector3 &vector, float angle);
float Distance(const Vector3 &left, const Vector3 &right);
float DistanceSquared(const Vector3 &left, const Vector3 &right);

/* The vector (0, 0, 0), built at startup (name inferred). */
extern Vector3 g_zeroVector;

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

#endif
