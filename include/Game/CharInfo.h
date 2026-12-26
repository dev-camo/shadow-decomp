#ifndef GAME_CHARINFO_H
#define GAME_CHARINFO_H

#include "Game/FrameTime.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/PlayerManage.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;

/* CharInfo (class name from RTTI): the 0x64-byte base class of the character infos of gadgets,
 * enemies, bosses and other objects (GadgetCharInfo, EnemyCharInfo, BossCharInfo, ...). The layout
 * comes from its constructor; the names of its members, functions and enumerators are inferred. The
 * vtable pointer sits at 0x38, after the members declared before the first virtual function. */
class CharInfo {
  public:
    /* What sort of object it is. The table of the character infos (UnkCharInfoTable_800DDF20) has a
     * list for each category. The PS2 release (SLUS-21261) keeps the category and the id in one
     * byte each (its constructor at 0x2C87C0). */
    enum Category {
        CATEGORY_NONE,
        CATEGORY_PLAYER,
        CATEGORY_NPC,
        CATEGORY_ENEMY, /* also the bosses */
        CATEGORY_GADGET,
        CATEGORY_VEHICLE = 6
    };

    /* Which object it is, for the code that looks for one object or treats it in a special way.
     * Most gadgets have a number of their own. The enumerators are named after the classes that use
     * them; the numbers that are missing are not used. */
    enum Id {
        ID_NONE,   /* HintCollision, HintController and most kinds of SetCollision */
        ID_PLAYER, /* any Player::PlayerBase, also the NPCs and Boss Sonic */
        ID_INTERNAL_OPTION,
        ID_EXTERNAL_OPTION,
        ID_CONTAINER, /* also BlastBreak, Footing, HintRing and TargetSwitch */
        ID_SPRING,    /* also ElecCoreProgram, ElecSearchLight, LightColli and TestNakazawa */
        ID_DASH_PANEL,
        ID_GOAL_RING,
        ID_BALLOON,
        ID_SWITCH,
        ID_JUMP_BOARD,
        ID_DASH_RING,
        ID_SAVE_POINT,
        ID_BOMB = 0xE,
        ID_FAN = 0x10,
        ID_BREAK_OBJ,
        ID_SECRET_KEY = 0x13,
        ID_SECRET_DOOR,
        ID_CAPTURE_CAGE = 0x16,
        ID_ITEM_BOX,
        ID_UP_DOWN_REEL,
        ID_POISON_GAS,
        ID_FIRE,
        ID_WARP_HOLE,
        ID_ENERGY_CORE,
        ID_ROCKET = 0x1E,
        ID_FOOTING_MOVABLE = 0x20, /* also ElecFootingRotate and ElecPanel */
        ID_DAMAGE_BLOCK,
        ID_DOOR,
        ID_BREAK_WALL,
        ID_ELEVATOR,
        ID_TURN_OVER,
        ID_RING,
        ID_WEIGHT,
        ID_STRETCH_GRASS,
        ID_VINE,
        ID_TORNADO,
        ID_POWER_DEVICE_CAGE,
        ID_ROLL_CIRCLE,
        ID_STONE_POLE,
        ID_FALLING_STONE,
        ID_STONE_STATUE,
        ID_EGG_FLEET,
        ID_EGG_CANNON,
        ID_POWER_DEVICE_NAKED,
        ID_VEHICLE,
        ID_WEAPON, /* a weapon that lies on the ground (Game/SetWeapon.h) */
        ID_CATAPULT = 0x36,
        ID_CATAPULT_RIDDEN, /* the catapult while something stands on it that can launch it */
        ID_CATCH_STICK,     /* also ElecBar */
        ID_SET_PARTICLE,
        ID_CAGE,
        ID_CREAM,
        ID_CHAO_HOLDER,
        ID_EGG_BALLOON,
        ID_COMMAND_COLLISION,
        ID_EGG_BALLOON_CONTROLLER,
        ID_SECRET_DISK,
        ID_CIRCUS_BALL,
        ID_CIRCUS_POLE,
        ID_COASTER,
        ID_THREAT_OBJ_HOLDER,
        ID_STICK,
        ID_FIRE_BALL,
        ID_PARK_BALLOON,
        ID_PARK_BALLOON_GENERATOR,
        ID_SCORE,
        ID_GONG,
        ID_MONSTER,
        ID_CANDLE_STICK,
        ID_GIANT_LANTERN,
        ID_HEALING_UNIT,
        ID_CITY_CHAOS_EMERALD,
        ID_FALL_BUILDING_HOLDER,
        ID_CITY_LASER_HOLDER,
        ID_CITY_GADGET,
        ID_HELICOPTER,
        ID_CITY_BOMB_BIG,
        ID_CITY_BOMB_SMALL,
        ID_ELEC_BARRIER, /* also ElecBlock, ElecBomb and ElecFireWall */
        ID_ELEC_SECURITY_CODE,
        ID_ELEC_CIRCUIT,      /* also the walls, pillars and other shapes of the "ELEC" gadgets */
        ID_ELEC_ACCESS_PANEL, /* also ElecCircuitEntrance/Exit and ElecCristalWallSwitch */
        ID_ELEC_CIRCUIT_COLLI,
        ID_BOMBING_WALL,
        ID_RESEARCHER,
        ID_BOMB_SERVER,
        ID_GUN_LIFT,
        ID_DEFENSE_SYSTEM,
        ID_DEFENSE_SHIELD,
        ID_METEOR,
        ID_METEORS,
        ID_GRIND_GADGET,
        ID_ARK_CANNON,
        ID_SPACE_GADGET,
        ID_GRAVITY_CHANGE_SWITCH,
        ID_GRAVITY_CHANGE_ZONE,
        ID_GRAVITY_CHANGE_COLLISION,
        ID_GRAVITY_SIGN_BOARD,
        ID_BACK_DROP,
        ID_FOOTING_BREAK,
        ID_FOOTING_BREAK_2, /* the second of FootingBreak's two character infos */
        ID_FOOTING_ROLL,
        ID_ARK_LASER,
        ID_CHAOS_CONTROL_CANCEL_ON, /* this one to ID_NO_INPUT: kinds of SetCollision */
        ID_CHAOS_CONTROL_CANCEL_OFF,
        ID_CHAOS_CONTROL_STOP,
        ID_FLY_END,
        ID_LAUNCH_CONTINUE,
        ID_NO_INPUT,
        ID_FRUIT,
        ID_BREAKABLE_ORNAMENT,
        ID_ORNAMENT,
        ID_SECURITY_LASER,
        ID_SUPER_COMPUTER,
        ID_POP_FOOTING,
        ID_CLOSE_WALL,
        ID_MAGMA,
        ID_MAGMA_GUARD,
        ID_DEFENSE_WALL,
        ID_ESCAPE_PLANE,
        ID_ESCAPE_PLANE_CONTROLLER,
        ID_ESCAPE_PLANE_RAIL,
        ID_RAIL_SWITCH,
        ID_DEBUG_MISSION_CLEAR_COLLISION = 0x84,
        ID_MISSION_CLEAR_COLLISION,
        ID_DARK_SPIN_ENTRANCE,
        ID_WATCH_CAMERA,
        ID_SET_GENERATOR,
        ID_PARACHUTE,
        ID_BA_SHIELD,
        ID_BA_SWITCH, /* also BDHologram */
        ID_BD_TRUE,
        ID_BA_GUN_SHIP,
        ID_BA_MINE,
        ID_SUCTION_PILLAR = 0x90,
        ID_BK_TANK,
        ID_BK_TANK_CONTROLLER,
        ID_GUN_BUILDING,
        ID_BREAK_ROAD,
        ID_FALL_ROAD,
        ID_SET_SE_LOOP,
        ID_SET_SE_ONE_SHOT,
        ID_THROW_BOMB,
        ID_GUN_SOLDIER, /* the enemies in the order of UnkEnemyKind */
        ID_GUN_BEETLE,
        ID_GUN_BIGFOOT,
        ID_GUN_ROBOT,
        ID_BK_GIANT,
        ID_BK_SOLDIER,
        ID_BK_WING_LARGE,
        ID_BK_WING_SMALL,
        ID_BK_WORM,
        ID_BK_LARVA,
        ID_BK_CHAOS,
        ID_BK_NINJA,
        ID_EGG_PAWN,
        ID_EGG_PIERROT,
        ID_EGG_SHADOW_ANDROID,
        ID_BLACK_BULL, /* the bosses */
        ID_HEAVY_DOG,
        ID_BLACK_DOOM,
        ID_EGG_MECA,
        ID_DIABLON,
        ID_EGG_LAST_MECH,
        ID_DEVIL_DOOM
    };

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ UnkRotation3 m_rotation; /* radians */
    /* In units per second. ElecFootingRotate, EggCannonBullet, Meteor, Meteors, Monster and
     * RollCircle store the movement of their last update here instead. */
    /* 0x18 */ Vector3 m_velocity;
    /* 0x24 */ Vector3 m_acceleration;
    /* The order of the three rotations, 0 to 2 (see fn_8001E070). The North American Xbox release
     * checks the one that a collision setting has for the object: "illegal rotate order"
     * (0x17D540). */
    /* 0x30 */ s32 m_rotateOrder;
    /* The kind of a weapon that lies on the ground (Game/SetWeapon.h), otherwise 0. */
    /* 0x34 */ int m_weaponKind;

