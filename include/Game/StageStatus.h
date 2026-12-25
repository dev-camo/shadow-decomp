#ifndef GAME_STAGESTATUS_H
#define GAME_STAGESTATUS_H

#include <dolphin/types.h>
#include "Game/Singleton.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

/* The state of the stage that is being played: for each player the commands of the buttons, the
 * bullets, the lives, the rings, the scores and the vehicle's health, and for all players the save
 * points, the hero and dark gauges and the keys. No text or RTTI name of the game mentions these
 * classes. Their names and those of the members are inferred from what the functions do and from
 * the tasks that show the values. That the functions are members is not: the North American Xbox
 * release passes their object in ecx (0x22D060 to 0x22D6B0 and 0x173AF0 to 0x173CB0). */

/* What the four buttons do now, and the weapon and the vehicle that TGiCommandWindow needs for the
 * icons of X and B. The stage status window of the E3 2005 prototype (G9SJ8P, 0x801C3FD4) prints
 * the commands as "X:%s", "A:%s", "B:%s" and "Y:%s". The enumerators are the texts that it has for
 * the numbers (tables at 0x804223F0, 0x805BED54, 0x80422440 and 0x80422488 there). It has none for
 * the last value of X and the last two of B, which are named after the commands for which
 * Player::Control::UserInput sets them. In the PS2 release (SLUS-21261) each command is a byte. */
class ActionButtons {
  public:
    enum CommandX { COMMAND_X_NONE, COMMAND_X_WEAPON, COMMAND_X_VEHICLE, COMMAND_X_SLIDING };
    enum CommandA { COMMAND_A_NONE };
    enum CommandB {
        COMMAND_B_NONE,
        COMMAND_B_LIGHT_DASH,
        COMMAND_B_PICKUP,
        COMMAND_B_CAST,
        COMMAND_B_WEAPON_CHANGE,
        COMMAND_B_THROW,
        COMMAND_B_TURN_OVER,
        COMMAND_B_DARK_SPIN_DASH,
        COMMAND_B_SLIDING,
        COMMAND_B_SPIN_DASH,
        COMMAND_B_CANCEL,
        COMMAND_B_GET_ON_VEHICLE,
        COMMAND_B_CONTROL_VEHICLE
    };
    enum CommandY {
        COMMAND_Y_NONE,
        COMMAND_Y_CHAOS_BLAST,
        COMMAND_Y_CHAOS_CONTROL,
        COMMAND_Y_CAST
    };

    CommandY GetCommandY() const;
    CommandB GetCommandB() const;
    CommandX GetCommandX() const;
    void SetVehicleKind(int kind);
    void SetWeaponKind(int kind);
    void SetWeaponType(int type);
    void SetCommandY(CommandY command);
    void SetCommandB(CommandB command);
    void SetCommandA(CommandA command);
    void SetCommandX(CommandX command);
    /* Clears everything but the command of Y. */
    void Reset();

    /* 0x00 */ CommandX m_commandX;
    /* 0x04 */ CommandA m_commandA;
    /* 0x08 */ CommandB m_commandB;
    /* 0x0C */ CommandY m_commandY;
    /* The type and the kind of the weapon that the player holds (Weapon::WeaponBase::GetType and
     * GetKind), or 0. The type picks the weapon icon. */
    /* 0x10 */ int m_weaponType;
    /* 0x14 */ int m_weaponKind;
    /* The kind of the vehicle that the player drives or can get on
     * (Vehicle::TVehicleBase::fn_801B6938), or 0. It picks the vehicle icon. */
    /* 0x18 */ int m_vehicleKind;
};
CHECK_SIZEOF(ActionButtons, 0x1C);

/* The bullets that a player has left. The window of the E3 2005 prototype prints them as
 * "Bullet:%3d", TGiCommandWindow with three digits as well. */
class BulletCount {
  public:
    int Get() const;
    /* Adds amount, keeps the count between 0 and 999 and returns it. */
    int Add(int amount);
    void Set(int count);

    /* 0x0 */ int m_count;
};
CHECK_SIZEOF(BulletCount, 0x4);

/* The lives of a player. The game calls them challenges: the task that shows them and the rings is
 * TGiRingChallenge (RTTI). */
