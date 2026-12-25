#ifndef GAME_WALKER_H
#define GAME_WALKER_H

#include "Game/CharaColliAttack.h"
#include "Game/CharaColliMoveArgs.h"
#include "Game/PlayerBase.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkHitList_803555CC.h"
#include "Game/WalkerModel.h"
#include "Game/UnkObject_8033377C.h"
#include "Game/UnkObject_80347A18.h"
#include "Game/VehicleAttack.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

/* Vehicle::Walker (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its bases):
 * the vehicle of the kinds "Walker" (vehicle kind 5) and "WalkerCannon" (vehicle kind 6), which
 * share this class. Its model is the object at 0xA0; the cannon kind also has the object at 0x9C,
 * built on the model's frame 3. Update steps m_state through six states (0 to 5), each of which
 * counts its own steps in m_step. The constructor leaves m_model null and allocates the object
 * at 0xA8; fn_801B634C builds the model, which Update, the placement (fn_801ACAB0) and the
 * members that forward to the model then use without a test. Update also needs the object at
 * 0xA8: it tests it before fn_80333708 but calls its fn_80333518 without a test. The method
 * names marked "(name inferred)", s_name and the member names that are not placeholders are
 * inferred, and so are the pointer and reference spellings of the parameters. */
class Walker : public TVehicleBase {
  public:
    explicit Walker(int kind);
    virtual ~Walker();

    /* After TVehicleBase's: places the model (fn_801ACAB0 with 0), copies m_position to
     * field_0x64 and sets bit 7 of field_0x104. */
    virtual void SetPosition(const Vector3 *position, const UnkRotation3 *rotation);
    /* The position and rotation of the model's frame 1, when there is a model. Either output
     * pointer may be null. */
    virtual void GetPosition(Vector3 *position, UnkRotation3 *rotation);
    /* Sets both floats of the object at 0x98 (fn_801B6570, fn_801B6504) to 40 when
     * g_gameState.currentStage.isTwoPlayer is set and to 8 otherwise, builds the model
     * (fn_801ACB94), sets bits 0 and 1 of field_0x104, sets up the resources (fn_801ADCA8),
     * installs fn_801AD8F4 as the CharaColliMove callback and enters state 0. */
    virtual void fn_801B634C();
    virtual void OnCommand(CharCommand *command);
    /* Does nothing. TVehicleBase's version is empty too, and this one does not call it. */
    virtual void fn_801B6348(UnkHitArgs_801B6348 &args);
    virtual void Update(float dt);
    /* After TVehicleBase's: enters state 0, creates the attack probe and passes it with
     * fn_801AD700, fn_801AD6FC and fn_801AD61C as its callbacks to field_0xA4, plays sound
     * 0x204A, sets flag 0 of the cannon when there is one and creates the probe sphere
     * (fn_801ADB50). */
    virtual void fn_801B62C4(const boost::weak_ptr<CharInfo> &character);
    /* After TVehicleBase's: clears bits 2 and 3 of field_0x104, clears the attack part's third
     * callback and probe, clears flags 0 and 1 of the cannon when there is one and sets up the
     * resources again (fn_801ADCA8). */
    virtual void fn_801B6254();
    /* Whether the vehicle kind is 6 (WalkerCannon). */
    virtual bool fn_801B624C();
    /* Return true (TVehicleBase's return false). */
    virtual bool fn_801B6234();
    virtual bool fn_801B622C();
    /* The model's GetMotionFrame. */
    virtual float fn_801B6224();
    /* Pass to the model (and, but for fn_801B6214, to the cannon when there is one): StartBlink
     * (cannon flag 3); StopBlink (cannon fn_8034781C); IsBlinking; Hide (cannon fn_803477F8);
     * Show (cannon fn_803477D4); the parameters (WalkerModel::SetMaterialParam, cannon
     * UnkObject_80347A18::SetMaterialParam). */
    virtual void fn_801B6220();
    virtual void fn_801B621C();
    virtual bool fn_801B6214();
    virtual void fn_801B6210();
    virtual void fn_801B620C();
    virtual void SetMaterialParam(const MaterialParam *parameters);

    /* The hooks of the type's descriptor print "Walker::Initialize" and "Walker::Finalize";
     * Initialize also sets the flag byte of vehicle kind 5 and adds the model's resources
     * (WalkerModel::RequestWalkerResources) and the resources 0x2E and 0x2F to the resource
     * requests. */
    static void Initialize();
    static void Finalize();
    /* Allocates a walker for the vehicle kind and constructs it when the allocation succeeds
     * (name inferred). */
    static TVehicleBase *Create(int kind);