    /* The category starts as CATEGORY_NONE; the derived classes and the factories set it. */
    CharInfo(Id id);
    virtual ~CharInfo();
    /* The remaining virtual functions stand in the order of CharInfo's vtable (0x8053D540).
     *
     * ReceiveCommand is what every sender calls with a new command; the overrides pass it on to a
     * command unit or delete it. Its name is inferred from GadgetCharInfo::PrepareReceiveCommand,
     * which creates the unit. fn_801DC97C takes a command as well; its overrides read the command
     * type at 0x4 and the flags at 0x7. */
    virtual void SetUserID(int userID) {
        m_userID = userID;
    }
    virtual void ReceiveCommand(CharCommand *command);
    virtual void fn_801DC97C(CharCommand *command);
    /* What the object is and what it can do, mostly for the gadgets that it touches (names
     * inferred; bool because the callers test only the low byte of the result). A vehicle answers
     * IsPlayerOrNpc, CanGetItem and IsPlayer for its rider. For Boss Sonic all six are false. */

    /* A player, an NPC or the internal option of one of them. */
    virtual bool IsPlayerOrNpc() {
        return false;
    }
    /* Takes rings and items: the same objects and the external options. */
    virtual bool CanGetItem() {
        return false;
    }
    /* As IsPlayerOrNpc, but false for every vehicle. Nothing calls it. */
    virtual bool IsPlayerOrNpcCharacter() {
        return false;
    }
    /* As IsPlayer, but false for every vehicle. */
    virtual bool IsPlayerCharacter() {
        return false;
    }
    /* A player or its internal option. */
    virtual bool IsPlayer() {
        return false;
    }
    /* Takes a RecoverCommand, which the blast of a HealingUnit sends: the enemies and the
     * Researcher gadget. */
    virtual bool CanRecover() {
        return false;
    }

