#ifndef GAME_VEHICLE_CARTYPES_H
#define GAME_VEHICLE_CARTYPES_H

/* The numbers that Vehicle::TVehicleCar, Vehicle::TVehicleCarMove and Vehicle::CarDriverMotions
 * share. They are enumerations: the PS2 release (SLUS-21261) takes a car type (0x442BBC), a driver
 * motion (0x442BB4), a damage level (0x401FC4), the two kinds of models (0x4022A0 and 0x402534) and
 * a part (0x406B14) as one byte each. The names are inferred, most of them from the names of the
 * models and motions in vehicleResource.one. */
namespace Vehicle {

/* TVehicleCarMove::GetCarType gives it for the vehicle's kind. The names are those of the four
 * parameter records in TVehicleCarMove.cpp ("Jeep", "Open", "GUN" and "BIKE"). */
enum CarType {
    CAR_TYPE_JEEP = 0, /* Kind::NormalCar */
    CAR_TYPE_OPEN = 1, /* Kind::OpenCar */
    CAR_TYPE_GUN = 2,  /* Kind::ArmedCar */
    CAR_TYPE_BIKE = 3  /* Kind::Bike */
};

/* How much a car is damaged. The numbers are those in the file names of its models, for example
 * JEEPBODYDAMAGE0.DFF. */
enum CarDamageLevel {
    CAR_DAMAGE_0 = 0, /* at least two thirds of the health are left */
    CAR_DAMAGE_1 = 1, /* at least one third */
    CAR_DAMAGE_2 = 2,
    CAR_DAMAGE_LEVEL_COUNT = 3
};

/* The models that a car keeps whatever its damage level is. */
enum CarCommonModel {
    CAR_COMMON_MODEL_HANDLE = 0, /* the bike's is its whole body */
    CAR_COMMON_MODEL_TIRES = 1,
    CAR_COMMON_MODEL_HEADLIGHT = 2, /* only the bike has one */
    CAR_COMMON_MODEL_COUNT = 3
};

/* The models that a car has once for each damage level. */
enum CarDamageModel {
    CAR_DAMAGE_MODEL_BODY = 0, /* the bike has none */
    CAR_DAMAGE_MODEL_LIGHTS = 1,
    CAR_DAMAGE_MODEL_LIGHTS_OFF = 2, /* the armed car has none */
    CAR_DAMAGE_MODEL_COUNT = 3
};

/* The numbered frames of a car's models (VehicleCarKindData::m_parts). The bike has one tire at the
 * front and one at the rear; they are the two left ones here. The movement asks for the tires, the
 * seat, the brake lights and the handlebar; nothing asks for the others. */
enum CarPart {
    CAR_PART_FRONT_RIGHT_TIRE = 0,
    CAR_PART_FRONT_LEFT_TIRE = 1,
    CAR_PART_REAR_RIGHT_TIRE = 2,
    CAR_PART_REAR_LEFT_TIRE = 3,
    /* Below the tires, at the height of the ground. */
    CAR_PART_FRONT_RIGHT_GROUND = 4,
    CAR_PART_FRONT_LEFT_GROUND = 5,
    CAR_PART_REAR_RIGHT_GROUND = 6,
    CAR_PART_REAR_LEFT_GROUND = 7,
    CAR_PART_SEAT = 8,
    CAR_PART_HANDLE_POINT = 9, /* a point on the handle */
    CAR_PART_BRAKE_LIGHTS = 10,
    CAR_PART_HANDLEBAR = 11, /* only the bike has one; it carries the headlight */
    CAR_PART_COUNT = 12
};

/* What the driver of a car plays. The motions in VHICLEMOTION.MTP end in "cruz", "cruz_b",
 * "cruz_l", "cruz_r", "dam" and "idle". */
enum CarDriverMotion {
    CAR_DRIVER_MOTION_CRUISE = 0,
    CAR_DRIVER_MOTION_CRUISE_BACK = 1,
    CAR_DRIVER_MOTION_CRUISE_LEFT = 2,
    CAR_DRIVER_MOTION_CRUISE_RIGHT = 3,
    CAR_DRIVER_MOTION_DAMAGE = 4,
    CAR_DRIVER_MOTION_IDLE = 5,
    CAR_DRIVER_MOTION_COUNT = 6
};

} // namespace Vehicle

#endif
