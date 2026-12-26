#ifndef GAME_PLAYERBASE_H
#define GAME_PLAYERBASE_H

#include "Game/Callback.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliMoveArgs.h"
#include "Game/EffectKage.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/PlayerStatus.h"
#include "Game/PlayerTargetBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkCharacterId.h"
#include "Game/fn_800979E8.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Task;

class CharCommand;
struct Fn8040DB6CEntry;
class UnkPlayerHistory_800A83D0;
struct UnkPlayerRecord_80078CEC;

class PickupCharInfo;
class CharCommandUnit;

class Target;
class UnkPlayerOptions_800AAF64;
class UnkManager_80009548;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
}
} // namespace System
} // namespace SonicteamUSA

class CharaColliMoveRecord;

namespace Vehicle {
class TVehicleBase;
} // namespace Vehicle

namespace Player {
class PlayerBase;
class CharaColliMove;
class Controller;
class Executer;
class PlayerCharaColliImpl;
class PlayerMotion;
class WeaponBase;
class Attack;
class Effect;
class SoundBase;
namespace Behavior {
class Behavior;
}
} // namespace Player

/* The 4-byte object that the pointer at 0x248 of a Player::PlayerBase refers to (placeholder name).
 * Its constructor (fn_80095BD4, called by a virtual function of Player::PlayerShadow (USA (GUPE8P)
 * 0x800AD3F8, at 0x800ADB5C) and by 13 other functions) allocates a 0x2C-byte
 * Player::PlayerCharaColliImpl (class name from RTTI at USA 0x804B1550) and owns it through its
 * only member. */
class UnkObject_80095BD4 {
  public:
    explicit UnkObject_80095BD4(const boost::shared_ptr<Player::PlayerBase> &player);
    ~UnkObject_80095BD4();

    /* 0x0 */ boost::scoped_ptr<Player::PlayerCharaColliImpl> m_impl;
};
CHECK_SIZEOF(UnkObject_80095BD4, 0x4);

/* The 0x88-byte object that PlayerBase's constructor creates for the owner at 0x218 (placeholder
 * name; signatures inferred). In USA (GUPE8P), it calls operator new(0x88) and fn_800A87C0
 * at 0x80079F8C-0x80079FA4.
 * fn_800A8784, its destructor, frees it when its flag is positive. With an entry present, its
 * update copies the two vectors and maps the flags through the 22 masks; without an entry,
 * it clears both vectors and the current flag word at 0x18. Bukuu scales the first vector's x
 * and y into the x and z of its movement and tests bits 0x80 and 0x10 of the word at 0x18. */
class UnkObject_80079F8C {
  public:
    UnkObject_80079F8C();
    ~UnkObject_80079F8C();
    void fn_800A871C(int index);
    void fn_800A85B0(float dt);

    /* The name is inferred from fn_800A85B0, which adds dt to the timer and resets it on a mapped
     * button flag or stick movement.
     * Matching workaround: inferred from the float load order in Executer::fn_800A72E4 and
     * NpcSonicType::Update. Both read m_idleTime after loading zero. Direct reads reverse the
     * loads. Revisit if an out-of-line input accessor is identified. */
    float GetIdleTime() const {
        return m_idleTime;
    }

    /* 0x00 */ Vector2 m_stick;
    /* 0x08 */ Vector2 m_subStick;
    /* 0x10 */ Fn8040DB6CEntry *m_pad;
    /* 0x14 */ u32 m_padIndex;
    /* 0x18 */ u32 m_buttons;
    /* 0x1C */ u32 m_buttonsUp;
    /* 0x20 */ u32 m_pressed;
    /* 0x24 */ u32 m_released;
    /* 0x28 */ u32 m_previousButtons;
    /* 0x2C */ u32 m_buttonMasks[22];
    /* 0x84 */ float m_idleTime;
};
CHECK_SIZEOF(UnkObject_80079F8C, 0x88);
CHECK_OFFSETOF(UnkObject_80079F8C, m_stick.x, 0x0);
CHECK_OFFSETOF(UnkObject_80079F8C, m_stick.y, 0x4);
CHECK_OFFSETOF(UnkObject_80079F8C, m_buttons, 0x18);

/* The object that the pointer at 0x244 of a Player::PlayerBase refers to (placeholder name;
 * defined in Game/PlayerEffect.h). */
class UnkObject_80079BA4;

/* The record that the pointer at 0x278 of a Player::PlayerBase refers to (placeholder name; USA
 * (GUPE8P) addresses). Only the members that its users read are mapped: two vectors, which
 * Game/PlayerEffect.cpp passes to the effect it creates at a step as the position and the
 * direction, and an index into its effect table; fn_803563D0 passes the vectors at 0x0 and 0xC
 * and its float argument to fn_80356400 when the byte at 0x24 is set, and
 * Player::Shadow::ShadowMotion compares the float at 0x20 with a threshold while that byte is set
 * (0x800B35A8). The full size is not known. Vehicle::AirSaucer keeps one at 0xA4 and passes it
 * to fn_800935B4 and fn_803563D0. */
struct UnkPlayerRecord_800A2FC8 {
    /* Clears position, sets normal to (0, 1, 0), clears attribute, kind and isFound, and sets
     * distance to the float at USA (GUPE8P) 0x805F29B8 (0x8009368C; behaviour from its body). */
    UnkPlayerRecord_800A2FC8();

