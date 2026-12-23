#ifndef GAME_AIRSAUCER_H
#define GAME_AIRSAUCER_H

#include "Game/CharaColliAttack.h"
#include "Game/CharaColliMoveArgs.h"
#include "Game/PlayerBase.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkObject_8033377C.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/VehicleAttack.h"
#include "Game/fn_800979E8.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The path follower at 0xA0 of Vehicle::AirSaucer (placeholder name; USA (GUPE8P) constructor
 * 0x803345C4). Like UnkPathFollower_801B42E0, whose code has the same shape, it forwards to an
 * Impl that holds a PathCtrl (fn_80334480.cpp). The method names are inferred from that class.
 * The forwarding methods require the allocation in the constructor to have succeeded. */
class UnkObject_803345C4 {
  public:
    class Impl;

    UnkObject_803345C4();
    ~UnkObject_803345C4();

    /* Copies the cached position, forward and up vectors when attached; each output pointer may
     * be null (AirSaucer passes null for two of them at USA (GUPE8P) 0x801B187C). */
    void GetPose(Vector3 *position, Vector3 *forward, Vector3 *up) const;
    /* Moves along the attached path by distance and recomputes the pose. Returns false when no
     * path is attached or when fn_8001C91C reports the end of the path, and true while the
     * follower is still on it (AirSaucer keeps updating its pose while this is true). */
    bool Advance(float distance);
    /* Attaches to the nearest path near position along direction whose record has bit 0x200 or
     * 0x80000 set. Returns false when none is found, otherwise the result of Advance(0.0f), so a
     * false result can still leave the follower attached. Both pointers must be valid: they are
     * passed on to fn_8001CDA0 without a null test. */
    bool AttachNearest(const Vector3 *position, const Vector3 *direction);

    /* 0x0 */ boost::scoped_ptr<Impl> m_impl;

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
    virtual void SetPosition(const Vector3 *position, const UnkRotation3 *rotation);
    /* Sets both floats of the object at 0x98 to 10 (fn_801B6570, fn_801B6504), builds m_model
     * and m_attack, sets up the resources and the attack part and installs fn_801B0CD4 as the
     * CharaColliMove callback. */
    virtual void fn_801B634C();
    virtual void OnCommand(CharCommand *command);
    /* When m_attack exists, the hit object has an attack object (fn_800C3ED4) and there is a
     * rider, passes the hit to fn_800C40C4 with m_attack; otherwise takes the hit as a crash with
     * damage 2 (fn_801AF7B8). */
    virtual void fn_801B6348(UnkHitArgs_801B6348 &args);
    virtual void Update(float dt);
    /* After TVehicleBase's: replaces field_0x160 with sound 0x2043 and calls fn_801B115C. */
    virtual void fn_801B62C4(const boost::weak_ptr<CharInfo> &character);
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
    void fn_801AF7B8(float damage, const Vector3 *position, const Vector3 *normal);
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
    void fn_801AFA1C(float damage, const Vector3 *position, const Vector3 *direction);
    /* Creates m_attack with fn_801AF940 and fn_801AF8E8 as its callbacks (fn_801C08F0). */
    void fn_801AFB50();
    /* Replaces m_model with a new model of the description in AirSaucer.cpp and passes the matrix
     * of its frame 0 to the vehicle's effect task when there is one (fn_8034F250). */
    void fn_801AFF80();
    /* Destroys the model. Matching workaround: an inferred inline member (name inferred from
     * Walker's ReleaseModel). The destructor has the same statements, and fn_801AFF80 tests m_model
     * twice in a row (USA (GUPE8P) 0x801AFF9C and 0x801AFFA0) and stays a call in fn_801B634C
     * (0x801B25F8). Revisit when a release with a copy turns up. */
    void ReleaseModel();
    /* Slows field_0x18 down to 0.7 of itself while there is no rider and the object at 0x9C
     * reports fn_80333518. Always returns false; dt is not used. */
    bool fn_801B0014(float dt);
    void fn_801B006C(float dt);
    void fn_801B0154(float dt);
    bool fn_801B03A8(float dt);
    void fn_801B04AC(float dt);
    void fn_801B05FC(float dt);
    void fn_801B073C(float dt, const Vector3 *input);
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
    /* Passes the resources 0x51 and 0x52 (UnkResourceManager_800122D4::GetData with 3) to
     * fn_801B641C and fn_801B64B8 and clears the attack part's third callback and probe. */
    void fn_801B12EC();

    /* 0x09C */ UnkObject_8033377C *field_0x9C;
    /* 0x0A0 */ UnkObject_803345C4 field_0xA0;
    /* The ground probe (fn_800935B4) that Update makes each frame. */
    /* 0x0A4 */ UnkPlayerRecord_800A2FC8 field_0xA4;
    /* 0x0CC */ UnkWeaponModel_800631FC *m_model;
    /* 0x0D0 */ UnkVehicleAttack_801B4EBC field_0xD0;
    /* 0x0D4 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x0DC */ Vector3 field_0xDC;
    /* 0x0E8 */ Vector3 field_0xE8;
    /* 0x0F4 */ Vector3 field_0xF4;
    /* 0x100 */ float field_0x100;
    /* 0x104 */ float field_0x104;
    /* 0x108 */ float field_0x108;
    /* Cleared at the end of each update; AccelerateInputCommand adds its vector. */
    /* 0x10C */ Vector3 field_0x10C;
    /* 0x118 */ UnkRotation3 field_0x118;
    /* 0x124 */ Quat field_0x124;
    /* 0x134 */ Quat field_0x134;
    /* 0x144 */ UnkBitFlags_80014E04 field_0x144;
    /* 0x148 */ Vector3 field_0x148;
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