    /* Returns the user's number (name inferred). The PS2 release (SLUS-21261) keeps a copy, at
     * 0x399A50, for two calls (0x39999C and 0x57C090); no copy is known in the GameCube releases.
     * Player::Executer::OnCommand and Player::GetItemCommand, which change the number afterwards,
     * read the member itself; with this accessor they get one instruction more. */
    int GetUserID() const {
        return m_userID;
    }

    /* Sets the category (name inferred).
     * Matching workaround: this inline member stands for an unknown original accessor. Called
     * through a smart pointer, an inline member leaves the smart pointer's operator-> out of line,
     * as CreateGadgetCharInfo (0x8015CB88 and 0x8015CD90) and the Researcher's factory do where
     * they store the category; a plain member store expands the operator in place. Revisit when the
     * original accessor is identified. */
    void SetCategory(Category category) {
        m_category = category;
    }
    /* Returns the category (name inferred). The original has one copy, at 0x800AB514 in USA
     * (GUPE8P), after the constructor of Player::ExternalOption, the first function in the link
     * that calls it (0x800AB4D4). The PS2 release has a copy too (0x3D7530). */
    Category GetCategory() const {
        return m_category;
    }
    /* The original has one copy, at 0x80087F84 in USA (GUPE8P), with three callers: 0x80087E64 and
     * 0x800AAEB8 through a shared pointer to a Player::PlayerBase and 0x801B682C through a shared
     * pointer to a CharInfo. The first of them loads the time only after it has set up the next
     * argument (0x80087E68-0x80087E70); through a pointer to const ScaledTime this compiler loads
     * it first. The PS2 release calls its copy (0x37A8B0) in 29 places. */
    ScaledTime *GetFrameTime() const {
        return m_frameTime;
    }
    /* Matching workaround: as SetCategory, this inline member stands for an unknown original
     * accessor. Player::PlayerOptions::Update calls the operator-> of both smart pointers and
     * GetFrameTime out of line where it copies this pointer (0x800AAEB4-0x800AAEC8), which this
     * compiler does only for the arguments of an inline call that is a whole statement; a plain
     * member store expands them in place (Update has 0xDC bytes then, not 0xE8). Revisit with
     * SetCategory. */
    void SetFrameTime(ScaledTime *frameTime) {
        m_frameTime = frameTime;
    }
    /* Returns the id (name inferred).
     * Matching workaround: like SetCategory, this inline member stands for an unknown original
     * accessor. Where the original switches on the id through a smart pointer, it calls the smart
     * pointer's operator-> out of line and reads the id in place (fn_801C067C at 0x801C0794,
     * Player::PlayerCharaColliImpl::Update at 0x8009616C and 0x80096268, CanStartChaosControl at
     * 0x80097178, Player::Control::UserInput at 0x800A0D60 and Vehicle::BirdBase::BirdBase at
     * 0x802C9878). Switching on the member itself expands the operator in place. fn_8015BB28 needs
     * this accessor as well (three words differ without it). No out-of-line copy of it is known.
     * Revisit when the original accessor is identified. */
    Id GetId() const {
        return m_id;
    }
    /* Sets the id (name inferred).
     * Matching workaround: as SetCategory, this inline member stands for an unknown original
     * accessor; the Catapult gadget's command handler calls the operator-> of its character info
     * pointer out of line where it stores the id. Revisit with SetCategory. */
    void SetId(Id id) {
        m_id = id;
    }
    /* Stores the first 15 characters of name in m_name (0x801DC984). */
    void SetName(const char *name);

