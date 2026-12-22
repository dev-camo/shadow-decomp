#ifndef GAME_PLAYERBASE_H
#define GAME_PLAYERBASE_H

#include "Game/CharInfo.h"
#include "Game/CharaColliMoveArgs.h"
#include "Game/EffectKage.h"
#include "Game/PlayerMotionEventArgs.h"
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

namespace Vehicle {
class TVehicleBase;
class UnkCharaColliMoveRecord_803334A4;
} // namespace Vehicle

/* Multi-word bit set template used for PlayerBase offset 0xA8 (placeholder type; method names
 * Set/Reset inferred, matching UnkBitFlagWord<T>). The 3-word constructor at 0x8007A4D4 clears its
 * three words, and history records copy it with its assignment at 0x80095364. Out-of-class template
 * definitions of Set (USA (GUPE8P) 0x80076CA8) and Reset (0x80076CC8) place their weak copies
 * after vtable-triggered inline virtuals in PlayerBehaviorElectricCircuit.cpp. */
template <int N> class UnkBitFlagArray {
  public:
    UnkBitFlagArray();
    UnkBitFlagArray(const UnkBitFlagArray &bits);
    UnkBitFlagArray &operator=(const UnkBitFlagArray &bits);
    void Set(int bit);
    void Reset(int bit);
    /* Clears every bit, as the constructor does (name inferred). */
    void Clear();

    /* 0x0 */ u32 field_0x0[N];
};

template <int N> UnkBitFlagArray<N>::UnkBitFlagArray() {
    for (int i = 0; i < N; ++i) {
        field_0x0[i] = 0;
    }
}

template <int N> UnkBitFlagArray<N>::UnkBitFlagArray(const UnkBitFlagArray &bits) {
    for (int i = 0; i < N; ++i) {
        field_0x0[i] = bits.field_0x0[i];
    }
}

template <int N> UnkBitFlagArray<N> &UnkBitFlagArray<N>::operator=(const UnkBitFlagArray &bits) {
    for (int i = 0; i < N; ++i) {
        field_0x0[i] = bits.field_0x0[i];
    }
    return *this;
}

template <int N> void UnkBitFlagArray<N>::Set(int bit) {
    field_0x0[static_cast<u32>(bit) >> 5] |= 1u << (bit & 31);
}

template <int N> void UnkBitFlagArray<N>::Reset(int bit) {
    field_0x0[static_cast<u32>(bit) >> 5] &= ~(1u << (bit & 31));
}

template <int N> void UnkBitFlagArray<N>::Clear() {
    for (int i = 0; i < N; ++i) {
        field_0x0[i] = 0;
    }
}

typedef UnkBitFlagArray<3> UnkPlayerFlags_8007A4D4;
CHECK_SIZEOF(UnkPlayerFlags_8007A4D4, 0xC);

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

    /* 0x0 */ boost::scoped_ptr<Player::PlayerCharaColliImpl> field_0x0;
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

    /* The name is inferred from fn_800A85B0, which adds dt to the timer and resets it on
     * a mapped button flag or stick movement.
     * Matching workaround: inferred from the float load order in Executer::fn_800A72E4 and
     * NpcSonicType::Update. Both read field_0x84 after loading zero. Direct reads reverse
     * the loads. Revisit if an out-of-line input accessor is identified. */
    float GetIdleTime() const {
        return field_0x84;
    }

    /* 0x00 */ Fn8040Vector2 field_0x0;
    /* 0x08 */ Fn8040Vector2 field_0x8;
    /* 0x10 */ Fn8040DB6CEntry *field_0x10;
    /* 0x14 */ u32 field_0x14;
    /* 0x18 */ u32 field_0x18;
    /* 0x1C */ u32 field_0x1C;
    /* 0x20 */ u32 field_0x20;
    /* 0x24 */ u32 field_0x24;
    /* 0x28 */ u32 field_0x28;
    /* 0x2C */ u32 field_0x2C[22];
    /* 0x84 */ float field_0x84;
};
CHECK_SIZEOF(UnkObject_80079F8C, 0x88);
CHECK_OFFSETOF(UnkObject_80079F8C, field_0x0.x, 0x0);
CHECK_OFFSETOF(UnkObject_80079F8C, field_0x0.y, 0x4);
CHECK_OFFSETOF(UnkObject_80079F8C, field_0x18, 0x18);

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
    /* Clears field_0x0, sets field_0xC to (0, 1, 0), clears field_0x18, field_0x1C and
     * field_0x24, and sets field_0x20 to the float at USA (GUPE8P) 0x805F29B8 (0x8009368C;
     * behaviour from its body). */
    UnkPlayerRecord_800A2FC8();

    /* 0x00 */ Fn8040Vector3 field_0x0;
    /* 0x0C */ Fn8040Vector3 field_0xC;
    /* A flag word; Player::Behavior::Fall tests bit 0 (0x80080A54 in USA (GUPE8P)). */
    /* 0x18 */ u32 field_0x18;
    /* 0x1C */ u32 field_0x1C;
    /* 0x20 */ float field_0x20;
    /* 0x24 */ bool field_0x24;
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

