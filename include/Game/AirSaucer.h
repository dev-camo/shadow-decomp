#ifndef GAME_AIRSAUCER_H
#define GAME_AIRSAUCER_H

#include "Game/CharaColliAttack.h"
#include "Game/CharaColliMoveArgs.h"
#include "Game/PlayerBase.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/VehicleAttack.h"
#include "Game/fn_800979E8.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 0x28-byte object that Vehicle::AirSaucer and Vehicle::Walker allocate in their constructors
 * and keep at 0x9C (placeholder name; USA (GUPE8P) constructor 0x8033377C, which receives the
 * vehicle, and destructor 0x8033372C). Only the vector at 0xC, which AirSaucer reads, is mapped.
 * The behaviour of the members is not established; they are named after their addresses, and the
 * meanings in the parameter names are inferred from AirSaucer's uses. */
class UnkObject_8033377C {
  public:
    explicit UnkObject_8033377C(Vehicle::TVehicleBase *vehicle);
    ~UnkObject_8033377C();

    bool fn_803334F0();
    bool fn_80333518();
    bool fn_80333540();
    void fn_80333568();
    /* AirSaucer passes the position to move from and the movement, both of which it reads back,
     * and its probes to ignore (or null). */
    void fn_80333590(Fn8040Vector3 *position, Fn8040Vector3 *movement, int arg2,
                     UnkContainer_80097D98 *ignored);
    void fn_80333700(bool value);
    void fn_80333708(float dt);

    /* 0x00 */ u8 field_0x0[0xC];
    /* 0x0C */ Fn8040Vector3 field_0xC;
    /* 0x18 */ u8 field_0x18[0x28 - 0x18];

  private:
    /* Copying is not recovered (declared only, as in C++03). */
    UnkObject_8033377C(const UnkObject_8033377C &);
    UnkObject_8033377C &operator=(const UnkObject_8033377C &);
};
CHECK_SIZEOF(UnkObject_8033377C, 0x28);

/* The one-word object at 0xA0 of Vehicle::AirSaucer (placeholder name): its constructor (USA
 * (GUPE8P) 0x803345C4) allocates a 0x80-byte object (constructor 0x803348C8) and keeps it at 0x0,
 * and its destructor is 0x803344EC. The behaviour of the members is not established. */
class UnkObject_803345C4 {
  public:
    UnkObject_803345C4();
    ~UnkObject_803345C4();

    /* Each output pointer may be null (AirSaucer passes null for two of them at USA (GUPE8P) 0x801B187C). */
    void fn_80334480(Fn8040Vector3 *arg0, Fn8040Vector3 *arg1, Fn8040Vector3 *arg2);
    bool fn_803344A4(float value);
    bool fn_803344C8(const Fn8040Vector3 *position, const Fn8040Vector3 *velocity);

    /* 0x0 */ void *field_0x0;

  private:
    /* Copying is not recovered (declared only, as in C++03). */
    UnkObject_803345C4(const UnkObject_803345C4 &);
    UnkObject_803345C4 &operator=(const UnkObject_803345C4 &);
};
CHECK_SIZEOF(UnkObject_803345C4, 0x4);

namespace Vehicle {

/* Vehicle::AirSaucer (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its
 * bases): the vehicle of the type "AirSaucer" (vehicle type 7), whose model is the weapon model
 * description in AirSaucer.cpp. Update steps m_state through seven states (0 to 6), with the
 * rider's presence, the flags in field_0x144 and the results of the objects at 0x9C and 0xA0
 * choosing the next one. The method names marked "(name inferred)", s_name and the member names
 * that are not placeholders are inferred, and so are the pointer and reference spellings of the
 * parameters. */
class AirSaucer : public TVehicleBase {
  public:
    explicit AirSaucer(int type);
    virtual ~AirSaucer();

