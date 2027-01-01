#ifndef GAME_VEHICLE_WALKER_H
#define GAME_VEHICLE_WALKER_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliMoveArgs.h"
#include "Game/Player/GroundRecord.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Vehicle/VehicleBase.h"
#include "Game/System/BitSet.h"
#include "Game/Common/AttackHitList.h"
#include "Game/Vehicle/WalkerModel.h"
#include "Game/Vehicle/VehicleCharaColli.h"
#include "Game/Vehicle/WalkerCannonModel.h"
#include "Game/Vehicle/VehicleAttack.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

/* Vehicle::Walker (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its bases): the
 * walker without a cannon (Kind::Walker) and with one (Kind::WalkerCannon). It walks, jumps and
 * hovers. The names of its functions, members, states and flags are inferred, and so are the
 * pointer and reference spellings of the parameters. OnStart builds the model. SetTransform, Update
 * and the functions that hand on to the model need it and do not test it. */
class Walker : public TVehicleBase {
  public:
    /* The numbers of m_state. */
    enum State {
        STATE_GROUND = 0,
        STATE_JUMP = 1,
        STATE_FALL = 2,
        STATE_LAND = 3,
        STATE_DAMAGE = 4,
        STATE_HOVER = 5
    };

    /* Bit numbers in m_moveFlags. OnStart also sets bit 1, which nothing reads. */
    enum MoveFlag {
        FLAG_APPLY_GRAVITY = 0,
        /* The next two end when the driver releases the jump button or gets off. */
        FLAG_JUMP_THRUST = 2, /* pushes the walker further up for at most 1.25 seconds */
        FLAG_HOVER = 3,       /* slows the fall and the movement across it */
        /* The requests come from the driver's commands and last until the end of the update. */
        FLAG_GET_OFF_REQUEST = 4,
        FLAG_JUMP_REQUEST = 5,
        FLAG_HOVER_REQUEST = 6,
        FLAG_POSITION_SET = 7 /* nothing reads it */
    };

    explicit Walker(Kind::Id kind);
    virtual ~Walker();

    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* The driver sits at frame 1 of the model. */
    virtual void GetSeatTransform(Vector3 *position, Angle3 *rotation);
    /* The health is 8, or 40 while two players play. */
    virtual void OnStart();
    virtual void OnCommand(CharCommand *command);
    /* Empty, like TVehicleBase's, which it does not call. */
    virtual void OnCollision(CollisionEventArgs &args);
    virtual void Update(float dt);
    /* Gives m_vehicleAttack a sphere and the callbacks below. */
    virtual void StartDriving(const boost::weak_ptr<CharInfo> &character);
    virtual void StopDriving();
    /* Whether this is a Kind::WalkerCannon. */
    virtual bool HasWeapon();
    virtual bool DisappearsWhenIdle();
    virtual bool ProvidesDriverMotionFrame();
    /* The frame of the model's motion. */
    virtual float GetDriverMotionFrame();
    /* The next six go to the model and to the cannon; only IsBlinking asks just the model. */
    virtual void StartBlink();
    virtual void StopBlink();
    virtual bool IsBlinking();
    virtual void Hide();
    virtual void Show();
    virtual void SetMaterialParam(const MaterialParam *parameters);

    /* The hooks of the type's descriptor print "Walker::Initialize" and "Walker::Finalize";
     * Initialize also makes Kind::Walker available (Vehicle::SetAvailable) and requests the model's
     * resources (WalkerModel::RequestWalkerResources) and the two files of CreateIdleColli. */
    static void Initialize();
    static void Finalize();
    /* Allocates a walker for the vehicle kind and constructs it when the allocation succeeds
     * (name inferred). */
    static TVehicleBase *Create(Kind::Id kind);