    /* 0x00 */ Vector3 position;
    /* 0x0C */ Vector3 normal;
    /* A flag word; Player::Behavior::Fall tests bit 0 (0x80080A54 in USA (GUPE8P)). */
    /* 0x18 */ u32 attribute;
    /* 0x1C */ u32 kind;
    /* 0x20 */ float distance;
    /* 0x24 */ bool isFound;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(UnkPlayerRecord_800A2FC8, 0x28);

/* 4-byte member at PlayerBase::field_0x270 (placeholder name after its constructor at USA (GUPE8P)
 * 0x800938C8; destructor at 0x8009388C). */
class UnkObject_800938C8 {
  public:
    UnkObject_800938C8();
    ~UnkObject_800938C8();

    /* 0x0 */ u32 field_0x0;
};
CHECK_SIZEOF(UnkObject_800938C8, 0x4);

namespace Player {

/* Player::PlayerObject (class name from RTTI, with CharInfo as its only base): 0x68 bytes. Its
 * constructor, inlined into PlayerBase's (0x80079F30-54) and into those of Player::ExternalOption
 * and Player::InternalOption (0x800AB49C-0x800AB4C0, 0x800AB65C-0x800AB680), installs its vtable
 * (0x80520388) and clears m_character. The vtable overrides only the destructor (0x8007A418);
 * every other slot is CharInfo's. The destructor is defined in the class: the option destructors
 * expand it (0x800AB430-0x800AB44C, 0x800AB5F0-0x800AB60C). */
class PlayerObject : public CharInfo {
  public:
    PlayerObject(int arg0) : CharInfo(arg0) {
        m_character = CHARACTER_NONE;
    }
    virtual ~PlayerObject() {}

    /* Returns the character (name inferred). The original has one copy, at 0x8008769C in USA
     * (GUPE8P), with four callers: 0x80087278, 0x80087DF0 and the constructors of
     * Player::ExternalOption and Player::InternalOption (0x800AB4F4 and 0x800AB6B4). */
    UnkCharacterId GetCharacter() const {
        return m_character;
    }
    /* Stores the character (name inferred).
     * Matching workaround: this inline member stands for an unknown original accessor, like
     * CharInfo::SetField0x5C. The option constructors call the smart pointer's operator-> and
     * GetCharacter out of line for the value they store here (0x800AB4EC-0x800AB4F8), which this
     * compiler does only for the arguments of an inline call that is a whole statement; a plain
     * member store expands both in place (each constructor 0x98 bytes against 0x9C). Revisit
     * when the original accessor is identified. */
    void SetCharacter(UnkCharacterId character) {
        m_character = character;
    }

    /* PlayerBase's constructor stores its second argument here (name inferred: it indexes the
     * character table and other tables of 20 entries). */
    /* 0x64 */ UnkCharacterId m_character;
};
CHECK_SIZEOF(PlayerObject, 0x68);

/* Player::PlayerBase (class name from RTTI, with CharInfo and Player::PlayerObject as its bases):
 * what the players and the NPCs have in common, 0x290 bytes. It keeps the three sets of flags (see
 * Game/PlayerStatus.h), the vectors and rotations of the movement, and the objects that a character
 * is made of. The weapon and the tasks from m_controller to m_sound store themselves in their
 * member when they are constructed and clear it when they are destroyed, so each of these members
 * can be null. Gadgets cast the character info that they act on to this class. The names of the
 * members and functions are inferred where no comment says otherwise.
 *
 * Its vtable (USA (GUPE8P) 0x80520310, 0x54 bytes) overrides the destructor and the first three
 * CharInfo slots and adds the nine slots from Initialize to IsDamageFatal. */
class PlayerBase : public PlayerObject {
  public:
    PlayerBase(int arg0, UnkCharacterId character, const char *name);
    virtual ~PlayerBase();
    /* 0x800798E8: also stores the argument at 0x54, then passes it on to the options. */
    virtual void fn_8007A4CC(int arg0);
    virtual void ReceiveCommand(CharCommand *command);
    virtual void fn_801DC97C(CharCommand *command);
    /* Creates the history and the options. The overrides, which create the tasks, call it. */
    virtual void Initialize();
    /* Player::Player resets (Show), sets (Hide) and returns (IsHidden) PlayerStatus::Hidden;
     * Player::Npc::Npc has a flag of its own. */
    virtual void Show() = 0;
    virtual void Hide() = 0;
    virtual bool IsHidden() = 0;
    /* The object that the player holds. Only Player::Player can hold one: here SetHeldObject and
     * the next two are empty, and GetHeldObject returns an empty pointer. DropHeldObject sends the
     * object a CastCommand before it lets go of it. Player::Shadow::ShadowMotion locks
     * GetHeldObject's result into a boost::shared_ptr<PickupCharInfo> (0x80076F60 constructs that
     * type when the pointer has expired), which gives the pointee type. */
    virtual void SetHeldObject(const boost::weak_ptr<PickupCharInfo> &target) {}
    virtual void ClearHeldObject() {}
    virtual void DropHeldObject() {}
    virtual boost::weak_ptr<PickupCharInfo> GetHeldObject() {
        return boost::weak_ptr<PickupCharInfo>();
    }
    /* Whether the next damage kills the player: true when the player with the number at 0x54 has no
     * rings, unless the status bit Super or Barrier is set. False when the number is negative or
     * StageStatus::GetPlayer returns null for it. */
    virtual bool IsDamageFatal();