/* PlayerBase::field_0x218 is a boost::scoped_ptr<UnkObject_80079F8C> (its destructor at USA
 * (GUPE8P) 0x80079E64 calls UnkObject_80079F8C::~UnkObject_80079F8C with flag 1 via
 * boost::checked_delete). */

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
 * 0x290 bytes. Its constructor (0x80079F04) initialises members from 0x68 through 0x28C, and a
 * derived class's constructor starts its own members at 0x290 (0x80077328-3C). Gadgets cast the
 * character info they act on to it. Few members are mapped: the flags at 0xA0 and 0xA4, the
 * three-word bit set at 0xA8 (the TornadoCollision gadget tests bit 0x14), the vectors at
 * 0xB8, 0xDC and 0x1C8 that Player::Behavior::Super reads, the vector at 0xE8 (the ElecFan gadget
 * scales it by -30 into the acceleration it sends the player), the matrix at 0x1E4 and the float
 * at 0x274 that Game/PlayerEffect.cpp's camera demo uses, the flags at 0x214, the owned
 * UnkObject_80079F8C at 0x218 (a boost::scoped_ptr), the command unit at 0x21C, the weak pointer
 * at 0x260, the tasks at 0x268 and 0x26C and the pointers
 * at 0x224 (the Player::Controller task), 0x22C (the Player::Executer task), 0x230 (see
 * Player::PlayerMotion), 0x234 (Player::Attack), 0x238 (Player::WeaponBase), 0x23C
 * (Player::Effect), 0x240 (Player::SoundBase), 0x244 (see UnkObject_80079BA4), 0x248 (see
 * UnkObject_80095BD4), 0x24C (see PlayerTargetBase), 0x250 (the owned history ring),
 * 0x254 (see UnkPlayerOptions_800AAF64) and 0x278 (see UnkPlayerRecord_800A2FC8). The
 * Player::Executer task also updates the vectors at 0xD0, 0xF4 and 0x100, the rotation at 0x10C
 * and the matrices at 0x11C and 0x14C. Player::SoundBase's constructor stores the new sound task
 * at 0x240 and its destructor clears it. Player::Effect's constructor stores the effect task at
 * 0x23C and its destructor clears it. The motion task dispatches events through the callback at
 * 0x74 and mirrors its work flags at 0xB4.
 *
 * Its vtable (0x80520310, 0x54 bytes) overrides the destructor and the first three CharInfo slots
 * and adds nine slots. The added slots are named after their implementations here, or, for the
 * three pure ones, after the implementations in the subclass vtable at 0x8051FF2C; their purpose
 * is unknown and the signatures are inferred from the implementations and callers noted. */
class PlayerBase : public PlayerObject {
  public:
    PlayerBase(int arg0, UnkCharacterId character, const char *name);
    virtual ~PlayerBase();
    /* 0x800798E8: also stores the argument at 0x54, then passes it on to the object at 0x254. */
    virtual void fn_8007A4CC(int arg0);
    virtual void fn_801DC980(CharCommand *command);
    virtual void fn_801DC97C(CharCommand *command);

    /* Creates the objects at 0x250 and 0x254 (reads only this). */
    virtual void fn_80079AB0();
    /* Pure. The subclass implementations clear (fn_80073AA8) and set (fn_80073A80) a flag and
     * return nothing, and the third (fn_80073A20) returns 0 or 1. */
    virtual void fn_80073AA8() = 0;
    virtual void fn_80073A80() = 0;
    virtual bool fn_80073A20() = 0;
    /* Empty here; Player::Behavior::Throw::fn_802EB4B8 passes a PickupCharInfo weak_ptr to
     * fn_800735F8 (USA (GUPE8P) 0x8008FF08), and the call at 0x80076E40-50 to fn_800735FC passes
     * only this. */
    virtual void fn_800735F8(const boost::weak_ptr<PickupCharInfo> &target);
    virtual void fn_800735FC();
    virtual void fn_80073600();
    /* The override at 0x80076D24 (Player::Player, vtable 0x805200AC) returns a copy of its weak
     * pointer at 0x290 (fn_80076D48, which calls the weak count's copy constructor at 0x80076D6C). Player::Shadow::ShadowMotion
     * locks the result into a boost::shared_ptr<PickupCharInfo> (0x80076F60 constructs that type
     * when the pointer has expired), which gives the pointee type. */
    virtual boost::weak_ptr<PickupCharInfo> fn_80073604();
    /* Returns false when bit 0x24 or 0x20 of the bit set at 0xA8 is set, when the word at 0x54 is
     * negative or when fn_80178B5C finds no object for it; otherwise whether fn_8016F280 returns
     * 0 for that object. */
    virtual bool fn_80079770();

    /* Matching workaround: inline setter for field_0x274 (name inferred) so that call sites under
     * -inline noauto,level=1,deferred keep boost::shared_ptr<PlayerBase>::operator->() out of line
     * (measured in Game/PlayerBehaviorSliding.cpp: direct assignment shrinks fn_8008D8C4 from 0x9C
     * to 0x64 bytes and fn_802EB454 from 0x80 to 0x6C bytes by inlining operator->()). Revisit when
     * the original PlayerBase accessor or inline depth rule is established. */
    void SetField0x274(float value) {
        field_0x274 = value;
    }
    /* Returns field_0x274 (name unknown; emitted out of line at 0x8007E514 in USA (GUPE8P) in
     * PlayerBehaviorDriveVehicle, where Player::Behavior::Fall also calls it through the smart
     * pointer's operator->). */
    float fn_8007E514() {
        return field_0x274;
    }

