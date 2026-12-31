#ifndef GAME_GADGET_RUINS_FLEETHOLDER_H
#define GAME_GADGET_RUINS_FLEETHOLDER_H

#include "Game/Gadget/Gadget.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class EggFleet;

/* Owner parameter block; member names inferred from its original descriptor labels. */
struct FleetHolderParams {
    /* Names from the label "0:BATTLE 1:MOTHER". */
    enum Kind { KIND_BATTLE, KIND_MOTHER };

    /* 0x00 */ u32 kind; /* one of Kind */
    /* 0x04 */ float rangeR;
    /* 0x08 */ float rangeHeight;
    /* 0x0C */ float moveLength;
    /* 0x10 */ float moveSpeed;
    /* 0x14 */ float fireTiming;
};
CHECK_SIZEOF(FleetHolderParams, 0x18);

/* Class name from RTTI; member and operation names are inferred. */
class FleetHolder : public Gadget {
  public:
    FleetHolder(Task *parent, SetAdapter *owner);
    virtual ~FleetHolder();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    void CreateFleet(SetAdapter *owner);
    /* Copies the owner's parameters and turns the lengths into game units. */
    void ReadOwner(SetAdapter *owner);
    static void Create(SetAdapter *owner);
    /* Requests EGGFLEET.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<EggFleet> m_fleet;
    /* 0x38 */ FleetHolderParams m_params;
};
CHECK_SIZEOF(FleetHolder, 0x50);

#endif
