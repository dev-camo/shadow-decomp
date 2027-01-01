#ifndef GAME_COMMON_THROWBOMB_H
#define GAME_COMMON_THROWBOMB_H

#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Task;

/* What SpawnThrowBomb and ThrowBomb::Launch need to start a bomb. The name and those of the members
 * are inferred from ThrowBombImpl::Launch. */
struct ThrowBombParam {
    ThrowBombParam()
        : position(g_zeroVector), velocity(g_zeroVector), fuseTime(5.0f), damage(4.0f),
          explodeOnTouch(true) {}
    ThrowBombParam(const Vector3 &position_, const Vector3 &velocity_, float fuseTime_,
                   bool explodeOnTouch_)
        : position(position_), velocity(velocity_), fuseTime(fuseTime_), damage(4.0f),
          explodeOnTouch(explodeOnTouch_) {}

    /* 0x00 */ Vector3 position;
    /* 0x0C */ Vector3 velocity;
    /* 0x18 */ float fuseTime; /* in seconds */
    /* 0x1C */ float damage;   /* of the explosion */
    /* 0x20 */ bool explodeOnTouch;
};
CHECK_SIZEOF_GC(ThrowBombParam, 0x24);

/* ThrowBomb (class name from RTTI): the interface of the 0xD4-byte ThrowBombImpl objects that
 * CreateThrowBomb and SpawnThrowBomb create (ThrowBomb.cpp). ThrowBombImpl's RTTI lists
 * ThrowBomb as its base at offset 0 and its other base at 4, so ThrowBomb holds only the vtable
 * pointer. All six slots of ThrowBomb's vtable (0x80544214) are null, so its functions are pure,
 * the destructor included. The method names are inferred from ThrowBombImpl's implementations. */
class ThrowBomb {
  public:
    /* Which model, attached effect and explosion type ThrowBombImpl uses (type and enumerator
     * names inferred; one byte in the PS2 release (SLUS-21261) at 0x4CD3B0 and 0x4CB654). */
    enum Kind {
        /* Uses RESOURCE_GUN_BEETLE parts 7 and 8 (BOMB.DFF and BOMBLIGHT.DFF) and
         * COMMON_BOMB_SMALL. */
        KIND_STANDARD = 0,
        /* Uses RESOURCE_EGG_PIERROT index 3 (HORRORFIREBALL.DFF, BUSOUBOMB.DFF or PIERROPIN.DFF),
         * the stage group's effect from EFFECT_LAUNCHER_COMMON (when present) and
         * COMMON_BOMB_SMALL. */
        KIND_EGG_PIERROT = 1,
        /* Uses no model, the stage group's effect from EFFECT_LAUNCHER_BOSS
         * (EGG_LAST_MECH_EFFECT_EGGBOMB in stages 612, 614 and 615) and COMMON_BOMB_SUPER. */
        KIND_EGG_LAST_MECH = 2
    };

    /* ThrowBombImpl's Launch calls it with a matrix that it builds with Matrix34::SetIdentity
     * and Matrix34::Translate, and the implementation reads the twelve floats of a Matrix34 from
     * its argument (pointee type inferred from both; const inferred). */
    virtual void SetMatrix(const Matrix34 *matrix) = 0;
    /* SpawnThrowBomb passes its params here, and HeavyDog0510CtrlUnit_Bomb's constructor and
     * EggPierrot pass a record built from a position and a velocity (the const pointer is
     * inferred). */
    virtual void Launch(const ThrowBombParam *params) = 0;
    /* Called by HeavyDog0510CtrlUnit_Bomb's destructor, EggPierrot, and VacuumThrowBomb::OnArrived
     * without arguments. ThrowBombImpl's implementation ends the bomb's task. */
    virtual void Finish() = 0;
    /* ThrowBombImpl's implementations store and return the float that scales the alpha of the
     * bomb's model colour (1 from its constructor). */
    virtual void SetAlpha(float alpha) = 0;
    virtual float GetAlpha() = 0;
    /* The destructor slot in ThrowBomb's vtable is null. ThrowBombImpl's destructor stores
     * that vtable directly. The pure destructor has an empty definition in ThrowBomb.cpp. */
    virtual ~ThrowBomb() = 0;

    /* The class's own name, which no function reads, so the linker dropped the pointer. The North
     * American Xbox release keeps it (0x4EB538), and nothing reads it there either. The compiler
     * creates an initializer's string where the initializer stands, so this one follows the type
     * name that CreateCollision's body creates and precedes VacuumThrowBomb's (USA (GUPE8P)
     * 0x804EDE58). ThrowBomb's type information and the two functions that name their objects
     * "ThrowBomb" share it. That the pointer is a member of this class is inferred: the other
     * unread name pointers in the Xbox release, such as BkWormBase's (0x4FD898), hold the name of
     * their class. */
    static const char *s_name;
};
CHECK_SIZEOF(ThrowBomb, 0x4);

/* Creates a ThrowBombImpl with kind and a 0x30-byte task under parent for it (0x80209CA8), as
 * SpawnThrowBomb does, and returns a weak pointer to the object (name inferred). Of the shared
 * pointers created here only the task's outlives the call, so the bomb lives as long as its task
 * or any shared pointer another owner has locked from it. Unchecked: each constructor runs only
 * when its own allocation succeeds. If the bomb's allocation fails and the task's succeeds, the
 * task's constructor stores itself through the null bomb pointer. If the task's allocation fails,
 * the local shared pointer is the only owner when the call returns, so the returned weak pointer
 * is already expired (also when both allocations fail).
 * The pointee type of the result is inferred: the code is the same for ThrowBomb and
 * ThrowBombImpl. The interface is chosen because HeavyDog0510CtrlUnit_Bomb and EggPierrot call
 * only virtual functions through it. */
boost::weak_ptr<ThrowBomb> CreateThrowBomb(Task *parent, ThrowBomb::Kind kind);

/* Creates a 0xD4-byte ThrowBombImpl with kind (constructor 0x8020CAAC), passes params to Launch,
 * and creates a 0x30-byte ThrowBombTask under parent for it (0x80209CA8) when that allocation
 * succeeds (behaviour from its body; name inferred). Of the shared pointers created here only the
 * task's outlives the call.
 * Unchecked: Launch is called through the new pointer before the task is allocated, so a failed
 * object allocation calls through null; if only the task's allocation fails, the object is
 * destroyed when the function returns. */
void SpawnThrowBomb(Task *parent, ThrowBomb::Kind kind, const ThrowBombParam *params);

#endif