    /* Collision-event callback (assigned via fn_80086228, cleared via fn_800858B0). */
    /* 0x068 */ UnkCollisionEventCallback_8007A3D4 field_0x68;
    /* The motion task dispatches its decoded events through this callback. */
    /* 0x074 */ UnkMotionEventCallback_8007A390 field_0x74;
    /* 0x080 */ int field_0x80;
    /* 0x084 */ int field_0x84;
    /* 0x088 */ int field_0x88;
    /* Four times that the controller's state counts down at every update while they are greater
     * than 0.0f, stopping at 0 (fn_8009EF64 in Game/PlayerController.cpp, by the float that the
     * pointer at 0x60 refers to), with one exception: the time at 0x98 is not counted down while
     * the character info that fn_80095A10 gives for the object at 0x248 has 0x34 in its word at
     * 0x50. When the time at 0x8C or 0x94 is not greater than 0.0f, the update clears a bit of the
     * bit set at 0xA8 if it is set (0x2B and 0x2F) and calls fn_800791BC or fn_80079074. */
    /* 0x08C */ float field_0x8C;
    /* 0x090 */ int field_0x90;
    /* 0x094 */ float field_0x94;
    /* 0x098 */ float field_0x98;
    /* 0x09C */ float field_0x9C;
    /* Player::Behavior::Super sets bits 2, 7 and 9 when it starts and resets them when it ends. */
    /* 0x0A0 */ UnkBitFlags_80014E04 field_0xA0;
    /* Constructed at 0x80079F6C-0x80079F70; the history record update copies it. Holds requests
     * that the controller's state handles at every update: bit 1 (a DamageCommand with 10.0f),
     * bits 2 and 3 (bit 0x13 of the bit set at 0xA8 cleared or set, and a DeadCommand) and bit 9
     * (see fn_8009EF64). It resets bits 1, 2 and 3 when it handles them; fn_8009728C resets bits 0
     * and 4. */
    /* 0x0A4 */ UnkBitFlags_80014E04 field_0xA4;
    /* A bit set of three words, which the constructor initialises at 0xA8, 0xAC and 0xB0; bit n
     * is in word n / 32 (fn_8006CD78). fn_80079770 tests bits 0x24 and 0x20 of the set, the
     * TornadoCollision gadget bit 0x14 and Player::Behavior::Super bits 0x1B and 0x3C. */
    /* 0x0A8 */ UnkPlayerFlags_8007A4D4 field_0xA8;
    /* The motion task mirrors its sixteen control work flags here. */
    /* 0x0B4 */ UnkBitFlags_80014E04 field_0xB4;
    /* 0x0B8 */ Fn8040Vector3 field_0xB8;
    /* Player::Shadow::ShadowMotion stores here how far the motion control moved the root this
     * frame (0x800B4A68), or the zero vector. */
    /* 0x0C4 */ Fn8040Vector3 field_0xC4;
    /* Player::Executer's fn_800A7D78 copies the position here near the end of its update, and its
     * command handler stores a command's new position here, in the position and at 0xDC. */
    /* 0x0D0 */ Fn8040Vector3 field_0xD0;
    /* 0x0DC */ Fn8040Vector3 field_0xDC;
    /* 0x0E8 */ Fn8040Vector3 field_0xE8;
    /* Passed as the onto vector of fn_8040F990 by ShadowMotion's state function at 0x800B33D8.
     * Player::Executer's fn_800A7700 sets it to the vector at 0xE8, or through fn_800932B4 to the
     * one at 0x1C8 or 0xE8, and turns the vector (0, 1, 0) onto it for the rotation at 0x10C. */
    /* 0x0F4 */ Fn8040Vector3 field_0xF4;
    /* Player::Executer's fn_800A7700 clears it and, while bit 0 of the bit set at 0xA8 is set,
     * sets it to a multiple of the vector at 0xF4 or 0x1C8 and adds it to CharInfo's vector at
     * 0x24. */
    /* 0x100 */ Fn8040Vector3 field_0x100;
    /* A quaternion (fn_800934FC's result), the matrix of its rotation (fn_8040B228) and that
     * matrix's inverse (fn_8040BEF8), all three set by Player::Executer's fn_800A7700. */
    /* 0x10C */ Fn8040Vector4 field_0x10C;
    /* 0x11C */ Fn8040Matrix34 field_0x11C;
    /* 0x14C */ Fn8040Matrix34 field_0x14C;
    /* 0x17C */ Fn8040Vector3 field_0x17C;
    /* 0x188 */ Fn8040Vector4 field_0x188;
    /* ShadowMotion copies it to the matrix at 0xA0 of Player::PlayerMotion before it turns it by
     * CharInfo::m_rotation (0x800B4834-0x800B4870). */
    /* 0x198 */ Fn8040Matrix34 field_0x198;
    /* Passed as the onto vector of fn_8040F990, which takes it to be of unit length. */
    /* 0x1C8 */ Fn8040Vector3 field_0x1C8;
    /* 0x1D4 */ Fn8040Vector4 field_0x1D4;
    /* Game/PlayerEffect.cpp's camera demo multiplies its camera matrix by it. */
    /* 0x1E4 */ Fn8040Matrix34 field_0x1E4;
    /* Player::Shadow::ShadowExecuter's fn_800AF2BC tests bit 1 of it. */
    /* 0x214 */ UnkBitFlags_80014E04 field_0x214;
    /* 0x218 */ boost::scoped_ptr<UnkObject_80079F8C> field_0x218;
    /* The constructor assigns a new command unit to it (0x8007A0CC). The destructor passes its
     * address to the shared pointer's destructor (0x80079BFC-0x80079C04), which releases the
     * player's reference to the unit; the unit can still have other owners.
     * Player::Shadow::ShadowExecuter's constructor binds its command handler to the unit. */
    /* 0x21C */ boost::shared_ptr<CharCommandUnit> field_0x21C;
    /* The constructor clears it. Player::Controller's constructor stores the new task here
     * (0x8009ED98). */
    /* 0x224 */ Controller *field_0x224;
    /* 0x228 */ CharaColliMove *field_0x228;
    /* May be null. The Player::Executer task stores itself here when it is constructed and clears
     * it when it is destroyed. The command handlers of Player::ExternalOption and
     * Player::InternalOption pass a command of type 0x1C to its fn_800A78FC. */
    /* 0x22C */ Executer *field_0x22C;
    /* The constructor clears it; Player::PlayerMotion's destructor clears it too. */
    /* 0x230 */ PlayerMotion *field_0x230;
    /* 0x234 */ Attack *field_0x234;
    /* Player::WeaponBase's constructor stores the new object here through its owner pointer, and
     * its destructor clears it. */
    /* 0x238 */ WeaponBase *field_0x238;
    /* 0x23C */ Effect *field_0x23C;
    /* 0x240 */ SoundBase *field_0x240;
    /* The constructor clears it (0x8007A108). The destructor, when it is not null, calls its
     * destructor (0x800A25E0) with flag 1, freeing it, and clears it (0x80079BA4-0x80079BBC). */
    /* 0x244 */ UnkObject_80079BA4 *field_0x244;
    /* The constructor clears it; a virtual function of Player::PlayerShadow (0x800AD3F8, at
     * 0x800ADB64) and the 13 other callers of fn_80095BD4 store a new object here. fn_80078B54,
     * when it is not null, calls its destructor (fn_80095B18) with flag 1, freeing it, and clears
     * it (0x80078BA8-0x80078BC0). */
    /* 0x248 */ UnkObject_80095BD4 *field_0x248;
    /* 0x24C */ PlayerTargetBase *field_0x24C;
    /* Owned: fn_80079AB0 allocates this ring, and PlayerBase's destructor frees it. */
    /* 0x250 */ UnkPlayerHistory_800A83D0 *field_0x250;
    /* 0x254 */ UnkPlayerOptions_800AAF64 *field_0x254;
    /* 0x258 */ boost::weak_ptr<Vehicle::TVehicleBase> field_0x258;
    /* The weak pointer that fn_80079720 locks; Player::Shadow::ShadowExecuter's command handler
     * passes it to the commands' fn_801D9CFC. */
    /* 0x260 */ boost::weak_ptr<PlayerBase> field_0x260;
    /* A watch task: the NPC files store the one that fn_80075E30 creates (USA (GUPE8P)
     * 0x8020F460) and a virtual function of Player::PlayerShadow the one that fn_800B8360 creates.
     * The wait task (fn_800B8310) and, in the NPC files, the controller are created under it.
     * fn_80078B54 marks it finished and clears the pointer. */
    /* 0x268 */ Task *field_0x268;
    /* The NPC files store a plain task here, named after the character, and create the executer,
     * motion, collision, attack, effect and sound tasks under it (USA 0x8020F490-0x8020F604).
     * fn_80078B54 marks it finished and clears the pointer. */
    /* 0x26C */ Task *field_0x26C;
    /* 0x270 */ UnkObject_800938C8 field_0x270;
    /* Game/PlayerEffect.cpp's camera demo lowers its camera matrix by it. */
    /* 0x274 */ float field_0x274;
    /* 0x278 */ UnkPlayerRecord_800A2FC8 *field_0x278;
    /* 0x27C */ float field_0x27C;
    /* 0x280 */ int field_0x280[2];
    /* 0x288 */ float field_0x288[2];
};
CHECK_SIZEOF(PlayerBase, 0x290);
CHECK_OFFSETOF(PlayerBase, field_0xC4, 0xC4);
CHECK_OFFSETOF(PlayerBase, field_0xF4, 0xF4);
CHECK_OFFSETOF(PlayerBase, field_0x198, 0x198);
CHECK_OFFSETOF(PlayerBase, field_0x68, 0x68);
CHECK_OFFSETOF(PlayerBase, field_0x74, 0x74);
CHECK_OFFSETOF(PlayerBase, field_0x8C, 0x8C);
CHECK_OFFSETOF(PlayerBase, field_0x94, 0x94);
CHECK_OFFSETOF(PlayerBase, field_0x98, 0x98);
CHECK_OFFSETOF(PlayerBase, field_0x9C, 0x9C);
CHECK_OFFSETOF(PlayerBase, field_0xA0, 0xA0);
CHECK_OFFSETOF(PlayerBase, field_0xA4, 0xA4);
CHECK_OFFSETOF(PlayerBase, field_0xA8, 0xA8);
CHECK_OFFSETOF(PlayerBase, field_0xB4, 0xB4);
CHECK_OFFSETOF(PlayerBase, field_0xB8, 0xB8);
CHECK_OFFSETOF(PlayerBase, field_0xD0, 0xD0);
CHECK_OFFSETOF(PlayerBase, field_0xDC, 0xDC);
CHECK_OFFSETOF(PlayerBase, field_0xF4, 0xF4);
CHECK_OFFSETOF(PlayerBase, field_0x100, 0x100);
CHECK_OFFSETOF(PlayerBase, field_0x10C, 0x10C);
CHECK_OFFSETOF(PlayerBase, field_0x11C, 0x11C);
CHECK_OFFSETOF(PlayerBase, field_0x14C, 0x14C);
CHECK_OFFSETOF(PlayerBase, field_0x1C8, 0x1C8);
CHECK_OFFSETOF(PlayerBase, field_0x1E4, 0x1E4);
CHECK_OFFSETOF(PlayerBase, field_0x214, 0x214);
CHECK_OFFSETOF(PlayerBase, field_0x218, 0x218);
CHECK_OFFSETOF(PlayerBase, field_0x21C, 0x21C);
CHECK_OFFSETOF(PlayerBase, field_0x224, 0x224);
CHECK_OFFSETOF(PlayerBase, field_0x22C, 0x22C);
CHECK_OFFSETOF(PlayerBase, field_0x230, 0x230);
CHECK_OFFSETOF(PlayerBase, field_0x234, 0x234);
CHECK_OFFSETOF(PlayerBase, field_0x238, 0x238);
CHECK_OFFSETOF(PlayerBase, field_0x23C, 0x23C);
CHECK_OFFSETOF(PlayerBase, field_0x240, 0x240);
CHECK_OFFSETOF(PlayerBase, field_0x244, 0x244);
CHECK_OFFSETOF(PlayerBase, field_0x248, 0x248);
CHECK_OFFSETOF(PlayerBase, field_0x24C, 0x24C);
CHECK_OFFSETOF(PlayerBase, field_0x250, 0x250);
CHECK_OFFSETOF(PlayerBase, field_0x254, 0x254);
CHECK_OFFSETOF(PlayerBase, field_0x260, 0x260);
CHECK_OFFSETOF(PlayerBase, field_0x268, 0x268);
CHECK_OFFSETOF(PlayerBase, field_0x26C, 0x26C);
CHECK_OFFSETOF(PlayerBase, field_0x274, 0x274);
CHECK_OFFSETOF(PlayerBase, field_0x278, 0x278);

} // namespace Player

