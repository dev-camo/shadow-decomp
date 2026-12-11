#ifndef GAME_DIABLONEXECUTER_H
#define GAME_DIABLONEXECUTER_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Boss {
namespace Diablon {

class Diablon;

/* The 0x40-byte object that an Executer keeps at 0x28 (placeholder name; its constructor is at
 * 0x802DA530). Defined in DiablonExecuter.cpp, the only file that reaches its members. */
struct UnkExecuterState_802DA530;

/* Boss::Diablon::Executer (class name from RTTI, with Task as its only base): the task that the
 * behaviour functions fn_802D9E4C, fn_802D9E78 and fn_802D9ED8 work through. Its factory
 * allocates 0x30 bytes. Its vtable (0x80558CD0) replaces the destructor (0x802DA0C8) and Update
 * (0x802D9EFC). */
class Executer : public Task {
  public:
    Executer(Task *parent, const boost::shared_ptr<Diablon> &diablon);
    virtual ~Executer();
    virtual void Update(float dt);

    /* Passes the parts root at the diablon's 0x80 to fn_802D6214 (with the bytes at 0x8 of the
     * object at 0x28), fn_802DA638 and fn_80322590 (behaviour from 0x802DA06C; name unknown). */
    void fn_802DA06C();

    /* The constructor (0x802DA1B0) allocates this object, constructs it with fn_802DA530 when the
     * allocation succeeds and stores the result here (0x802DA1F8). It then stores the task, through
     * this pointer, in the field_0x68 of the diablon that the object's first word points to, so
     * the allocation must succeed. The destructor deletes the object through scoped_ptr's
     * destructor (0x802DA140) and checked_delete (0x802DA18C). */
    /* 0x28 */ boost::scoped_ptr<UnkExecuterState_802DA530> field_0x28;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C];
};
CHECK_SIZEOF(Boss::Diablon::Executer, 0x30);

} // namespace Diablon
} // namespace Boss

#endif
