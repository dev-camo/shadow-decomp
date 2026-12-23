#ifndef GAME_BKLARVA_H
#define GAME_BKLARVA_H

#include "Game/SBkLarvaStateData.h"
#include "Game/SetEnemyBase.h"
#include "Game/Unk8018A374.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "Game/AttackCallback.h"
#include "Game/CharaColliBase.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/fn_801A35AC.h"
#include "layout_check.h"

#include "Game/CharCommand.h"
class EnemyCharInfo;
class GiMissionTarget;
class Target;

/* BkLarvaGenerator (class name from the name its constructor stores; USA (GUPE8P) 0x80189F00):
 * the BK_LARVA placement object, which spawns larvae. Member and method names are inferred. */
class BkLarvaGenerator : public SetEnemyBase {
  public:
    static const char *s_name;

    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    BkLarvaGenerator(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~BkLarvaGenerator();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner);
    /* Saves the number of larvae still to spawn in the owner's state (0x80189A4C, USA). */
    void fn_80189A4C();
    /* Reads the placement: position, rotation and parameters, then the boundary and the character
     * info's position (0x8018962C, USA; name inferred, as Balloon's). */
    void ReadOwner(UnkGadgetOwner_800C9CD0 *owner);
    /* Command handler bound in the constructor: sets bit 1 of command 0x19's flags. */
    void fn_80189610(CharCommand &command);
    /* The larvae's base speed: 12.5 times the MoveSpeedRatio parameter (0x80189600, USA; inferred). */
    float fn_80189600() const;
    /* field_0x13C (20.0) plus that base speed (0x8018B114, USA; inferred). Its copy stands right
     * behind Update, its only caller, so it is an inline function. */
    float fn_8018B114() const {
        return field_0x13C + fn_80189600();
    }

    /* The five motions all generators share: the first constructor loads them, the last
     * destructor releases them (USA 0x805809B8). */
    static _stMtnPlayWork *s_motions[5];
    /* Number of live generators (USA 0x805EF654). */
    static int s_count;
    /* The frame (UnkRecord_80336FF8::field_0x8) whose speed the shared motions last took (USA
     * 0x805EF658). */
    static u32 s_motionFrame;

    /* 0x38 */ boost::shared_ptr<EnemyCharInfo> m_charInfo;
    /* 0x40 */ Vector3 m_position;
    /* 0x4C */ UnkRotation3 m_rotation;
    /* 0x58 */ UnkParameters_8018A3D4 m_setData;
    /* 0x84 */ int field_0x84;
    /* 0x88 */ Unk8018A374 m_boundary;
    /* The placement's rotation as a matrix (ReadOwner). */
    /* 0xCC */ Matrix34 m_matrix;
    /* The inverse of m_matrix (ReadOwner). */
    /* 0xFC */ Matrix34 field_0xFC;
    /* m_matrix applied to (0, 1, 0): the placement's up direction (ReadOwner). */
    /* 0x12C */ Vector3 m_up;
    /* The boundary test's result for the player (Unk8018A374::fn_801A68C0). */
    /* 0x138 */ bool field_0x138;
    /* 0x13C */ float field_0x13C;
    /* 0x140 */ int field_0x140;
    /* Larvae currently playing their movement sound (BkLarva caps it at 3). */
    /* 0x144 */ int m_soundCount;
    /* Compared with zero by the destructor before it releases the owner (meaning unknown). */
    /* 0x148 */ int field_0x148;
    /* 0x14C */ u32 field_0x14C;

    enum {
        STATE_WAIT_RESOURCES = 0, /* the 0x10 resources are loaded: finds the blocks around it */
        STATE_WAIT_BLOCKS = 1,    /* waits for one of those blocks to be loaded */
        STATE_SPAWN = 2,          /* spawns one larva per frame until field_0x148 */
        STATE_WATCH = 3           /* tests the player against the boundary (names inferred) */
    };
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
    /* Moves the larva by its velocity (0x8018B12C, USA; not yet read). */
    void fn_8018B12C(float dt);

    enum {
        STATE_HIDDEN = 0,
        STATE_FALL = 1,
        STATE_WAIT = 2,
        STATE_MOVE = 3,
        STATE_HIT = 4,
        STATE_SPIN = 5 /* names inferred */
    };

    /* Command handler (0x8018A6D0, USA; behaviour not yet read). */
    void fn_8018A6D0(CharCommand &command);
    /* Attack callbacks: record the hit direction (0x8018A644, USA) and take the hit (0x8018A41C). */
    void fn_8018A644(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_8018A41C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Places the larva at a random point around the generator (0x8018B3F0, USA). */
    void fn_8018B3F0();
    /* Pushes the larva out of what its collision touches (0x8018A92C, USA). */
    void fn_8018A92C();

    /* The larva's number in its generator's spawn order. */
    /* 0x28 */ int m_index;
    /* m_index % 5: which of the shared motions the larva uses. */
    /* 0x2C */ int m_motionIndex;
    /* 0x30 */ BkLarvaGenerator *m_generator;
    /* 0x34 */ boost::shared_ptr<EnemyCharInfo> m_charInfo;
    /* 0x3C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_collision;
    /* 0x44 */ Unk801A35AC field_0x44;
    /* Set from the larva's shared motion (the constructor, through fn_80016390). */
    /* 0x4C */ RwMatrix field_0x4C;
    /* Seconds until the next decision of the current state. */
    /* 0x8C */ float m_timer;
    /* 0x90 */ boost::shared_ptr<Target> m_target;
    /* The constructor sets it when the generator's field_0x24 parameter is 1. */
    /* 0x98 */ bool field_0x98;
    /* 0x99 */ unsigned char field_0x99[0x9C - 0x99];
    /* Spin speeds of the hit larva around x and z, radians per second (state 4). */
    /* 0x9C */ float m_spinX;
    /* 0xA0 */ u32 field_0xA0;
    /* 0xA4 */ float m_spinZ;
    /* 0xA8 */ UnkSoundHandle_801D3DC8 field_0xA8;
    /* 0xC4 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0 or 2 from the constructor (a state, meaning unknown). */
    /* 0xCC */ int field_0xCC;
};
CHECK_SIZEOF(BkLarva, 0xD0);

#endif