/* One record of the player's 120-entry history (placeholder name; signatures inferred). Several
 * vectors are copied from PlayerBase; field_0x3C is the derived result of fn_800796DC. */
struct UnkPlayerRecord_80078CEC {
    UnkPlayerRecord_80078CEC();
    ~UnkPlayerRecord_80078CEC();
    void fn_800A849C(Player::PlayerBase *player);

    /* 0x00 */ Fn8040Vector3 field_0x0;
    /* 0x0C */ Fn8040Vector3 field_0xC;
    /* 0x18 */ Fn8040Vector3 field_0x18;
    /* 0x24 */ Fn8040Vector3 field_0x24;
    /* 0x30 */ Fn8040Vector3 field_0x30;
    /* 0x3C */ Fn8040Vector3 field_0x3C;
    /* 0x48 */ UnkRotation3 field_0x48;
    /* 0x54 */ const char *field_0x54;
    /* 0x58 */ UnkPlayerFlags_8007A4D4 field_0x58;
    /* 0x64 */ UnkBitFlags_80014E04 field_0x64;
    /* 0x68 */ u32 field_0x68;
    /* 0x6C */ float field_0x6C;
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
    UnkPlayerRecord_80078CEC *fn_800A82C8(int index);

    /* 0x00 */ Player::PlayerBase *field_0x0;
    /* 0x04 */ UnkPlayerRecord_80078CEC *field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ int field_0x14;
    /* 0x18 */ int field_0x18;
    /* 0x1C */ int field_0x1C;

