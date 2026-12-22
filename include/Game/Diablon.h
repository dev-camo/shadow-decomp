#ifndef GAME_DIABLON_H
#define GAME_DIABLON_H

#include "Game/CharInfo.h"
#include "Game/fn_80027D5C.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommandUnit;
class Task;

namespace Boss {
namespace Diablon {

class Controller;
class Effect;
class Executer;
namespace Parts {
class PartsBase;
}

/* Fixed-size bitset template (placeholder name; original class name unknown). Its weak
 * instantiations for N=32 are kept in DiablonBehaviorEvent.cpp (Set at 0x802D4ED4, Clear at
 * 0x802D4EF4) and DiablonBehaviorIdle.cpp (Test at 0x802D58FC). Method and member names are
 * inferred. Precondition: bit < N (indexed without a bounds check). */
template <u32 N> struct UnkBitset_802D4ED4 {
    /* Clears every bit (Diablon.cpp keeps the weak copy for N=32, 0x802D9DCC). */
    UnkBitset_802D4ED4();
    void Set(u32 bit);
    void Clear(u32 bit);
    bool Test(u32 bit) const;

    /* 0x0 */ u32 m_words[(N + 31) / 32];
};

template <u32 N> UnkBitset_802D4ED4<N>::UnkBitset_802D4ED4() {
    for (u32 i = 0; i < (N + 31) / 32; i++) {
        m_words[i] = 0;
    }
}

template <u32 N> void UnkBitset_802D4ED4<N>::Set(u32 bit) {
    m_words[bit >> 5] |= (1u << (bit & 31));
}

template <u32 N> void UnkBitset_802D4ED4<N>::Clear(u32 bit) {
    m_words[bit >> 5] &= ~(1u << (bit & 31));
}

template <u32 N> bool UnkBitset_802D4ED4<N>::Test(u32 bit) const {
    return (m_words[bit >> 5] & (1u << (bit & 31))) != 0;
}

/* One of the three parameter tables at USA (GUPE8P) 0x80558710, 0x805587F4 and 0x805588D8
 * (placeholder name). The code at 0x802D8F54 passes one of them to the Diablon factory (0x802D9B18)
 * for Diablon::m_params: the first when the word at 0xA8 of lbl_8057D6A0 is 0x263, the second when
 * it is 0x265 and the third for any other value. The tables are 0xE4 bytes apart. Behavior::Move
 * and Desire::Move read the floats at 0x20 through 0x40; Desire::Beam reads 0x44, 0x48, and 0x5C
 * through 0x68; Parts::Beam reads 0x4C through 0x58; Desire::Bomb reads 0x6C, 0x78, and 0x7C;
 * Parts::Bomb grows its radius towards 0x70 over the time at 0x74; Desire::Wipe reads 0x80
 * through 0x8C (roles inferred). */
struct UnkDiablonParams_80558710 {
    /* The upper bound of Diablon::field_0xCC: CreateTasks starts the counter at it, fn_802D96B0
     * clamps the counter to it and fn_802D96FC divides by it (role inferred). */
    /* 0x00 */ s32 field_0x00;
    /* Parts::Charge's time per charge level in seconds (role inferred). */
    /* 0x04 */ float field_0x04;
    /* Parts::Barrier activation delay in seconds (role inferred). */
    /* 0x08 */ float field_0x08;
    /* Idle initial timer (0x0C), remaining-timer lower bound applied via fn_80070494 when bit 5
     * triggers (returns field_0x10 when m_timer < field_0x10; keeps m_timer on unordered inputs)
     * (0x10), facing-cone half-angle in degrees (0x14), yaw angular acceleration in deg/s^2
     * (0x18), and max yaw angular speed in deg/s (0x1C) (roles inferred). */
    /* 0x0C */ float field_0x0C;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ float field_0x1C;
    /* Move desire fill time (0x20; must be nonzero on the in-cone, out-of-range path),
     * acceleration (0x24), damping (0x28), approach stop threshold (0x2C), direction threshold
     * used by Behavior::Move::Enter (0x30), retreat stop threshold used by Behavior::Move::Update
     * (0x34), forward-cone half-angle in degrees (0x38), and min/max target distances (0x3C, 0x40)
     * (roles inferred). */
    /* 0x20 */ float field_0x20;
    /* 0x24 */ float field_0x24;
    /* 0x28 */ float field_0x28;
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ float field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* 0x3C */ float field_0x3C;
    /* 0x40 */ float field_0x40;
    /* Beam desire fill times when Diablon::field_0x88 bit 0 is set (0x44) or clear (0x48); both
     * must be nonzero on Desire::Beam::Update's in-cone, in-range path (roles inferred). */
    /* 0x44 */ float field_0x44;
    /* 0x48 */ float field_0x48;
    /* Beam's target-sampling delay, pitch limit, sweep angle and sweep duration (inferred). */
    /* 0x4C */ float field_0x4C;
    /* 0x50 */ float field_0x50;
    /* 0x54 */ float field_0x54;
    /* 0x58 */ float field_0x58;
    /* Beam desire forward-cone half-angle in degrees (0x5C), min target distance when field_0x88
     * bit 0 is set (0x60), max target distance (0x64), and min target Y when bit 0 is clear
     * (0x68) (roles inferred). */
    /* 0x5C */ float field_0x5C;
    /* 0x60 */ float field_0x60;
    /* 0x64 */ float field_0x64;
    /* 0x68 */ float field_0x68;
    /* Bomb desire fill time (0x6C; must be nonzero on Desire::Bomb::Update's active path),
     * Parts::Bomb target radius (0x70) and growth duration (0x74), and Bomb desire min/max target
     * distances (0x78, 0x7C) (roles inferred). */
    /* 0x6C */ float field_0x6C;
    /* 0x70 */ float field_0x70;
    /* 0x74 */ float field_0x74;
    /* 0x78 */ float field_0x78;
    /* 0x7C */ float field_0x7C;
    /* Wipe desire fill time (0x80; must be nonzero on Desire::Wipe::Update's active path),
     * forward-cone half-angle in degrees (0x84), and min/max target distances (0x88, 0x8C)
     * (roles inferred). */
    /* 0x80 */ float field_0x80;
    /* 0x84 */ float field_0x84;
    /* 0x88 */ float field_0x88;
    /* 0x8C */ float field_0x8C;
    /* Message/voice ids passed to fn_801FAF00: Behavior::Event's events use 0x90 (event 0), 0x9C
     * and 0xA0 (event 1 at its end) and 0xA4 and 0xA8 (event 2 at its start). Behavior::Event
     * does not read 0x94 or 0x98, whose table values (0x10F and 0x10B) are in the same id range. Behavior::Wipe uses 0xAC, Behavior::Beam 0xB0 and Behavior::Bomb 0xB4 (roles
     * inferred). */
    /* 0x90 */ s32 field_0x90;
    /* 0x94 */ s32 field_0x94;
    /* 0x98 */ s32 field_0x98;
    /* 0x9C */ s32 field_0x9C;
    /* 0xA0 */ s32 field_0xA0;
    /* 0xA4 */ s32 field_0xA4;
    /* 0xA8 */ s32 field_0xA8;
    /* 0xAC */ s32 field_0xAC;
    /* 0xB0 */ s32 field_0xB0;
    /* 0xB4 */ s32 field_0xB4;
    /* Message ids that Parts::Charge passes to fn_801FAF00: 0xB8 on its first charging update
     * after a kind 14 action, 0xBC when the charge level reaches 5 (roles inferred). */
    /* 0xB8 */ s32 field_0xB8;
    /* 0xBC */ s32 field_0xBC;
    /* Boss Sonic's work points at the same tables (BossSonicWork::field_0x2C). Its desires read
     * 0xC0 to 0xCC and 0xD4 to 0xE0 as floats (USA (GUPE8P) 0x80338BD8, 0x80338910, 0x80338A30,
     * 0x803386D0, 0x80337E78, 0x8033A468, 0x8033A348 and 0x8033A304). */
    /* The time in which Boss Sonic's Move desire fills; 0 or less fills it in one update (role
     * inferred from that desire's Update). */
    /* 0xC0 */ float field_0xC0;
    /* The distance below which the Move desire heads for the point in front of its partner
     * (role inferred). */
    /* 0xC4 */ float field_0xC4;
    /* The Move desire's sideways offset from the partner-target midpoint (role inferred). */
    /* 0xC8 */ float field_0xC8;
    /* The Move desire's sideways offset from the point in front of its partner (role
     * inferred). */
    /* 0xCC */ float field_0xCC;
    /* When the horizontal distance to the movement goal is below this threshold,
     * fn_802949EC sets Boss Sonic's state to 1 (USA 0x80294A64-0x80294A7C). */
    /* 0xD0 */ float field_0xD0;
    /* The time in which Boss Sonic's CounterAttack desire fills while it can counter; 0 or less
     * fills it in one update (role inferred from that desire's Update). */
    /* 0xD4 */ float field_0xD4;
    /* The time in which Boss Sonic's Attack desire fills while it can attack; 0 or less fills it
     * in one update (role inferred from that desire's Update). */
    /* 0xD8 */ float field_0xD8;
    /* The greatest distance at which the Attack desire can attack (role inferred). */
    /* 0xDC */ float field_0xDC;
    /* The Attack desire's half-angle in degrees around the direction Boss Sonic faces within
     * which the target must lie (role inferred). */
    /* 0xE0 */ float field_0xE0;
};
/* The three tables are 0xE4 bytes apart; the third is followed by 4 zero bytes of padding before
 * the 8-aligned vtable at 0x805589C0. */
CHECK_SIZEOF(Boss::Diablon::UnkDiablonParams_80558710, 0xE4);

/* Boss::Diablon::Diablon (class name from RTTI, with CharInfo as its only base): the boss's
 * character info. Its factory (0x802D9B18) allocates 0xD4 bytes. */
class Diablon : public CharInfo {
  public:
    /* Constructs CharInfo with 0xAC, stores 3 in its word at 0x5C, creates the command unit and
     * clears m_controller, field_0x68, m_effect and m_params. */
    Diablon();
    /* Its vtable (0x80558C54) replaces the destructor (0x802D97EC) and fn_801DC980
     * (0x802D976C) and keeps CharInfo's other slots. */
    virtual ~Diablon();
    /* Passes command to m_commandUnit (fn_801D9C0C) when there is one, else deletes it. */
    virtual void fn_801DC980(CharCommand *command);