    /* The attack part's third callback: unless state 2 lets the hit pass (see below), passes the
     * hit to fn_801AD7DC and sets the result (param.field_0x54) to 3 when fn_801B64F8 then
     * returns 0 or less, otherwise to 1. In state 2, a hit from an attack object whose word at
     * 0x38 is 1 or more and below m_position sets the result to 5 instead. */
    void fn_801AD61C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack part's second callback; does nothing. */
    void fn_801AD6FC(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack part's first callback. When the weak attack reference param.field_0x8 is live,
     * it sets param.field_0x30 (the hit is ignored) if field_0x10C already holds that attack,
     * records the attack in field_0x10C, and returns if param.field_0x30 is set, also when it was
     * set before the call and the attack is new. With an expired reference the list and that
     * early return are skipped. Then param.field_0x30 is set when the state is not 2 or when the
     * hit (param.field_0x18) is not below m_position; otherwise the damage (param.m_damage) is
     * set to 4, param.field_0x4C to the speed (field_0x18's length) and param.field_0x34 to
     * (0, -1, 0). */
    void fn_801AD700(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Damage of 1 or more creates effect 0x17 at position and, when field_0x108 is not above 0,
     * enters state 4, subtracts it from the float of the object at 0x98, sets field_0x108 to 2,
     * plays sound 0x2052 and gives the rider, when there is one, vibration 4 (fn_8034DF48). */
    void fn_801AD7DC(float damage, const Vector3 *position, const Vector3 *direction);
    /* The CharaColliMove callback: moves the rider (args.field_0x4, which must be live: it is not
     * tested) with the walker and moves the walker from field_0x64 to m_position through the
     * object at 0xA8, ignoring the probe of args.field_0x0 when that record is valid. */
    void fn_801AD8F4(CharaColliMoveArgs &args);
    /* Moves the walker from field_0x64 to m_position through the object at 0xA8; when that
     * reports fn_80333518 and dt is not near zero, field_0x18 becomes the movement over dt. */
    void fn_801ADA88(float dt);
    /* Creates the walker's probe sphere in the world (fn_800C7DEC, radius lbl_805EF77C + 0.51)
     * and stores it at 0x18 of the object at 0x98 (fn_801B6470), and clears the probe at 0x10 of
     * that object. */
    void fn_801ADB50();
    /* Passes the resources 0x2E and 0x2F (ResourceManager::GetData with RESOURCE_VEHICLE) to
     * fn_801B641C and fn_801B64B8. */
    void fn_801ADCA8();
    /* The steps of the states 0 to 5 (Update calls them). */
    void fn_801AD59C(float dt);
    void fn_801AD3BC(float dt);
    void fn_801AD338(float dt);
    void fn_801AD2AC(float dt);
    void fn_801AD228(float dt);
    void fn_801AD158(float dt);
    /* Places the model lbl_805EF77C along the walker's local down from m_position (the offset
     * (0, -lbl_805EF77C, 0) is turned by m_rotation before it is added), with m_rotation, and
     * advances it and the cannon by dt. Needs the model. */
    void fn_801ACAB0(float dt);
    /* Replaces the model and the cannon (the cannon only for vehicle kind 6, on the model's
     * frame 3) and passes the matrix of the model's frame 0 to the vehicle's effect task when
     * there is one (fn_8034F250). */
    void fn_801ACB94();
    /* Destroys the model and the cannon. The North American Xbox release has a copy of this
     * function (0x254DF0), which the destructor and fn_801ACB94 call; the name is inferred.
     * fn_801ACB94 tests m_model twice in a row (USA (GUPE8P) 0x801ACBB0 and 0x801ACBB4), once
     * itself and once here. */
    void ReleaseModel();
    /* Turns m_rotation.y towards the direction of field_0xF8 and, when there is a rider, tells
     * it to look 300 units ahead in that direction. Nothing happens when field_0xF8 is
     * (nearly) zero. */
    void fn_801ACC84(float dt);
    void fn_801ACE34(float dt);

    /* 0x09C */ UnkObject_80347A18 *m_cannon;
    /* 0x0A0 */ WalkerModel *m_model;
    /* 0x0A4 */ UnkVehicleAttack_801B4EBC field_0xA4;
    /* 0x0A8 */ UnkObject_8033377C *field_0xA8;
    /* The ground probe (fn_800935B4) that Update makes each frame. */
    /* 0x0AC */ UnkPlayerRecord_800A2FC8 field_0xAC;
    /* 0x0D4 */ int m_state;
    /* The step within the state. */
    /* 0x0D8 */ int m_step;
    /* Cleared on each change of state. */
    /* 0x0DC */ float field_0xDC;
    /* 0x0E0 */ float field_0xE0;
    /* 0x0E4 */ float field_0xE4;
    /* 0x0E8 */ float field_0xE8;
    /* 0x0EC */ Vector3 field_0xEC;
    /* Cleared at the end of each update; AccelerateInputCommand adds its vector. */
    /* 0x0F8 */ Vector3 field_0xF8;
    /* 0x104 */ UnkBitFlags_80014E04 field_0x104;
    /* Set to 2 by a hit that does damage; counts down in Update. */
    /* 0x108 */ float field_0x108;
    /* 0x10C */ UnkHitList_803555CC field_0x10C;

    static const char *s_name;

  private:
    /* Enters state and clears m_step and field_0xDC (inline helper inferred: the three stores
     * follow each other at every change of state). */
    void ChangeState(int state) {
        m_state = state;
        m_step = 0;
        field_0xDC = 0.0f;
    }
};
CHECK_SIZEOF(Vehicle::Walker, 0x118);

/* The kind "WalkerCannon" (vehicle kind 6) builds a Vehicle::Walker; it has its own name, hooks
 * and creation function, which no RTTI names (struct and member names inferred). */
struct WalkerCannon {
    /* Print "WalkerCannon::Initialize" and "WalkerCannon::Finalize"; Initialize also sets the
     * flag byte of vehicle kind 6 and adds the model's resources
     * (WalkerModel::RequestWalkerCannonResources) and the resources 0x2E and 0x2F to the resource
     * requests. */
    static void Initialize();
    static void Finalize();
    /* Allocates a walker for the vehicle kind and constructs it when the allocation succeeds
     * (name inferred). */
    static TVehicleBase *Create(int kind);

    static const char *s_name;
};

} // namespace Vehicle

#endif