  private:
    /* Reconstruction safeguards: the native copy contract of this array owner is unknown. */
    UnkPlayerHistory_800A83D0(const UnkPlayerHistory_800A83D0 &);
    UnkPlayerHistory_800A83D0 &operator=(const UnkPlayerHistory_800A83D0 &);
};
CHECK_SIZEOF(UnkPlayerHistory_800A83D0, 0x20);

/* Returns the record index places before the newest one in the ring that the pointer at 0x250 of
 * player refers to (behaviour inferred). fn_800A82C8 subtracts index from the ring's newest index
 * and adds 120 (0x78) once if the result is negative, so only indices 0 to 119 are supported; the
 * ELEC_BAR gadget passes 0 and 1. player and player->field_0x250 (created by fn_80079AB0, not the
 * constructor) must be non-null (unchecked). */
extern "C" UnkPlayerRecord_80078CEC *fn_80078CEC(Player::PlayerBase *player, int index);

/* Signatures inferred from the original callers and bodies. fn_80074200 returns the
 * executer's current behaviour (Player::Executer::m_behavior, at 0x30). */
extern "C" boost::shared_ptr<Player::Behavior::Behavior> fn_80074200(Player::Executer *executer);
/* Cleans up objects at 0x248, 0x24C and 0x254 and tasks at 0x268 and 0x26C. Calls
 * UnkCharCommandCallback_801DA7C0::Clear on the address 0x4 bytes into the command unit that
 * field_0x21C holds (0x80078C0C-14). Behaviour inferred. player and player->field_0x21C must be
 * non-null (unchecked). */
extern "C" void fn_80078B54(Player::PlayerBase *player);
/* When bit 0x14 or 0x15 is set, passes fn_80079484's command, or null on allocation failure,
 * to the player's fn_801DC980 virtual function (behaviour inferred). */
extern "C" void fn_80079404(Player::PlayerBase *player);
/* Resets bits 0x23 and 0x22 of the bit set at 0xA8 (behaviour inferred). */
extern "C" void fn_800794C8(Player::PlayerBase *player);

/* Player functions that Player::Behavior::Super calls. Their names, the void returns and the
 * const qualifiers are not known (inferred); the behaviour comes from their bodies. */