    /* Finishes m_rootTask and m_watchTask, deletes the collision, the target and the options, and
     * clears the handler of the command unit. m_commandUnit must be non-null (unchecked). */
    void Finalize();
    /* Returns the resource key of the archive with the character's model and motions. */
    int GetResourceKey();
    /* Returns the history record that is pos updates older than the newest one. pos must be 0 to
     * 119, and m_history, which Initialize creates, non-null (both unchecked). */
    UnkPlayerRecord_80078CEC *GetHistoryRecord(int pos);
    /* Pass on to the fn_800A82E8 (AddHistoryCommand) and fn_800A82EC (AddHistoryRecord) of the
     * history, which must be non-null (unchecked). The first is empty. */
    void AddHistoryCommand();
    void AddHistoryRecord();
    /* The next six pass on to m_charaColliMove when it is non-null. Without it GetRideVelocity
     * returns the zero vector at lbl_805E07A0 and GetMoveRecord null. The record says what the
     * player moves along with, and GetRideVelocity returns the velocity of that. The callback gets
     * the movement (see CharaColliMoveArgs). */
    Vector3 GetRideVelocity() const;
    CharaColliMoveRecord *GetMoveRecord() const;
    void ClearMoveRecord();
    void SetMoveRecord(const CharaColliMoveRecord &record);
    void ResetMoveCallback();
    void SetMoveCallback(const CharaColliMoveCallback &callback);
    /* When the player has a motion task, sets how opaque the character is in the view of each of
     * the two users: 1.0f while the user's count in m_ignoreCameraTransparentCounts is positive,
     * otherwise the value in m_cameraAlphas. */
    void UpdateCameraAlpha();
    /* Stores the value that UpdateCameraAlpha uses for user index, which must be 0 or 1
     * (unchecked). */
    void SetCameraAlpha(int index, float value);
    /* Adds 1 to (add true) or subtracts 1 from the count of user index, which must be 0 or 1
     * (unchecked). The North American Xbox release names the function in its check of the count
     * (0x6A1D0); the spelling is the game's. */
    void SetIgnoreCameraTranparent(int index, bool add);
    /* The time for which the player stays invincible after damage: UpdateInvincibleTime counts it
     * down, ClearInvincibleTime ends it, and SetInvincibleTime raises it to duration when it is
     * shorter. They set the status bit InvincibleForTime while the time is above 0 and reset it
     * when it ends. */
    void UpdateInvincibleTime(float dt);
    void ClearInvincibleTime();
    void SetInvincibleTime(float duration);
    /* There can be several reasons to ignore the player's input or acceleration. The Start
     * functions add one to the count and set the status bit (IgnoreInput, IgnoreAccel), the End
     * functions subtract one and reset the bit when none is left. The two functions for the input
     * do the same for the acceleration. */
    void StartIgnoreInput();
    void EndIgnoreInput();
    void StartIgnoreAccel();
    void EndIgnoreAccel();
    /* The reasons that have a status bit of their own and count once however often they are called.
     * The ForTime functions raise the time that is left to duration when it is shorter, and the
     * controller (fn_8009EF64 in Game/PlayerController.cpp) ends them when it is over. It ends the
     * UntilFall ones when the player falls or stands on the ground. */
    void IgnoreInputForTime(float duration);
    void IgnoreInputUntilFall();
    void IgnoreAccelForTime(float duration);
    void IgnoreAccelUntilFall();
    /* Add 1 to (add true) or subtract 1 from the number of reasons for unlimited bullets or for
     * invincibility, and set the status bit (UnlimitedBullet, Invincible) while it is positive. */
    void SetUnlimitedBullet(bool add);
    void SetInvincible(bool add);
    /* While the status bit ChaosControl or Slow is set, sends the player a StartActionCommand,
     * which ends the Chaos Control or the slow time. */
    void StopChaosControl();
    /* Resets the status bits DarkAwake and HeroAwake. */
    void EndAwake();
    /* Returns the direction to target in the player's own axes, of length 1, or (0, 0, -1) when the
     * squared distance is less than 0.0001f. */
    Vector3 GetLocalDirection(const Vector3 &target);
    /* Turns offset from the player's axes into the world's: by CharInfo::m_rotation and by
     * m_normalMatrix. The const reference is inferred from the unconditional use by
     * Matrix34::TransformPoint and the temporary offsets in SearchTargets. */
    Vector3 TransformDirection(const Vector3 &offset);
    /* Return (0, 1, 0) and (0, 0, -1) turned by TransformDirection. */
    Vector3 GetUp();
    Vector3 GetForward();
    /* Moves the player on by one frame without regard to the collision (fn_800936F4). The
     * behaviours call it before fn_8009728C. m_self must be set (unchecked). */
    void UpdatePosition();
    /* Looks for the ground from the player's feet down to 300 units below and stores what it finds
     * in m_ground. */
    void UpdateGround();

    /* The accessors of m_radius (names inferred). Both are inline in the original. GetRadius's one
     * copy is at 0x8007E514 in USA (GUPE8P).
     *
     * Matching workaround: SetRadius is inferred, because no release has a copy. In
     * PlayerBehaviorSliding.cpp and PlayerBehaviorSpinDash.cpp boost::shared_ptr's operator-> stays
     * a call in front of the stores (0x8008D938, 0x8008DF70, 0x8008ECB4 and 0x8008F56C), as it does
     * only when the whole statement is one inline call. The NPCs' constructors stay calls in the
     * Create functions (NpcAmy's at 0x80219E88), so they contain a call that could be expanded as
     * well. Revisit when a release with a copy turns up. */
    void SetRadius(float radius) {
        m_radius = radius;
    }
    float GetRadius() {
        return m_radius;
    }

    /* Returns the player's input (name inferred). Inline in the original: its one copy, at
     * 0x8006F8D0 in USA (GUPE8P), stands in the first file in link order that calls it, behind the
     * first function that does (NpcSonicType::Update), and the PS2 release (SLUS-21261) expands it
     * everywhere and calls scoped_ptr's get (0x3AEA20). */
    UnkObject_80079F8C *GetInput() {
        return m_input.get();
    }