    /* Sets field_0xCC to m_params->field_0x00 and field_0xD0 to 0, then creates the Controller task
     * under the task that UnkTaskManager_8001C4F8::GetLayer returns for index 7, the Executer task
     * under parent and the Effect task under the Executer, stores 8 in the byte at 0xBC and has the
     * Executer build the parts (fn_802DA06C). m_self must hold a live pointer (the Executer stores
     * itself through it), m_params must be valid, and both task allocations must succeed: the
     * Executer is used through field_0x68, and a failed Effect allocation leaves m_effect null
     * while the parts that fn_802DA06C creates request effects through it (Body's StartEffects
     * calls m_effect->fn_802DC998) (name inferred). */
    void CreateTasks(Task *parent);

    /* The Boss::Diablon::Controller task that stores itself here in its constructor and clears
     * the pointer in its destructor (name inferred). */
    /* 0x64 */ Controller *m_controller;
    /* The Boss::Diablon::Executer task, which stores itself here in its constructor
     * (0x802DA1B0). Passed to fn_802D9E4C (parts action broadcast), fn_802D9E78 (behavior query),
     * and fn_802D9ED8 (behavior transition). */
    /* 0x68 */ Executer *field_0x68;
    /* The Boss::Diablon::Effect task that stores itself here in its constructor and clears the
     * pointer in its destructor (name inferred). */
    /* 0x6C */ Effect *m_effect;
    /* The constructor calls weak_ptr<CharInfo>'s constructor here. Parts::Beam locks it and
     * copies the character's position when it is nonempty (name inferred). */
    /* 0x70 */ boost::weak_ptr<CharInfo> m_target;
    /* The constructor and destructor also construct/destroy a weak CharInfo pointer here. */
    /* 0x78 */ boost::weak_ptr<CharInfo> field_0x78;
    /* The root of the parts tree: the Executer's state constructor creates a PartsBase without a
     * parent and stores it here (0x802DA56C, 0x802DA580), the Body factory takes it as its parent,
     * and the Executer passes actions and updates down from it (name inferred). */
    /* 0x80 */ Parts::PartsBase *m_partsRoot;
    /* The resource key that Behavior::Event passes to UnkResourceManager_800122D4::GetChunk with
     * the camera motion id. */
    /* 0x84 */ s32 field_0x84;
    /* 32-bit state flag bitset (Set 0x802D4ED4, Clear 0x802D4EF4, Test 0x802D58FC). */
    /* 0x88 */ UnkBitset_802D4ED4<32> field_0x88;
    /* The parameter table that the factory stores (name inferred). */
    /* 0x8C */ const UnkDiablonParams_80558710 *m_params;
    /* The factory stores the boss's own shared pointer here; CreateTasks locks it to hand the
     * boss to the tasks it creates (name inferred). */
    /* 0x90 */ boost::weak_ptr<Diablon> m_self;
    /* Constructed by the constructor (0x802D98C4). Parts::Body passes its address with
     * m_controller to fn_80336888 when it receives damage. */
    /* 0x98 */ Unk801A35ACParameters field_0x98;
    /* The command unit that the constructor creates and fn_801DC980 passes commands to (name
     * inferred). */
    /* 0xC4 */ boost::shared_ptr<CharCommandUnit> m_commandUnit;
    /* Signed counter checked <= 0 by Desire::Event::Update and divided by m_params->field_0x00 in
     * fn_802D96FC (exact semantic name not yet established). */
    /* 0xCC */ s32 field_0xCC;
    /* Signed counter checked <= 0 / < 5 by Desire::Beam::Update and >= 5 by Desire::Bomb::Update
     * (exact semantic name not yet established). */
    /* 0xD0 */ s32 field_0xD0;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the members include the parts root and pointers to the boss's tasks.
     * Declared and not defined. */
    Diablon(const Diablon &);
    Diablon &operator=(const Diablon &);
};
/* Matches the factory's 0xD4 allocation size. */
CHECK_SIZEOF(Boss::Diablon::Diablon, 0xD4);

} // namespace Diablon
} // namespace Boss