class LifeCount {
  public:
    /* The value of g_gameState.clock.stageFrameCount when the count last changed. */
    u32 GetChangeFrame() const;
    int Get() const;
    /* Adds amount, keeps the count between 0 and 99 and returns it. With an amount of 0 it only
     * returns the count and does not count as a change. */
    int Add(int amount);
    /* Takes the count from the save data in hard mode and in story mode, but in stage 0x2C6 of
     * story mode from g_gameState.sequence.lastStoryLives. In other modes sets it to 5. */
    void Reset();

    /* 0x0 */ int m_count;
    /* 0x4 */ u32 m_changeFrame;
};
CHECK_SIZEOF(LifeCount, 0x8);

/* The hero and the dark gauge. TGiHdGage shows them; Chaos Control drains the hero gauge and Chaos
 * Blast the dark one. In the PS2 release (SLUS-21261) the number of a gauge is one byte, so it is
 * an enumeration. */
class HeroDarkGauges {
  public:
    enum Kind { HERO, DARK };

    struct State {
        /* 0x0 */ s32 value;
        /* 0x4 */ s32 max;
        /* 0x8 */ s32 lockCount;

        /* Keeps value between 0 and max (an inline function, see its definition). */
        void Limit();
    };

    /* Take back one Lock and lock a gauge, which stops Add from changing it. */
    void Unlock(Kind kind);
    void Lock(Kind kind);
    /* Adds amount to a gauge and keeps it between 0 and its maximum. Does nothing when the gauge is
     * locked, when amount is above 0 and one of the two gauges is full, or when amount is not above
     * 0 and g_gameState.currentStage.IsStopped returns true. */
    void Add(Kind kind, int amount);
    /* Sets a gauge, locked or not, and keeps it between 0 and its maximum. */
    void Set(Kind kind, int value);
    /* The maximum of the hero gauge. Both have the same. */
    int GetMax() const;
    /* Empties and unlocks both gauges and sets their maximum. */
    void Reset(int max);

    /* 0x0 */ State m_states[2];
};
CHECK_SIZEOF(HeroDarkGauges, 0x18);

/* The rings of a player. */
class RingCount {
  public:
    int Get() const;
    /* Adds amount and keeps the count from falling below 0. Returns how many times 1000 fits into
     * the sum, and keeps the rest. */
    int Add(int amount);
    /* Sets the count to 50 when bit 3 of the flags in the stage's record is set, otherwise to 0. */
    void Reset();

    /* 0x0 */ int m_count;
};
CHECK_SIZEOF(RingCount, 0x4);

/* The save points of the stage and the clock at the last one ("save point" is the game's word: RTTI
 * names SavePoint and SavePointSelect). The number of a save point is its SAVEPOINT object's
 * "priority" parameter. Number 0 is the start of the stage. */
class SavePoints {
  public:
    struct Point {
        /* 0x00 */ Vector3 position;
        /* 0x0C */ UnkRotation3 rotation;
        /* 0x18 */ bool saved; /* SavePointSelect reads it for player 0 */
    };

    /* Matching workaround: this record is inferred, and no copy of its constructor is known.
     * StageStatus's constructor calls the one of SavePoints (USA (GUPE8P) 0x80178D9C), which only
     * constructs the points. The compiler calls such a small function only when that one contains a
     * call that it could expand as well, here the constructor of this record. With the points in
     * SavePoints itself StageStatus's constructor expands the other one and has 21 instead of 15
     * instructions, whether the constructor of SavePoints is implicit, empty in the class or
     * written out for Point. Whether the record is a member, as here, or a base class cannot be
     * told. Revisit when a release names it or has a copy. */
    struct Table {
        /* The first index is the player. */
        /* 0x0 */ Point points[2][32];
    };

    /* player has to be 0 or 1 and index below 32; neither is checked. */
    const Vector3 &GetPosition(int index, int player) const;
    /* Where a player starts: at the save point with the highest number that was saved. */
    const UnkRotation3 &GetCurrentRotation(int player) const;
    const Vector3 &GetCurrentPosition(int player) const;
    int CountSaved() const;
    /* Saves the clock and the place for both players, the second 0.1 units farther along x. Returns
     * false for an index of 32 or more. A negative index is not checked.
     * Matching workaround: the reference to rotation is not const. With a const one the compiler
     * loads the three angles in front of the loop. Revisit if a const form keeps them inside. */
    bool Save(const Vector3 &position, UnkRotation3 &rotation, int index);
    /* Goes back to the start positions of the stage, which has to be in the stage table. */
    void Reset();