extern "C" {
/* Returns offset transformed by the rotation of the matrix at 0x1E4 of player, turned by the
 * angles in CharInfo::m_rotation. The const reference is inferred from the unconditional
 * use by fn_8040B67C and the temporary offsets in SearchTargets. */
Fn8040Vector3 fn_80079628(Player::PlayerBase *player, const Fn8040Vector3 &offset);
/* Returns fn_80079628's result for the constant vector built from the floats at 0x805F24B0 and
 * 0x805F24B4 in USA (GUPE8P). */
Fn8040Vector3 fn_80079698(Player::PlayerBase *player);
/* Returns (0, 0, -1) transformed by the rotation of the matrix at 0x1E4 of player, turned by the
 * angles in CharInfo::m_rotation (fn_80079628). */
Fn8040Vector3 fn_800796DC(Player::PlayerBase *player);
/* Moves the player by its velocity (a frame update of the vectors at 0xE8 and 0x17C and the object
 * at 0x278; behaviour not described further). */
void fn_80079860(Player::PlayerBase *player);
/* Returns the resource key for the player's character (through fn_8027A994, fn_80078C88 and
 * fn_8027AB1C; behaviour inferred). */
int fn_80078C4C(Player::PlayerBase *player);
/* Calls fn_800936F4 with the shared pointer that boost::weak_ptr<Player::PlayerBase>::lock
 * (0x8006D754 in USA (GUPE8P)) makes from the weak pointer at 0x260 of player and with the float
 * that CharInfo's pointer at 0x60 refers to. */
void fn_80079720(Player::PlayerBase *player);
/* Returns fn_8000A3BC's vector for the points record at 0x9C of manager's entry at index (USA
 * (GUPE8P) 0x80093F74; manager and entry must be non-null, unchecked). */
Fn8040Vector3 fn_80093F74(UnkManager_80009548 *manager, int index);
/* Returns fn_800796DC's vector when the word at 0x54 of the player is -1. Otherwise it takes a
 * vector from fn_80093F74 for that word, normalises it (fn_8040CE74), crosses the vector at 0x1C8
 * with it, crosses that result with the vector at 0x1C8 again and returns the normalised result
 * (fn_8040CEE8). */
Fn8040Vector3 fn_80093FC0(const boost::shared_ptr<Player::PlayerBase> &player);
/* Stores in the player's float at 0x10 (the y component of CharInfo::m_rotation) what
 * fn_8040F314 returns for it, for an angle that it derives from direction through the matrix at
 * 0x1E4 (fn_8040BEF8, fn_8040B67C, fn_8003B9E8) and for rate, which it first replaces with the
 * float at 0x805F29B0 (USA, GUPE8P) when rate is greater. */
void fn_80093BA0(const boost::shared_ptr<Player::PlayerBase> &player,
                 const Fn8040Vector3 &direction, float rate);
/* When bit 0x1B of the bit set at 0xA8 is set, calls fn_80093BA0 with a copy of the vector at
 * 0xB8 and rate; otherwise takes the part of the vector at 0x18 that is perpendicular to the
 * vector at 0x1C8 (fn_8040F990) and calls fn_80093BA0 with it and rate unless its squared length
 * is less than the square of the float at 0x805E4598 (10.0f). */
void fn_80093AF8(const boost::shared_ptr<Player::PlayerBase> &player, float rate);
/* Computes a target rotation from the player and two direction vectors (signature inferred from
 * Player::Behavior::Launch::Update). player must be non-null (unchecked). */
UnkRotation3 fn_80093D34(const boost::shared_ptr<Player::PlayerBase> &player,
                         const Fn8040Vector3 &arg1, const Fn8040Vector3 &arg2);
/* Returns 0 to 3 for the direction relative to the player; Player::Shadow::ShadowMotion picks a
 * motion by the result (behaviour inferred from that use). */
int fn_80093C60(const boost::shared_ptr<Player::PlayerBase> &player,
                const Fn8040Vector3 *direction);
/* Starts by resetting bits 0 and 4 of the flags at 0xA4 of the player; the rest of its 0x714
 * bytes is not described here. */
void fn_8009728C(const boost::shared_ptr<Player::PlayerBase> &player,
                 const UnkContainer_80097D98 *ignored);
/* Overhead clearance check for player with vertical offset/height arg1 (signature and bool return
 * inferred from Player::Behavior::Sliding::fn_8008D888). player must be non-null (unchecked). */
bool fn_80096D3C(const boost::shared_ptr<Player::PlayerBase> &player, float arg1);
#ifndef VERSION_GUPE8P
/* Japan (GUPJ8P) / PAL (GUPP8P) only: overhead clearance check along player->field_0xE8 instead
 * of fn_80079698(player.get()). player must be non-null (unchecked). */
bool fn_80096FF0(const boost::shared_ptr<Player::PlayerBase> &player, float arg1);
#endif
/* Edge probe for player (signature, bool return, and behaviour inferred from
 * Player::Behavior::Ground::Update): returns true when the player stands at an edge it should
 * teeter on (entering Ottotto, id 4) and writes the snap position to outPos. outPos and player
 * must be non-null (unchecked). */
bool fn_80096E20(Fn8040Vector3 *outPos, const boost::shared_ptr<Player::PlayerBase> &player);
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
/* Returns the object that the owner at 0x218 of player holds. */
UnkObject_80079F8C *fn_8006F8D0(Player::PlayerBase *player);
/* Adds 1 to (add true) or subtracts 1 from the word index of the counters at 0x280 of player.
 * player must be non-null and index must be 0 or 1 (unchecked). */
void fn_80078F2C(Player::PlayerBase *player, int index, bool add);
/* Add 1 to (add true) or subtract 1 from the counter at 0x84 (fn_80079334) or 0x80 (fn_8007939C)
 * of player, then set bit 0x3F (fn_80079334) or 0x17 (fn_8007939C) of the bit set at 0xA8 while
 * the counter is positive and reset it otherwise. */
void fn_80079334(Player::PlayerBase *player, bool add);
void fn_8007939C(Player::PlayerBase *player, bool add);
/* Returns vector rotated about the y axis (fn_8040D0AC) by an angle that it computes from a
 * direction transformed by the inverse (fn_8040BEF8) of the player's matrix at 0x1E4 when bit 0 of
 * the flags at 0xA0 is set, or of the one at 0x11C otherwise (how the direction is chosen is not
 * described here). */
Fn8040Vector3 fn_80093DD0(const boost::shared_ptr<Player::PlayerBase> &player,
                          const Fn8040Vector3 &vector);
}