    /* Called for each contact that SweepSphere in Game/PlayerCharaColli.cpp finds. */
    /* 0x068 */ CallbackHolder<void, CollisionEventArgs &> m_collisionEventHandler;
    /* Called for each event of the motion that the motion task plays. */
    /* 0x074 */ CallbackHolder<void, MotionEventArgs &> m_motionEventHandler;
    /* How often the status bits Invincible and UnlimitedBullet were set. Before the North American
     * Xbox release decrements the counts, it checks that they are positive; the texts of the checks
     * say in Japanese that the number of times invincibility or unlimited bullets were set is wrong
     * (0x6A640 and 0x6A6A0). The names are inferred from them. */
    /* 0x080 */ int m_invincibleCount;
    /* 0x084 */ int m_unlimitedBulletCount;
    /* How many reasons there are to ignore the player's input and acceleration (see
     * StartIgnoreInput). The North American Xbox release names both: before it decrements them it
     * passes the texts "IgnoreInputCount is 0" and "IgnoreAccelCount is 0" to a check. */
    /* 0x088 */ int m_ignoreInputCount;
    /* Four times in seconds, which the controller counts down to 0 (fn_8009EF64 in
     * Game/PlayerController.cpp). While m_ignoreInputTime and m_ignoreAccelTime last, the input and
     * the acceleration are ignored. */
    /* 0x08C */ float m_ignoreInputTime;
    /* 0x090 */ int m_ignoreAccelCount;
    /* 0x094 */ float m_ignoreAccelTime;
    /* Set when the player drops a weapon and when one is picked up on contact: until it is over and
     * the player has left the weapon's collision, no weapon is picked up on contact. */
    /* 0x098 */ float m_pickupWaitTime;
    /* Set when the player lets go of a line or an object: until it is over the player cannot hang
     * on another one. */
    /* 0x09C */ float m_hangWaitTime;
    /* See PlayerAbility. */
    /* 0x0A0 */ UnkBitFlags_80014E04 m_abilities;
    /* See PlayerTouch. The controller handles Damage, Dead and FallDead and resets them then;
     * fn_8009728C resets Loop and NoCliffCheck before each move. */
    /* 0x0A4 */ UnkBitFlags_80014E04 m_touchFlags;
    /* See PlayerStatus. */
    /* 0x0A8 */ PlayerStatusFlags m_status;
    /* The motion task copies the sixteen flags of its motion control work here. */
    /* 0x0B4 */ UnkBitFlags_80014E04 m_motionWorkFlags;
    /* The sum of the AccelerateInputCommands of this update: the direction in which the player is
     * steered, of length 1 at most (the executer shortens a longer one). */
    /* 0x0B8 */ Vector3 m_inputVector;
    /* How far the motion moved its root, and with it the character, in this update. */
    /* 0x0C4 */ Vector3 m_rootMove;
    /* The position at the end of the last update. */
    /* 0x0D0 */ Vector3 m_previousPosition;
    /* The position of the last SetPositionCommand. */
    /* 0x0DC */ Vector3 m_lastSetPosition;
    /* The direction against the gravity: (0, 1, 0) after the constructor. SetGravityCommand sets
     * it, and Game/NpcControlRestartFollow.cpp copies it from the player that the NPC follows. */
    /* 0x0E8 */ Vector3 m_worldUp;
    /* The player's up vector: m_worldUp, or m_normal while the status bit UpFollowsGround is set
     * and the player can stand still on the ground (fn_8009330C). The executer's fn_800A7700 sets
     * it and the five members after it at the start of an update; while the status bit KeepUpVector
     * is set, it leaves this one as it is. */
    /* 0x0F4 */ Vector3 m_up;
    /* The acceleration by the gravity, or the zero vector while the status bit Gravity is clear.
     * With the ability StickToGround it points against m_normal, except while the player runs along
     * a wall, and otherwise against m_up. */
    /* 0x100 */ Vector3 m_gravity;
    /* The rotation that turns (0, 1, 0) onto m_up, its matrix, and the inverse of that. */
    /* 0x10C */ Quat m_upQuat;
    /* 0x11C */ Matrix34 m_upMatrix;
    /* 0x14C */ Matrix34 m_inverseUpMatrix;
    /* A normal that follows m_normal, by at most 15 degrees and a fifth of the angle between the
     * two at a time (fn_8009339C), with its rotation and its matrix. The motion task turns the
     * character's model by this matrix. */
    /* 0x17C */ Vector3 m_smoothNormal;
    /* 0x188 */ Quat m_smoothNormalQuat;
    /* 0x198 */ Matrix34 m_smoothNormalMatrix;
    /* The normal of the ground that the player stands on, with the rotation that turns (0, 1, 0)
     * onto it and the matrix of that rotation. */
    /* 0x1C8 */ Vector3 m_normal;
    /* 0x1D4 */ Quat m_normalQuat;
    /* 0x1E4 */ Matrix34 m_normalMatrix;
    /* Nothing sets it. While its bit 1 is set, the player loses no rings (fn_800B7D48) and
     * Player::Shadow::ShadowExecuter's fn_800AF2BC takes none. */
    /* 0x214 */ UnkBitFlags_80014E04 field_0x214;
    /* The state of the user's pad. Created by the constructor. */
    /* 0x218 */ boost::scoped_ptr<UnkObject_80079F8C> m_input;
    /* Calls the executer's handler for each command. The constructor creates it; the executers'
     * constructors set the handler. */
    /* 0x21C */ boost::shared_ptr<CharCommandUnit> m_commandUnit;
    /* Decides what the character does: by the user's input, by a script or, for an NPC, by
     * itself. */
    /* 0x224 */ Controller *m_controller;
    /* Moves the player along with what the player stands on. */
    /* 0x228 */ CharaColliMove *m_charaColliMove;
    /* Runs the behaviours and handles the commands. */
    /* 0x22C */ Executer *m_executer;
    /* 0x230 */ PlayerMotion *m_motion;
    /* The collision with which the player hits others. */
    /* 0x234 */ Attack *m_attack;
    /* 0x238 */ WeaponBase *m_weapon;
    /* 0x23C */ Effect *m_effect;
    /* 0x240 */ SoundBase *m_sound;
    /* Nothing creates it. The destructor deletes it. */
    /* 0x244 */ UnkObject_80079BA4 *field_0x244;
    /* The collision with which others hit the player. The overrides of Initialize create it and the
     * target, and Finalize deletes both. */
    /* 0x248 */ UnkObject_80095BD4 *m_charaColli;
    /* What the player aims at. */
    /* 0x24C */ PlayerTargetBase *m_target;
    /* Created by Initialize and deleted by the destructor. */
    /* 0x250 */ UnkPlayerHistory_800A83D0 *m_history;
    /* Created by Initialize and deleted by Finalize. */
    /* 0x254 */ UnkPlayerOptions_800AAF64 *m_options;
    /* The vehicle that the player drives. */
    /* 0x258 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
    /* Refers to this object. Whoever creates the character sets it, before Initialize. */
    /* 0x260 */ boost::weak_ptr<PlayerBase> m_self;
    /* The Watch task of the character (see Game/PlayerWatch.h and Game/NpcWatch.h). The wait task
     * and m_controller run under it. */
    /* 0x268 */ Task *m_watchTask;
    /* A plain task with the character's name. The other tasks of the character run under it. */
    /* 0x26C */ Task *m_rootTask;
    /* 0x270 */ UnkObject_800938C8 field_0x270;
    /* The radius of the character's collision sphere (name inferred: SweepSphere in
     * PlayerCharaColli.cpp moves a sphere of this size). Game/PlayerEffect.cpp's camera demo lowers
     * its camera matrix by it. */
    /* 0x274 */ float m_radius;
    /* The ground under the player, see UpdateGround. Created by the constructor. */
    /* 0x278 */ UnkPlayerRecord_800A2FC8 *m_ground;
    /* See SetInvincibleTime. */
    /* 0x27C */ float m_invincibleTime;
    /* One for the camera of each user, see UpdateCameraAlpha. */
    /* 0x280 */ int m_ignoreCameraTransparentCounts[2];
    /* 0x288 */ float m_cameraAlphas[2];
};
CHECK_SIZEOF(PlayerBase, 0x290);
CHECK_OFFSETOF(PlayerBase, m_collisionEventHandler, 0x68);
CHECK_OFFSETOF(PlayerBase, m_motionEventHandler, 0x74);
CHECK_OFFSETOF(PlayerBase, m_ignoreInputTime, 0x8C);
CHECK_OFFSETOF(PlayerBase, m_ignoreAccelTime, 0x94);
CHECK_OFFSETOF(PlayerBase, m_pickupWaitTime, 0x98);
CHECK_OFFSETOF(PlayerBase, m_hangWaitTime, 0x9C);
CHECK_OFFSETOF(PlayerBase, m_abilities, 0xA0);
CHECK_OFFSETOF(PlayerBase, m_touchFlags, 0xA4);
CHECK_OFFSETOF(PlayerBase, m_status, 0xA8);
CHECK_OFFSETOF(PlayerBase, m_motionWorkFlags, 0xB4);
CHECK_OFFSETOF(PlayerBase, m_inputVector, 0xB8);
CHECK_OFFSETOF(PlayerBase, m_rootMove, 0xC4);
CHECK_OFFSETOF(PlayerBase, m_previousPosition, 0xD0);
CHECK_OFFSETOF(PlayerBase, m_lastSetPosition, 0xDC);
CHECK_OFFSETOF(PlayerBase, m_up, 0xF4);
CHECK_OFFSETOF(PlayerBase, m_gravity, 0x100);
CHECK_OFFSETOF(PlayerBase, m_upQuat, 0x10C);
CHECK_OFFSETOF(PlayerBase, m_upMatrix, 0x11C);
CHECK_OFFSETOF(PlayerBase, m_inverseUpMatrix, 0x14C);
CHECK_OFFSETOF(PlayerBase, m_smoothNormalMatrix, 0x198);
CHECK_OFFSETOF(PlayerBase, m_normal, 0x1C8);
CHECK_OFFSETOF(PlayerBase, m_normalMatrix, 0x1E4);
CHECK_OFFSETOF(PlayerBase, field_0x214, 0x214);
CHECK_OFFSETOF(PlayerBase, m_input, 0x218);
CHECK_OFFSETOF(PlayerBase, m_commandUnit, 0x21C);
CHECK_OFFSETOF(PlayerBase, m_controller, 0x224);
CHECK_OFFSETOF(PlayerBase, m_executer, 0x22C);
CHECK_OFFSETOF(PlayerBase, m_motion, 0x230);
CHECK_OFFSETOF(PlayerBase, m_attack, 0x234);
CHECK_OFFSETOF(PlayerBase, m_weapon, 0x238);
CHECK_OFFSETOF(PlayerBase, m_effect, 0x23C);
CHECK_OFFSETOF(PlayerBase, m_sound, 0x240);
CHECK_OFFSETOF(PlayerBase, field_0x244, 0x244);
CHECK_OFFSETOF(PlayerBase, m_charaColli, 0x248);
CHECK_OFFSETOF(PlayerBase, m_target, 0x24C);
CHECK_OFFSETOF(PlayerBase, m_history, 0x250);
CHECK_OFFSETOF(PlayerBase, m_options, 0x254);
CHECK_OFFSETOF(PlayerBase, m_self, 0x260);
CHECK_OFFSETOF(PlayerBase, m_watchTask, 0x268);
CHECK_OFFSETOF(PlayerBase, m_rootTask, 0x26C);
CHECK_OFFSETOF(PlayerBase, m_radius, 0x274);
CHECK_OFFSETOF(PlayerBase, m_ground, 0x278);

} // namespace Player

/* One record of the player's 120-entry history (placeholder name; signatures inferred). Several
 * vectors are copied from PlayerBase; field_0x3C is the derived result of GetForward. */
struct UnkPlayerRecord_80078CEC {
    ~UnkPlayerRecord_80078CEC();
    void fn_800A849C(Player::PlayerBase *player);