    /* 0x000 */ int m_currentIndex;
    /* The clock that StageStatus::Continue puts back. */
    /* 0x004 */ u32 m_savedFrame;
    /* 0x008 */ float m_savedTime;
    /* 0x00C */ Table m_table;
};
CHECK_SIZEOF(SavePoints::Point, 0x1C);
CHECK_SIZEOF(SavePoints, 0x70C);

/* The scores of a player. TGiScoreDisplay shows them. In the PS2 release (SLUS-21261) the number of
 * a score is one byte, so it is an enumeration. */
class ScoreCounters {
  public:
    enum Kind { NORMAL, HERO, DARK };

    /* Adds amount to a score, unless it is 0. */
    void Add(Kind kind, int amount);
    void Reset();

    /* 0x00 */ int m_normalScore;
    /* 0x04 */ int m_heroScore;
    /* 0x08 */ int m_darkScore;
    /* The value of g_gameState.clock.stageFrameCount at the last change of each score; nothing
     * reads it. */
    /* 0x0C */ u32 m_changeFrames[3];
};
CHECK_SIZEOF(ScoreCounters, 0x18);

/* The health of the vehicle that a player drives. TGiCommandWindow shows it in the CarMeter scene
 * and divides by the maximum without testing it. */
class VehicleHealth {
  public:
    void SetMaxHealth(float maxHealth);
    void SetHealth(float health);

    /* 0x0 */ float m_health;
    /* 0x4 */ float m_maxHealth;
};
CHECK_SIZEOF(VehicleHealth, 0x8);

/* The keys of the stage that have been found. The list of them is in Game/SecretKey.cpp. */
class KeyCount {
  public:
    /* The value of g_gameState.clock.stageFrameCount when a key was last added. */
    u32 GetChangeFrame() const;
    /* The number of keys (fn_8011BE9C), but 0 in a stage with a boss. */
    u32 Get() const;
    void MarkChanged();
    /* Marks a change, and in a stage with a boss also goes back to the saved keys (fn_8011BE14). */
    void Reset();

    /* 0x0 */ u32 m_changeFrame;
};
CHECK_SIZEOF(KeyCount, 0x4);

/* The values of one player. */
class PlayerStageStatus {
  public:
    /* Adds amount to the rings and gives a life for every 1000 that they reach. */
    void AddRings(int amount);

    /* 0x00 */ ActionButtons m_buttons;
    /* 0x1C */ BulletCount m_bullets;
    /* 0x20 */ LifeCount m_lives;
    /* 0x28 */ RingCount m_rings;
    /* 0x2C */ ScoreCounters m_scores;
    /* 0x44 */ VehicleHealth m_vehicle;
};
CHECK_OFFSETOF(PlayerStageStatus, m_lives, 0x20);
CHECK_SIZEOF(PlayerStageStatus, 0x4C);

/* The singleton with all of it (accessor USA (GUPE8P) 0x80079808). */
class StageStatus : public Sonicteam::System::Singleton<StageStatus> {
  public:
    StageStatus();

    /* Returns null for a negative index. The index has to be below 2, which is not checked. */
    PlayerStageStatus *GetPlayer(int index);
    /* Goes on from the last save point: puts the clock back, takes a life from player 0 if there is
     * one, and resets the gauges and the players' other values. */
    void Continue();
    /* Resets everything. A stage starts with true, which also resets the lives. A restart passes
     * false: it takes a life from player 0, or sets the count to 5 when there is none left. */
    void Reset(bool resetLives);

    /* 0x000 */ SavePoints m_savePoints;
    /* 0x70C */ HeroDarkGauges m_gauges;
    /* 0x724 */ KeyCount m_keys;
    /* 0x728 */ PlayerStageStatus m_players[2];
    /* 0x7C0 */ u8 field_0x7C0[0x7C4 - 0x7C0];
};
CHECK_OFFSETOF(StageStatus, m_gauges, 0x70C);
CHECK_OFFSETOF(StageStatus, m_keys, 0x724);
CHECK_SIZEOF(StageStatus, 0x7C4);

#endif