/* Player functions that the state of the Player::Controller task calls (behaviour from their
 * bodies; names unknown, the void results inferred). */
extern "C" {
/* fn_8007922C increments the words at 0x88 and 0x90 and sets bits 0x2A and 0x2E of the bit set at
 * 0xA8; fn_800791BC decrements both words and clears bit 0x2A or 0x2E when its word reaches 0;
 * fn_80079074 does that for the word at 0x90 and bit 0x2E alone. */
void fn_8007922C(Player::PlayerBase *player);
void fn_80079074(Player::PlayerBase *player);
void fn_800791BC(Player::PlayerBase *player);
/* False when bit 2 of the bit set at 0xA8 is set; otherwise whether the dot product of the
 * vectors at 0x18 and 0xE8 (fn_8040CF90) is not greater than or equal to 0.0f (behaviour from
 * its body). */
bool fn_800B7B58(const boost::shared_ptr<Player::PlayerBase> &player);
/* When player->fn_80073604() locks a live PickupCharInfo, sends it a
 * ThrowCommand(player->field_0x260, player->field_0xE8) via fn_801DC980, clears the held pickup
 * via player->fn_800735FC(), and plays sound 0x17 on player->field_0x240 (defined in
 * Game/fn_800B75DC.cpp). player and (when holding a pickup) player->field_0x240 must be non-null
 * (unchecked). */
void fn_800B7BCC(const boost::shared_ptr<Player::PlayerBase> &player);
/* Returns a float derived from the record at player->field_0x278: when its byte at 0x24 is set,
 * fn_8000A980 of the dot product of player->field_0x18 and the record's vector at 0xC divided by
 * the float at 0x805EE504, otherwise the constant at 0x805F29A4; either way multiplied by the float
 * at 0x805EE500 (USA (GUPE8P) addresses; behaviour from its body, meaning unknown). player and
 * player->field_0x278 must be non-null (unchecked). */
float fn_8009325C(const boost::shared_ptr<Player::PlayerBase> &player);
/* Searches around player for a hold point (Player::Behavior::Fall then requests behaviour 0xC
 * with the results); returns whether one was found and then fills out0, out1 and target (meaning
 * of the outputs inferred only from that use). offsets->x is added to player->field_0x274 to scale
 * fn_800796DC's vector, and offsets->y scales the vector at 0xE8. player must be non-null
 * (unchecked). */
bool fn_80097EB0(Fn8040Vector3 *out0, Fn8040Vector3 *out1, boost::weak_ptr<CharInfo> *target,
                 const boost::shared_ptr<Player::PlayerBase> &player, const Fn8040Vector2 *offsets);
/* Returns at once when player->field_0x54 is negative. When bit 0x20 of the bit set at 0xA8 is set,
 * passes player->field_0x23C to fn_800A28EC instead (which dereferences it and its implementation
 * unchecked); when bit 0x24 or bit 1 of field_0x214 is set, or fn_80178B5C finds no entry, does
 * nothing. Otherwise caps count at fn_8016F280(&entry->field_0x28), creates a ScatteringRing of
 * count rings at the player's position when count > 0, and passes -count to fn_80178B20 (defined in
 * Game/fn_800B75DC.cpp). player must be non-null (unchecked). */
void fn_800B7D48(const boost::shared_ptr<Player::PlayerBase> &player, s32 count);
}

/* Player functions that Player::Executer and Player::Shadow::ShadowExecuter call (names, the void
 * returns and the parameter types are inferred; the behaviour comes from their bodies). */