    /* 0x00 */ Vector3 inputVector;
    /* 0x0C */ Vector3 position;
    /* 0x18 */ Vector3 velocity;
    /* 0x24 */ Vector3 acceleration;
    /* 0x30 */ Vector3 normal;
    /* 0x3C */ Vector3 forward;
    /* 0x48 */ UnkRotation3 rotation;
    /* 0x54 */ const char *behaviorName;
    /* 0x58 */ Player::PlayerStatusFlags status;
    /* 0x64 */ UnkBitFlags_80014E04 touchFlags; /* PlayerTouch */
    /* 0x68 */ u32 stageFrameCount;
    /* 0x6C */ float frameTime;
};
CHECK_SIZEOF(UnkPlayerRecord_80078CEC, 0x70);

/* The 120-record ring owned at PlayerBase offset 0x250 (placeholder name; signatures inferred).
 * The update uses its player pointer, newest index and records; the query indexes relative to
 * the newest record. */
class UnkPlayerHistory_800A83D0 {
  public:
    explicit UnkPlayerHistory_800A83D0(Player::PlayerBase *player);
    ~UnkPlayerHistory_800A83D0();
    void fn_800A82EC();
    /* Empty; the native body is a lone blr and its arity is unknown (signature inferred). */
    void fn_800A82E8();
    /* Returns the record pos places before the newest one (behaviour from its body). The North
     * American Xbox release prints "the history to be read is too old pos[%d]", in Japanese, when
     * pos is 120 or more (0x916D0). */
    UnkPlayerRecord_80078CEC *fn_800A82C8(int pos);