    /* The name of the object, for the debug texts and for the task of a
     * GadgetPickup::PickupBase. */
    /* 0x3C */ char m_name[0x10];
    /* 0x4C */ u32 field_0x4C; /* cleared by the constructor and never read; see SetName */
    /* 0x50 */ Id m_id;
    /* The number of the user who plays the character or drives the vehicle, 0 or 1; -1 for all
     * others. It selects the user's pad, camera and PlayerStageStatus. */
    /* 0x54 */ int m_userID;
    /* The index of the object's node in the table of character infos
     * (UnkCharInfoTable_800DDF20::field_0x0); -1 before fn_801DCD8C has added it. */
    /* 0x58 */ int m_nodeIndex;
    /* 0x5C */ Category m_category;
    /* The length of the frame that counts for the object. The constructor points it at
     * g_gameState.frameTime.character and PlayerShadow's constructor at g_gameState.frameTime.play;
     * a vehicle uses that of its rider. */
    /* 0x60 */ ScaledTime *m_frameTime;
};
CHECK_SIZEOF(CharInfo, 0x64);

/* An empty shared pointer that callers pass where no character info is wanted (behaviour inferred
 * from its uses). */
extern boost::shared_ptr<CharInfo> lbl_805EE698;

/* Another default-constructed shared pointer of the same kind, set up by the start-up function
 * at 0x801DCABC (behaviour inferred from its uses). */
extern boost::shared_ptr<CharInfo> lbl_805EF980;

extern "C" {
/* Builds the character info's world matrix: the identity, then its position and its three
 * rotations, in the order that m_rotateOrder selects; does nothing when matrix is null
 * (behaviour inferred from its body). */
void fn_8015CEA0(const CharInfo *info, Matrix34 *matrix);
/* Returns value (its body is a single blr). Weapon::ChaosSpear::ChaosSpear passes
 * m_rotateOrder through it to fn_8040FFBC. */
int fn_801DBD00(int value);
/* True for a player (CharInfo::CATEGORY_PLAYER) and for the two options of a player (defined in
 * Meteor.cpp; behaviour from its body). */
bool fn_8021C958(const boost::shared_ptr<CharInfo> &info);
}

#endif