    /* The damage callback of m_vehicleAttack. A falling walker blocks hits from below by attacks
     * with a strength of ATTACK_LEVEL_1 or more. Any other hit goes to ApplyDamage; the result is
     * ATTACK_RESULT_DESTROYED when no health is left, otherwise ATTACK_RESULT_DAMAGED. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The callback of m_vehicleAttack after a hit. Empty. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The callback of m_vehicleAttack before a hit. Only a falling walker hits something, and only
     * below itself: with a damage of 4 straight down and its own speed. Any other hit is cancelled,
     * and so is one on an attack object that is still in m_hitList. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Damage below 1 has no effect. Otherwise COMMON_EFFECT_VEHICLE_HIT starts at position, which
     * must not be null. Unless m_damageTimer still runs from the last time, the walker also loses
     * the health, goes to STATE_DAMAGE and gives the driver, if there is one, a vibration. */
    void ApplyDamage(float damage, const Vector3 *position, const Vector3 *direction);
    /* The CharaColliMove callback: moves and turns the walker with the surface that it stands on.
     * The sweep of that movement ignores the surface's own collision object. args.m_owner must hold
     * the walker; it is not tested. */
    void OnMoveWithSurface(CharaColliMoveArgs &args);
    /* Sweeps the walker from m_previousPosition to m_position (VehicleCharaColli::Move). On the
     * ground m_velocity then becomes the movement that is left, per second. */
    void MoveWithCollision(float dt);
    /* The collision objects of TVehicleBase. While the walker is driven, HitColli is a sphere and
     * there is no RideColli. Otherwise they come from JV_COL_HIT0.CCL (RideColli) and
     * JV_COL_HIT1.CCL. */
    void CreateDrivenColli();
    void CreateIdleColli();
    /* Update calls the one of m_state. */
    void UpdateGround(float dt);
    void UpdateJump(float dt);
    void UpdateFall(float dt);
    void UpdateLand(float dt);
    void UpdateDamage(float dt);
    void UpdateHover(float dt);
    /* Places the model with its origin s_rideHeight below m_position, measured along the walker's
     * own axis, and advances it and the cannon by dt. */
    void UpdateModel(float dt);
    /* Replaces the model and, for Kind::WalkerCannon, the cannon on the model's frame 3. The
     * vehicle's effect follows frame 0. */
    void CreateModel();
    /* Destroys the model and the cannon. The North American Xbox release has a copy of it
     * (0x254DF0), which the destructor and CreateModel call. CreateModel tests m_model twice in a
     * row (USA (GUPE8P) 0x801ACBB0 and 0x801ACBB4), once itself and once here. */
    void ReleaseModel();
    /* Turns the walker towards m_input by 125 degrees per second, but at most half of the way in
     * one update, and lets the driver look there. */
    void TurnTowardInput(float dt);
    /* Adds gravity, the lift of FLAG_HOVER and the driver's input to m_acceleration and moves the
     * walker with it, along the up vector and across it with a drag each. */
    void IntegrateMotion(float dt);

    /* 0x09C */ WalkerCannonModel *m_cannon; /* null for Kind::Walker */
    /* 0x0A0 */ WalkerModel *m_model;
    /* 0x0A4 */ Attack m_vehicleAttack;
    /* 0x0A8 */ VehicleCharaColli *m_charaColli;
    /* The ground below the walker, for its shadow. */
    /* 0x0AC */ GroundRecord m_ground;
    /* 0x0D4 */ int m_state; /* State */
    /* 0x0D8 */ int m_step;  /* the step within the state */
    /* Starts at 0 in each state; STATE_JUMP measures the time of its thrust with it. */
    /* 0x0DC */ float m_stateTime;
    /* 0x0E0 */ float m_inputAcceleration;
    /* 0x0E4 */ float m_dragAcross;
    /* 0x0E8 */ float m_dragAlong;
    /* 0x0EC */ Vector3 m_up;
    /* The sum of the AccelerateInputCommands since the last update. */
    /* 0x0F8 */ Vector3 m_input;
    /* 0x104 */ BitSet32 m_moveFlags; /* MoveFlag */
    /* The seconds after a damage in which the walker blinks and takes no further damage. */
    /* 0x108 */ float m_damageTimer;
    /* The attack objects that the walker has hit in the last updates. */
    /* 0x10C */ AttackHitList m_hitList;

    static const char *s_name;

  private:
    /* Inline helper inferred: its three stores follow each other at every change of state. */
    void ChangeState(int state) {
        m_state = state;
        m_step = 0;
        m_stateTime = 0.0f;
    }
};
CHECK_SIZEOF_GC(Vehicle::Walker, 0x118);
CHECK_SIZEOF_PS2(Vehicle::Walker, 0x160);

/* Kind::WalkerCannon also builds a Vehicle::Walker. It has its own name, hooks and creation
 * function, which no RTTI names (struct and member names inferred). */
struct WalkerCannon {
    /* Print "WalkerCannon::Initialize" and "WalkerCannon::Finalize"; Initialize also makes
     * Kind::WalkerCannon available (Vehicle::SetAvailable) and adds the model's resources
     * (WalkerModel::RequestWalkerCannonResources) and the collision files of the walker
     * (JV_COL_HIT0.CCL and JV_COL_HIT1.CCL) to the resource requests. */
    static void Initialize();
    static void Finalize();
    /* Allocates a walker for the vehicle kind and constructs it when the allocation succeeds
     * (name inferred). */
    static TVehicleBase *Create(Kind::Id kind);

    static const char *s_name;
};

} // namespace Vehicle

#endif
