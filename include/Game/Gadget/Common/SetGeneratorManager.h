#ifndef GAME_GADGET_COMMON_SETGENERATORMANAGER_H
#define GAME_GADGET_COMMON_SETGENERATORMANAGER_H

#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SetGenerator {

/* The three values that CreateManager passes to SetGenerator::Manager's constructor (struct name
 * inferred). Both known users zero the block, then store their values one by one. The BA GUNSHIP
 * and SET GENERATOR gadgets fill it from their parameters "ComId", "num" and "delay", so the
 * member names are inferred from those. */
struct ManagerParams {
    ManagerParams() : comId(0), num(0), delay(0.0f) {}

    /* 0x0 */ s32 comId;
    /* 0x4 */ s32 num;
    /* 0x8 */ float delay;
};
CHECK_SIZEOF(ManagerParams, 0xC);

/* The 0x1C-byte implementation object that SetGenerator::Manager's constructor allocates and
 * constructs from the parameters (USA (GUPE8P) 0x8027CB14; class name inferred). */
class ManagerImpl;

/* SetGenerator::Manager (class name from RTTI): 4-byte handle owning a ManagerImpl instance.
 * Allocated and returned in a boost::shared_ptr by CreateManager. Method names and m_impl are
 * inferred from their bodies. */
class Manager {
  public:
    explicit Manager(ManagerParams &params);
    ~Manager();

    /* Returns the implementation object pointer (name inferred). */
    ManagerImpl *GetImpl() const;
    /* Returns the remaining spawn count (m_params.num) of the implementation object (requires
     * non-null m_impl). */
    s32 GetRemainingCount() const;
    /* Tests FLAG_FINISHED of the implementation object's flags (requires non-null m_impl). */
    bool IsFinished() const;
    /* Clear (Disable) or set (Enable) FLAG_ENABLED of the implementation object's flags (require
     * non-null m_impl). */
    void Disable();
    void Enable();
    /* Passes dt to ManagerImpl::Update (requires non-null m_impl). */
    void Update(float dt);

    /* 0x0 */ boost::scoped_ptr<ManagerImpl> m_impl;
};
CHECK_SIZEOF(Manager, 0x4);

/* Creates a SetGenerator::Manager from params and returns it in a shared pointer; the pointer is
 * null when allocation fails (name inferred). */
boost::shared_ptr<Manager> CreateManager(ManagerParams &params);

} // namespace SetGenerator

#endif
