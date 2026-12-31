#ifndef GAME_ENEMY_BKLARVA_H
#define GAME_ENEMY_BKLARVA_H

#include "Game/Collision/CharaColliBase.h"
#include "Game/Enemy/SBkLarvaStateData.h"
#include "Game/Enemy/SetEnemyBase.h"
#include "Game/Enemy/EnemyBoundary.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "Game/Common/AttackCallback.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Enemy/EnemyModel.h"
#include "layout_check.h"

#include "Game/Common/CharCommand.h"
class EnemyCharInfo;
class GiMissionTarget;
class Target;

/* BkLarvaGenerator (class name from the name its constructor stores; USA (GUPE8P) 0x80189F00):
 * the BK_LARVA placement object, which spawns larvae. Member and method names are inferred. */
class BkLarvaGenerator : public SetEnemyBase {
  public:
    static const char *s_name;

    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    BkLarvaGenerator(Task *parent, SetAdapter *owner);
    virtual ~BkLarvaGenerator();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    /* Saves the remaining larva count in the owner's state (0x80189A4C, USA). */
    void SaveState();
    /* Read the placement and set up the boundary and rotation matrices. A saved count
     * replaces Num when the generator returns (USA 0x8018962C, name inferred). */
    void ReadOwner(SetAdapter *owner);
    // Marks only Generate as received (USA 0x80189610, name inferred).
    void OnCommand(CharCommand &command);
    /* BkLarva::Update picks a speed between these limits. The minimum is 12.5 times
     * MoveSpeedRatio (USA 0x80189600). The inline copy of GetMaxMoveSpeed at
     * 0x8018B114 immediately follows its only caller, BkLarva::Update. */
    float GetMinMoveSpeed() const;
    float GetMaxMoveSpeed() const {
        return m_moveSpeedRange + GetMinMoveSpeed();
    }

    /* The five motions all generators share: the first constructor loads them, the last
     * destructor releases them (USA 0x805809B8). */
    static _stMtnPlayWork *s_motions[5];
    /* Number of live generators (USA 0x805EF654). */
    static int s_count;
    /* The frame (GameClock::stageFrameCount) whose speed the shared motions last took (USA
     * 0x805EF658). */
    static u32 s_motionFrame;

    /* State names inferred from UpdateBody. The PS2 release (SLUS-21261, 0x3D0FB4) reads a byte
     * for this state. GameCube reads a word. */
    enum State {
        STATE_WAIT_RESOURCES = 0, /* Find the blocks after the stage and resources load. */
        STATE_WAIT_BLOCKS = 1,    /* Wait for any one of those blocks. */
        STATE_SPAWN = 2,          /* Spawn one larva per update. */
        STATE_WATCH = 3           /* Check for the player every eight frames. */
    };

    /* 0x38 */ boost::shared_ptr<EnemyCharInfo> m_charInfo;
    /* 0x40 */ Vector3 m_position;
    /* 0x4C */ Angle3 m_rotation;
    /* 0x58 */ BkLarvaSetData m_setData;
    /* 0x84 */ State m_state;
    /* 0x88 */ EnemyBoundary m_boundary;
    /* The placement's rotation as a matrix (ReadOwner). */
    /* 0xCC */ Matrix34 m_rotationMatrix;
    /* The inverse of m_rotationMatrix (ReadOwner). */
    /* 0xFC */ Matrix34 m_inverseRotation;
    /* ReadOwner rotates (0, 1, 0) into the placement's up direction. */
    /* 0x12C */ Vector3 m_up;
    /* The most recent search test for player one. */
    /* 0x138 */ bool m_playerInSearchRange;
    /* 0x13C */ float m_moveSpeedRange;
    /* 0x140 */ int m_spawnCount;
    /* Larvae currently playing their movement sound (BkLarva caps it at 3). */
    /* 0x144 */ int m_soundCount;
    /* Starts at Num and drops when a larva runs STATE_HIT or is taken by a vacuum. */
    /* 0x148 */ int m_larvaCount;
    /* 0x14C */ u32 field_0x14C;
};
CHECK_SIZEOF(BkLarvaGenerator, 0x150);

/* BkLarva (class name from the name its constructor stores; USA 0x8018BB68): one larva, spawned by
 * a BkLarvaGenerator. */
class BkLarva : public Task {
  public:
    static const char *s_name;

    BkLarva(BkLarvaGenerator *generator, int index);
    virtual ~BkLarva();
    virtual void Update(float dt);
    /* Applies velocity and collision pushes, then places the model and the target
     * (USA 0x8018B12C). Member, method and state names are inferred. */
    void UpdateMovement(float dt);

    /* Update reads a byte for the state on PS2 (SLUS-21261, 0x3D2480) and a word on GameCube. */
    enum State {
        STATE_HIDDEN = 0,
        STATE_FALL = 1,
        STATE_WAIT = 2,
        STATE_MOVE = 3,
        STATE_HIT = 4,
        STATE_SPIN = 5
    };

    // Handles Vacuum and marks every command as received (USA 0x8018A6D0, name inferred).
    void OnCommand(CharCommand &command);
    /* The callbacks of the collision's attack object (names inferred): OnHitBefore (0x8018A644,
     * USA) stores the direction of the hit, OnDamage (0x8018A41C) takes the hit. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Picks a position around the generator and copies its rotation (USA 0x8018B3F0). */
    void SetSpawnPose();
    /* Adds the push from the collision hits to the next movement delta (USA 0x8018A92C). */
    void AccumulateCollisionPush();

    /* The larva's number in its generator's spawn order. */
    /* 0x28 */ int m_index;
    /* m_index % 5: which of the shared motions the larva uses. */
    /* 0x2C */ int m_motionIndex;
    /* 0x30 */ BkLarvaGenerator *m_generator;
    /* 0x34 */ boost::shared_ptr<EnemyCharInfo> m_charInfo;
    /* 0x3C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_collision;
    /* 0x44 */ EnemyModel m_model;
    /* Transform of the body node in the shared motion, before placing the model. */
    /* 0x4C */ RwMatrix m_motionMatrix;
    /* Seconds until the next decision of the current state. */
    /* 0x8C */ float m_timer;
    /* 0x90 */ boost::shared_ptr<Target> m_target;
    /* Enabled while dropping and when a hit sends the larva spinning. */
    /* 0x98 */ bool m_useGravity;
    /* 0x99 */ unsigned char field_0x99[0x9C - 0x99];
    /* Radians per second about X and Z. STATE_HIT sets both, STATE_SPIN applies them. */
    /* 0x9C */ float m_spinX;
    /* 0xA0 */ u32 field_0xA0;
    /* 0xA4 */ float m_spinZ;
    /* 0xA8 */ AudioLoopHandle m_moveSound;
    /* 0xC4 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0xCC */ State m_state;
};
CHECK_SIZEOF(BkLarva, 0xD0);

#endif