extern "C" {
/* The three helpers below that read the boss take a non-const pointer: with a const one the
 * compiler loads the fields of fn_802D96FC and fn_802D9570 in another order (measured); the
 * distance gives the same code either way and follows its siblings. */
/* Returns the horizontal (XZ) distance from diablon to its locked m_target, or 0.0f if m_target
 * is expired (behaviour from its body). */
float fn_802D94B8(Boss::Diablon::Diablon *diablon);
/* Returns the dot product of Diablon's horizontal forward vector (0, 0, -1) rotated by
 * m_rotation.y with the normalized horizontal vector to m_target, or -1.0f if m_target is expired
 * (behaviour from its body). For a live target at the boss's horizontal position (distance below
 * 1e-6), fn_8040CE74 leaves the zero vector and the result is 0. */
float fn_802D9570(Boss::Diablon::Diablon *diablon);
/* Returns (float)diablon->field_0xCC / (float)diablon->m_params->field_0x00, clamped
 * through fn_800704AC with 1.0f (behaviour from 0x802D96FC; requires non-null diablon and
 * m_params with a nonzero field_0x00). */
float fn_802D96FC(Boss::Diablon::Diablon *diablon);
/* Adds amount to diablon->field_0xCC and clamps the result to 0 through
 * diablon->m_params->field_0x00 with fn_8016F21C (behaviour from 0x802D96B0; requires non-null
 * diablon and m_params). */
void fn_802D96B0(Boss::Diablon::Diablon *diablon, s32 amount);
/* Adds amount to diablon->field_0xD0 and clamps the result to 0 through 5 with fn_8016F21C
 * (behaviour from 0x802D9664; requires non-null diablon). */
void fn_802D9664(Boss::Diablon::Diablon *diablon, s32 amount);
/* Allocates a Diablon (0xD4 bytes) and takes it into a shared pointer, stores resourceKey in its
 * word at 0x84 and params in m_params, stores the shared pointer in m_self, then calls
 * CreateTasks with parent and returns it. Only the constructor call is skipped when the
 * allocation fails; the stores that follow use the pointer without a check. */
boost::shared_ptr<Boss::Diablon::Diablon>
fn_802D9B18(Task *parent, s32 resourceKey, const Boss::Diablon::UnkDiablonParams_80558710 *params);

/* The three parameter tables that DiablonSetData chooses from by stage (0xE4, 0xE4 and 0xE8
 * bytes; only the view above is declared). */
extern Boss::Diablon::UnkDiablonParams_80558710 lbl_80558710;
extern Boss::Diablon::UnkDiablonParams_80558710 lbl_805587F4;
extern Boss::Diablon::UnkDiablonParams_80558710 lbl_805588D8;
}

#endif
