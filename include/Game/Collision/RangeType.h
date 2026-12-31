#ifndef GAME_COLLISION_RANGETYPE_H
#define GAME_COLLISION_RANGETYPE_H

/* The types of the ranges (RangeBase.h). "Range type" is the developers' word: the parameter
 * with which the gadgets SET_SE_LOOP and SET_SE_ONESHOT choose the shape of their range is called
 * "RangeType". The set camera editor in the North American Xbox release prints "Sphere", "Box",
 * "Capsule", "Cylinder" and "Plane" for the values 0 to 4 (table at 0x500E34). The names of the
 * enumeration's values are inferred from these texts and from the range classes. */
enum RangeType {
    /* A triangle of the land. Only a result of a query has it; it cannot be described. */
    RANGE_TRIANGLE = -1,
    RANGE_SPHERE = 0,
    RANGE_BOX = 1,
    RANGE_CAPSULE = 2,
    RANGE_CYLINDER = 3,
    RANGE_PLANE = 4
};

#endif