    /* After TVehicleBase's: places m_model, clears field_0x18, copies m_position to field_0x64
     * and m_rotation to field_0x118, resets both quaternions, sets field_0x148 5 units above
     * m_position and sets bit 6 of field_0x144. */
    virtual void SetPosition(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Sets both floats of the object at 0x98 to 10 (fn_801B6570, fn_801B6504), builds m_model
     * and m_attack, sets up the resources and the attack part and installs fn_801B0CD4 as the
     * CharaColliMove callback. */
    virtual void fn_801B634C();
    virtual void OnCommand(CharCommand *command);
    /* When m_attack exists, the hit object has an attack object (fn_800C3ED4) and there is a
     * rider, passes the hit to fn_800C40C4 with m_attack; otherwise takes the hit as a crash with
     * damage 2 (fn_801AF7B8). */
    virtual void fn_801B6348(const UnkProbeIterator_80027374 &hit);
    virtual void Update(float dt);
    /* After TVehicleBase's: replaces field_0x160 with sound 0x2043 and calls fn_801B115C. */
    virtual void fn_801B62C4();
    /* After TVehicleBase's: releases field_0x160 and calls fn_801B12EC. */
    virtual void fn_801B6254();
    /* Returns true (TVehicleBase's returns false). */
    virtual bool fn_801B6234();
    /* Pass m_model to fn_800631D0, fn_800631AC, fn_80063178 (whose result fn_801B6214 returns),
     * fn_80063154, fn_80063130 and fn_8006310C (with fn_801B6208's parameters); fn_801B6210 and
     * fn_801B620C then call fn_801B4C4C and fn_801B4CA0 of field_0xD0. */
    virtual void fn_801B6220();
    virtual void fn_801B621C();
    virtual bool fn_801B6214();
    virtual void fn_801B6210();
    virtual void fn_801B620C();
    virtual void fn_801B6208(const Unk801A35ACParameters *parameters);

    /* The hooks of the type's descriptor print "AirSaucer::Initialize" and
     * "AirSaucer::Finalize"; Initialize also sets the flag byte of vehicle type 7 and adds seven
     * resources to the resource list (fn_8006B50C). */
    static void Initialize();
    static void Finalize();
    /* Allocates a saucer for the vehicle type and constructs it when the allocation succeeds
     * (name inferred). */
    static TVehicleBase *Create(int type);

    /* The third callback of field_0xD0: passes the hit to fn_801AFA1C and sets the result
     * (param.field_0x54) to 3 when fn_801B64F8 then returns 0 or less, otherwise to 1. */
    void fn_801AF750(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* A crash against a surface with the given normal. Nothing happens when the absolute dot
     * product of the normal with the up vector is above 0.087 (a surface within 85 degrees of
     * horizontal) or when the part of the direction of field_0x18 across the up vector is short
     * (squared length below 0.1). Otherwise damage is scaled by the speed (field_0x18's length /
     * 200, at most 3) and by how directly the saucer moves into the surface, and passed to
     * fn_801AFA1C. */
    void fn_801AF7B8(float damage, const Fn8040Vector3 *position, const Fn8040Vector3 *normal);
    /* The second callback of m_attack: a crash with damage 1, or 2 when the result
     * (param.field_0x54) is 1, at param.field_0x18 against the vector at param.field_0x58 when
     * that is set. */
    void fn_801AF8E8(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The first callback of m_attack: sets the damage (param.field_0x50) from the speed
     * (field_0x18's length / 100, at most 2), scaled by how directly the saucer moves against the
     * vector at param.field_0x58 when that is set, and rounded down. */
    void fn_801AF940(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Damage of 1 or more creates effect 0x17 at position and, when field_0x15C is not above 0,
     * subtracts it (rounded down) from the float of the object at 0x98, sets field_0x15C to 2 and
     * plays sound 0x2048 (rider vibration 4); damage above 0.3 gives rider vibration 1. The
     * vibration goes to the rider, when there is one, through fn_8034DF48. */
    void fn_801AFA1C(float damage, const Fn8040Vector3 *position, const Fn8040Vector3 *direction);
    /* Creates m_attack with fn_801AF940 and fn_801AF8E8 as its callbacks (fn_801C08F0). */
    void fn_801AFB50();
    /* Replaces m_model with a new model of the description in AirSaucer.cpp and passes the matrix
     * of its frame 0 to the vehicle's effect task when there is one (fn_8034F250). */
    void fn_801AFF80();
    /* Slows field_0x18 down to 0.7 of itself while there is no rider and the object at 0x9C
     * reports fn_80333518. Always returns false; dt is not used. */
    bool fn_801B0014(float dt);
    void fn_801B006C(float dt);
    void fn_801B0154(float dt);
    bool fn_801B03A8(float dt);
    void fn_801B04AC(float dt);
    void fn_801B05FC(float dt);
    void fn_801B073C(float dt, const Fn8040Vector3 *input);
    void fn_801B0910(float dt);
    void fn_801B0B64(float dt);
    /* The CharaColliMove callback: moves the rider (args.field_0x4) with the saucer and, unless
     * bit 3 of field_0x144 is set, moves the saucer from field_0x64 to m_position through the
     * object at 0x9C, ignoring the probe of args.field_0x0 when that record is valid. */
    void fn_801B0CD4(CharaColliMoveArgs &args);
    void fn_801B0E8C(float dt);
    /* Creates the saucer's probe sphere in the world (fn_800C7DEC, radius lbl_805EF7A4.y + 0.51)
     * and stores it at 0x18 of the object at 0x98 (fn_801B6470), clears the probe at 0x10 of that
     * object, passes the sphere to field_0xD0 and installs fn_801AF750 as the attack part's third
     * callback. */
    void fn_801B115C();
    /* Passes the resources 0x51 and 0x52 (fn_8001277C with 3) to fn_801B641C and fn_801B64B8 and
     * clears the attack part's third callback and probe. */
    void fn_801B12EC();

    /* 0x09C */ UnkObject_8033377C *field_0x9C;
    /* 0x0A0 */ UnkObject_803345C4 field_0xA0;
    /* The ground probe (fn_800935B4) that Update makes each frame. */
    /* 0x0A4 */ UnkPlayerRecord_800A2FC8 field_0xA4;
    /* 0x0CC */ UnkWeaponModel_800631FC *m_model;
    /* 0x0D0 */ UnkVehicleAttack_801B4EBC field_0xD0;
    /* 0x0D4 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x0DC */ Fn8040Vector3 field_0xDC;
    /* 0x0E8 */ Fn8040Vector3 field_0xE8;
    /* 0x0F4 */ Fn8040Vector3 field_0xF4;
    /* 0x100 */ float field_0x100;
    /* 0x104 */ float field_0x104;
    /* 0x108 */ float field_0x108;
    /* Cleared at the end of each update; AccelerateInputCommand adds its vector. */
    /* 0x10C */ Fn8040Vector3 field_0x10C;
    /* 0x118 */ UnkRotation3 field_0x118;
    /* 0x124 */ Fn8040Vector4 field_0x124;
    /* 0x134 */ Fn8040Vector4 field_0x134;
    /* 0x144 */ UnkBitFlags_80014E04 field_0x144;
    /* 0x148 */ Fn8040Vector3 field_0x148;
    /* 0x154 */ float field_0x154;
    /* 0x158 */ u8 field_0x158[0x15C - 0x158];
    /* Set to 2 by a hit that does damage; counts down in Update. */
    /* 0x15C */ float field_0x15C;
    /* 0x160 */ UnkSoundHandle_801D3DC8 field_0x160;
    /* 0x17C */ int m_state;

    static const char *s_name;
};
CHECK_SIZEOF(Vehicle::AirSaucer, 0x180);

} // namespace Vehicle

#endif