    /* 0x00 */ Player::PlayerBase *m_player;
    /* 0x04 */ UnkPlayerRecord_80078CEC *m_records;
    /* 0x08 */ int m_index;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ int field_0x14;
    /* 0x18 */ int m_recordCount;
    /* 0x1C */ int field_0x1C;

  private:
    /* Reconstruction safeguards: the native copy contract of this array owner is unknown. */
    UnkPlayerHistory_800A83D0(const UnkPlayerHistory_800A83D0 &);
    UnkPlayerHistory_800A83D0 &operator=(const UnkPlayerHistory_800A83D0 &);
};
CHECK_SIZEOF(UnkPlayerHistory_800A83D0, 0x20);

/* Signatures inferred from the original callers and bodies. fn_80074200 returns the
 * executer's current behaviour (Player::Executer::m_behavior, at 0x30). */
extern "C" boost::shared_ptr<Player::Behavior::Behavior> fn_80074200(Player::Executer *executer);
/* Player functions that Player::Behavior::Super calls. Their names, the void returns and the
 * const qualifiers are not known (inferred); the behaviour comes from their bodies. */
extern "C" {
/* Returns GetForward's vector when the word at 0x54 of the player is -1. Otherwise it takes the
 * camera manager's GetDirection for that word, normalises it, crosses the vector at 0x1C8 with it,
 * crosses that result with the vector at 0x1C8 again and returns the normalised result. */
Vector3 fn_80093FC0(const boost::shared_ptr<Player::PlayerBase> &player);
/* Stores in the player's float at 0x10 (the y component of CharInfo::m_rotation) what
 * fn_8040F314 returns for it, for an angle that it derives from direction through the matrix at
 * 0x1E4 (Matrix34::Inverse, Matrix34::TransformPoint, fn_8003B9E8) and for rate, which it first
 * replaces with the float at 0x805F29B0 (USA, GUPE8P) when rate is greater. */
void fn_80093BA0(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 &direction,
                 float rate);
/* When the status bit HasInput is set, calls fn_80093BA0 with a copy of the vector at 0xB8 and
 * rate; otherwise takes the part of the vector at 0x18 that is perpendicular to the vector at 0x1C8
 * (fn_8040F990) and calls fn_80093BA0 with it and rate unless its squared length is less than the
 * square of the float at 0x805E4598 (10.0f). */
void fn_80093AF8(const boost::shared_ptr<Player::PlayerBase> &player, float rate);
/* Computes a target rotation from the player and two direction vectors (signature inferred from
 * Player::Behavior::Launch::Update). player must be non-null (unchecked). */
UnkRotation3 fn_80093D34(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 &arg1,
                         const Vector3 &arg2);
/* Returns 0 to 3 for the direction relative to the player; Player::Shadow::ShadowMotion picks a
 * motion by the result (behaviour inferred from that use). */
int fn_80093C60(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 *direction);
/* Starts by resetting the player's touch flags Loop and NoCliffCheck; the rest of its 0x714 bytes
 * is not described here. */
void fn_8009728C(const boost::shared_ptr<Player::PlayerBase> &player,
                 const UnkContainer_80097D98 *ignored);
/* Overhead clearance check for player with vertical offset/height arg1 (signature and bool return
 * inferred from Player::Behavior::Sliding::fn_8008D888). player must be non-null (unchecked). */
bool fn_80096D3C(const boost::shared_ptr<Player::PlayerBase> &player, float arg1);
#ifndef VERSION_GUPE8P
/* Japan (GUPJ8P) / PAL (GUPP8P) only: overhead clearance check along player->m_worldUp instead of
 * player->GetUp(). player must be non-null (unchecked). */
bool fn_80096FF0(const boost::shared_ptr<Player::PlayerBase> &player, float arg1);
#endif
/* Edge probe for player (signature, bool return, and behaviour inferred from
 * Player::Behavior::Ground::Update): returns true when the player stands at an edge it should
 * teeter on (entering Ottotto, id 4) and writes the snap position to outPos. outPos and player
 * must be non-null (unchecked). */
bool fn_80096E20(Vector3 *outPos, const boost::shared_ptr<Player::PlayerBase> &player);
/* When the character info still exists and is a Player::PlayerBase, returns fn_800AADA4's weak
 * pointer for the object at 0x254 of the player (not tested here) and 1; otherwise an empty pointer
 * (behaviour from its body). The EggLastMech boss uses the result as the owner of its shots. */
boost::weak_ptr<CharInfo> fn_800B75DC(const boost::weak_ptr<CharInfo> &charInfo);
/* Returns true when boost::dynamic_pointer_cast of the character info to Player::PlayerObject
 * (0x800B8260) gives a player whose character is below CHARACTER_2P_GUN_PINK, otherwise
 * false (behaviour from its body; the const reference is inferred). */
bool fn_800B7694(const boost::shared_ptr<CharInfo> &charInfo);
/* Returns a copy of the weak pointer to the CharaColliAttack owned by object's inner state
 * (USA (GUPE8P) 0x800959B0 -> fn_80095F54; object must be non-null, unchecked). */
boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
fn_800959B0(UnkObject_80095BD4 *object);
/* Returns a copy of the shared pointer to the CharaColliBase owned by object's inner state
 * (USA (GUPE8P) 0x800959E0 -> fn_80095F78; object must be non-null, unchecked). */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800959E0(UnkObject_80095BD4 *object);
/* Functions of the object at 0x248 of a player, which only pass on to functions of the 0x2C-byte
 * object it keeps (behaviour from their bodies; the void results are inferred). fn_80095A10
 * returns a copy of that object's weak pointer at 0x8 (fn_80095F9C); its three callers lock the
 * result as a weak pointer to a character info. fn_80095A40 resets that object's weak pointer at
 * 0x10 (fn_80095FC0) and fn_80095A64 assigns info to it (fn_80095FE4). */
boost::weak_ptr<CharInfo> fn_80095A10(UnkObject_80095BD4 *object);
void fn_80095A40(UnkObject_80095BD4 *object);
void fn_80095A64(UnkObject_80095BD4 *object, const boost::weak_ptr<CharInfo> &info);
/* Pass that 0x2C-byte object to fn_80096008 (fn_80095A88), fn_800964BC (fn_80095AAC; increments
 * or decrements the reference count at +0x28 when the locked attack is live, setting attack
 * field_0x3C to 2 while positive and 0 otherwise), fn_80096570 (fn_80095AD0) and fn_800965A4
 * (fn_80095AF4) (behaviour from their bodies; object must be non-null, unchecked). */
void fn_80095A88(UnkObject_80095BD4 *object);
void fn_80095AAC(UnkObject_80095BD4 *object, bool enable);
void fn_80095AD0(UnkObject_80095BD4 *object);
void fn_80095AF4(UnkObject_80095BD4 *object);
}

/* Player functions that Game/PlayerEffect.cpp and Player::Control::Bukuu call (names, the void and
 * bool returns, the bool parameters, fn_80093DD0's by-value result and the parameter and pointer
 * types are inferred; the behaviour comes from their bodies). */
extern "C" {
/* Returns vector rotated about the y axis (RotateY) by an angle that it computes from a direction
 * transformed by the inverse (Matrix34::Inverse) of the player's matrix at 0x1E4 when the ability
 * StickToGround is set, or of the one at 0x11C otherwise (how the direction is chosen is not
 * described here). */
Vector3 fn_80093DD0(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 &vector);
}

/* Player functions that the state of the Player::Controller task calls (behaviour from their
 * bodies; names unknown, the void results inferred). */
extern "C" {
/* False when the status bit OnGround is set; otherwise whether the dot product of the vectors at
 * 0x18 and 0xE8 (Vector3::Dot) is not greater than or equal to 0.0f (behaviour from its body). */
bool fn_800B7B58(const boost::shared_ptr<Player::PlayerBase> &player);
/* When player->GetHeldObject() locks a live PickupCharInfo, sends it a ThrowCommand(player->m_self,
 * player->m_worldUp) via ReceiveCommand, clears the held pickup via player->ClearHeldObject(), and
 * plays sound 0x17 on player->m_sound (defined in Game/fn_800B75DC.cpp). player and (when holding a
 * pickup) player->m_sound must be non-null (unchecked). */
void fn_800B7BCC(const boost::shared_ptr<Player::PlayerBase> &player);
/* Returns a float derived from the record at player->m_ground: when its byte at 0x24 is set,
 * fn_8000A980 of the dot product of player->field_0x18 and the record's vector at 0xC divided by
 * the float at 0x805EE504, otherwise the constant at 0x805F29A4; either way multiplied by the float
 * at 0x805EE500 (USA (GUPE8P) addresses; behaviour from its body, meaning unknown). player and
 * player->m_ground must be non-null (unchecked). */
float fn_8009325C(const boost::shared_ptr<Player::PlayerBase> &player);
/* Searches around player for a hold point (Player::Behavior::Fall then requests behaviour 0xC with
 * the results); returns whether one was found and then fills out0, out1 and target (meaning of the
 * outputs inferred only from that use). offsets->x is added to player->m_radius to scale
 * GetForward's vector, and offsets->y scales the vector at 0xE8. player must be non-null
 * (unchecked). */
bool fn_80097EB0(Vector3 *out0, Vector3 *out1, boost::weak_ptr<CharInfo> *target,
                 const boost::shared_ptr<Player::PlayerBase> &player, const Vector2 *offsets);
/* Returns at once when player->field_0x54 is negative. When the status bit Barrier is set, passes
 * player->m_effect to fn_800A28EC instead (which dereferences it and its implementation unchecked);
 * when the status bit Super or bit 1 of field_0x214 is set, or StageStatus::GetPlayer returns null,
 * does nothing. Otherwise caps count at the player's rings, creates a ScatteringRing of count rings
 * at the player's position when count > 0, and passes -count to PlayerStageStatus::AddRings. player
 * must be non-null (unchecked). Defined in Game/fn_800B75DC.cpp. */
void fn_800B7D48(const boost::shared_ptr<Player::PlayerBase> &player, s32 count);
}

/* Player functions that Player::Executer and Player::Shadow::ShadowExecuter call (names, the void
 * returns and the parameter types are inferred; the behaviour comes from their bodies). */
extern "C" {
/* Sets the player's vector at 0xF4 to the vector at 0x1C8 when fn_8009330C returns true for the
 * player and to the vector at 0xE8 otherwise. */
void fn_800932B4(const boost::shared_ptr<Player::PlayerBase> &player);
/* Returns false when the status bit HasInput is set; otherwise returns whether the dot product of
 * player->m_worldUp and player->m_normal exceeds std::cos of the slope threshold angle. player must
 * be non-null (unchecked). */
bool fn_8009330C(const boost::shared_ptr<Player::PlayerBase> &player);
/* Updates player orientation/basis from vec (behaviour and signature inferred from
 * Player::Behavior::ExternalControl::Update). player and vec must be non-null (unchecked). */
void fn_8009339C(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 *vec);
/* Returns the quaternion of the rotation that turns the vector (0, 1, 0) onto the direction of
 * vector (about the x axis when the two are parallel). */
Quat fn_800934FC(const Vector3 &vector);
/* Behaviour not established (USA (GUPE8P) 0x800930AC): it splits the vector from arg1 to arg0
 * along the direction of arg2 (fn_8040F990) and builds its result from the parts, arg2's length
 * and t. Vehicle::AirSaucer passes its position twice, a direction scaled by -100 and its timer
 * divided by 0.5 (0x801B0298). The by-value result and the const references are inferred:
 * AirSaucer passes a temporary as arg2 and assigns the result. */
Vector3 fn_800930AC(const Vector3 &arg0, const Vector3 &arg1, const Vector3 &arg2, float t);
/* Tests the segment from position to position + direction against the world with fn_800979E8
 * (mask 0x1A93, ignored as its container), which stores the hit's point, normal, attribute and
 * kind in field_0x0, field_0xC, field_0x18 and field_0x1C of record. Then field_0x24 is set and
 * field_0x20 is the distance when it returns a positive distance; otherwise field_0x24 is cleared
 * and field_0x20 is set to the float at USA (GUPE8P) 0x805F29B8 (0x800935B4; behaviour from its
 * body). The const references are inferred: Vehicle::AirSaucer passes a temporary direction. */
void fn_800935B4(UnkPlayerRecord_800A2FC8 *record, const Vector3 &position,
                 const Vector3 &direction, UnkContainer_80097D98 *ignored);
/* Advances position and velocity by acceleration over dt with the damping factor damping, with a
 * separate formula when damping is 0 or less (USA (GUPE8P) 0x800938CC; behaviour inferred from its
 * body, which calls pow in the damped case). Vehicle::AirSaucer passes its own position and the
 * parts of its velocity and of its acceleration that are perpendicular to its up vector
 * (0x801B0C60). */
void fn_800938CC(Vector3 *position, Vector3 *velocity, const Vector3 *acceleration, float damping,
                 float dt);
/* Moves position by velocity and acceleration over dt, along up and across it separately unless one
 * of the status bits OnGround, Sliding, SpinDash and AirAttack selects a single step (behaviour
 * from its body in Game/fn_800930AC.cpp). up is a reference (inferred):
 * EggShadowAndroid::UpdatePosition passes a temporary vector. */
void fn_80093728(Vector3 *position, Vector3 *velocity, const Vector3 *acceleration,
                 const Vector3 &up, const Player::PlayerStatusFlags *status, float dt);
/* Updates player movement integration from player's vectors and flags (USA (GUPE8P) 0x800936F4). */
void fn_800936F4(const boost::shared_ptr<Player::PlayerBase> &player, float dt);
/* Empty hook called from PlayerBase::~PlayerBase (USA (GUPE8P) 0x80094070). */
void fn_80094070(void);
}

#endif