extern "C" {
/* Pass the history ring at 0x250 of player to its fn_800A82E8 (fn_80078D10) and fn_800A82EC
 * (fn_80078D34). player and player->field_0x250 (created by fn_80079AB0, not the constructor) must
 * be non-null (unchecked). */
void fn_80078D10(Player::PlayerBase *player);
void fn_80078D34(Player::PlayerBase *player);
/* Returns fn_800940D0(player->field_0x228) when player->field_0x228 is non-null, otherwise a copy
 * of the zero vector at lbl_805E07A0. player must be non-null (unchecked). */
Fn8040Vector3 fn_80078D58(const Player::PlayerBase *player);
/* Queries, clears, or sets the collision-move record on player->field_0x228 when non-null
 * (fn_800940F8, fn_80094104, fn_8009414C; behaviour from their bodies, USA (GUPE8P)
 * 0x80078DA0-0x80078E00). fn_80078DA0 returns null when field_0x228 is null. player must be
 * non-null (unchecked). */
Vehicle::UnkCharaColliMoveRecord_803334A4 *fn_80078DA0(const Player::PlayerBase *player);
void fn_80078DD4(Player::PlayerBase *player);
void fn_80078E00(Player::PlayerBase *player,
                 const Vehicle::UnkCharaColliMoveRecord_803334A4 &record);
/* Clears the collision-move callback on player->field_0x228 when non-null (USA (GUPE8P)
 * 0x80078E2C). player must be non-null (unchecked). */
void fn_80078E2C(Player::PlayerBase *player);
/* When player has a motion task (0x230), stores two floats in the record that the task's
 * fn_800AA584 returns: for each of the counters at 0x280 and 0x284, 1.0f while it is positive and
 * otherwise the float at 0x288 or 0x28C. */
void fn_80078E84(Player::PlayerBase *player);
/* Stores value in the float at 0x288 + 4 * index of player. player must be non-null and index must
 * be 0 or 1 (unchecked). */
void fn_80078F1C(Player::PlayerBase *player, int index, float value);
/* Raises player->field_0x27C to duration when duration >= player->field_0x27C, and sets bit 0x18
 * of player->field_0xA8 when player->field_0x27C > 0.0f. player must be non-null (unchecked). */
void fn_80079028(Player::PlayerBase *player, float duration);
/* While the float at 0x27C of player is positive, sets bit 0x18 of the bit set at 0xA8 and
 * subtracts dt from the float; once it is no longer positive, sets it to 0.0f and clears that
 * bit. */
void fn_80078F64(Player::PlayerBase *player, float dt);
/* Raises player->field_0x8C to duration when player->field_0x8C < duration, and if bit 0x2B of
 * player->field_0xA8 is clear sets it and updates player state (USA (GUPE8P) 0x800792D4; player
 * must be non-null, unchecked). */
void fn_800792D4(Player::PlayerBase *player, float duration);
/* Sets the player's vector at 0xF4 to the vector at 0x1C8 when fn_8009330C returns true for the
 * player and to the vector at 0xE8 otherwise. */
void fn_800932B4(const boost::shared_ptr<Player::PlayerBase> &player);
/* Returns false when bit 0x1B of player->field_0xA8 is set; otherwise returns whether the dot
 * product of player->field_0xE8 and player->field_0x1C8 exceeds std::cos of the slope threshold
 * angle. player must be non-null (unchecked). */
bool fn_8009330C(const boost::shared_ptr<Player::PlayerBase> &player);
/* Updates player orientation/basis from vec (behaviour and signature inferred from
 * Player::Behavior::ExternalControl::Update). player and vec must be non-null (unchecked). */
void fn_8009339C(const boost::shared_ptr<Player::PlayerBase> &player, const Fn8040Vector3 *vec);
/* Returns the quaternion of the rotation that turns the vector (0, 1, 0) onto the direction of
 * vector (about the x axis when the two are parallel). */
Fn8040Vector4 fn_800934FC(const Fn8040Vector3 &vector);
/* Behaviour not established (USA (GUPE8P) 0x800930AC): it splits the vector from arg1 to arg0
 * along the direction of arg2 (fn_8040F990) and builds its result from the parts, arg2's length
 * and t. Vehicle::AirSaucer passes its position twice, a direction scaled by -100 and its timer
 * divided by 0.5 (0x801B0298). The by-value result and the const references are inferred:
 * AirSaucer passes a temporary as arg2 and assigns the result. */
Fn8040Vector3 fn_800930AC(const Fn8040Vector3 &arg0, const Fn8040Vector3 &arg1,
                          const Fn8040Vector3 &arg2, float t);
/* Tests the segment from position to position + direction against the world with fn_800979E8
 * (mask 0x1A93, ignored as its container), which stores the hit's point, normal, attribute and
 * kind in field_0x0, field_0xC, field_0x18 and field_0x1C of record. Then field_0x24 is set and
 * field_0x20 is the distance when it returns a positive distance; otherwise field_0x24 is cleared
 * and field_0x20 is set to the float at USA (GUPE8P) 0x805F29B8 (0x800935B4; behaviour from its
 * body). The const references are inferred: Vehicle::AirSaucer passes a temporary direction. */
void fn_800935B4(UnkPlayerRecord_800A2FC8 *record, const Fn8040Vector3 &position,
                 const Fn8040Vector3 &direction, UnkContainer_80097D98 *ignored);
/* Advances position and velocity by acceleration over dt with the damping factor damping, with a
 * separate formula when damping is 0 or less (USA (GUPE8P) 0x800938CC; behaviour inferred from its
 * body, which calls pow in the damped case). Vehicle::AirSaucer passes its own position and the
 * parts of its velocity and of its acceleration that are perpendicular to its up vector
 * (0x801B0C60). */
void fn_800938CC(Fn8040Vector3 *position, Fn8040Vector3 *velocity,
                 const Fn8040Vector3 *acceleration, float damping, float dt);
/* Moves position by velocity and acceleration over dt, along up and across it separately unless
 * flags 2, 7, 9 or 0x1D select a single step (behaviour from its body in Game/fn_800930AC.cpp).
 * up is a reference (inferred): EggShadowAndroid's fn_8029C648 passes a temporary vector. */
void fn_80093728(Fn8040Vector3 *position, Fn8040Vector3 *velocity,
                 const Fn8040Vector3 *acceleration, const Fn8040Vector3 &up,
                 const UnkBitFlagArray<3> *flags, float dt);
/* Updates player movement integration from player's vectors and flags (USA (GUPE8P) 0x800936F4). */
void fn_800936F4(const boost::shared_ptr<Player::PlayerBase> &player, float dt);
/* Empty hook called from PlayerBase::~PlayerBase (USA (GUPE8P) 0x80094070). */
void fn_80094070(void);
/* Remaining PlayerBase helpers defined in Game/PlayerBase.cpp (USA (GUPE8P)
 * 0x80078FEC..0x80079508). */
void fn_80078FEC(Player::PlayerBase *player);
void fn_800790B4(Player::PlayerBase *player);
void fn_800790EC(Player::PlayerBase *player);
void fn_8007914C(Player::PlayerBase *player, float duration);
void fn_80079284(Player::PlayerBase *player);
Fn8040Vector3 fn_80079508(Player::PlayerBase *player, const Fn8040Vector3 &target);
}

#endif
