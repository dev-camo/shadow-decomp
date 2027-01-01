#ifndef GAME_GADGET_COMMON_ENERGYCORE_H
#define GAME_GADGET_COMMON_ENERGYCORE_H

#include "Game/Gadget/Gadget.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace EnergyCore {

/* The gauge that an energy core fills: the "type" parameter, named after the labels "Hero" and
 * "Dark" that the containers show for an energy core's value. An enumeration in the original too:
 * in the PS2 release (SLUS-21261, 0x342FF0) EnergyCoreTask::Create masks its argument to a single
 * byte before it passes it on as an int. The type's name is inferred. */
enum Type { TYPE_HERO = 0, TYPE_DARK = 1, TYPE_COUNT = 2 };

class EnergyCore;

/* EnergyCore::EnergyCoreTask (class name from RTTI): an energy core that SpawnContainerContents
 * creates at run time as the contents of a container. It ends itself once its core has been
 * touched, or once no camera is closer to m_position than the constructor's range
 * (GadgetUtility::IsFarFromCameras with m_rangeSquared; behaviour inferred). Member and method
 * names are inferred. */
class EnergyCoreTask : public Task {
  public:
    EnergyCoreTask(int type, Task *parent, Vector3 *position, Angle3 *rotation, float range);
    virtual ~EnergyCoreTask();
    virtual void Update(float dt);

    /* Creates the task under the Gadget root (name inferred). */
    static void Create(Type type, Vector3 *position, Angle3 *rotation, float range);

    static const char *s_name;

    /* 0x28 */ boost::scoped_ptr<EnergyCore> m_core;
    /* 0x2C */ Vector3 m_position;
    /* 0x38 */ Angle3 m_rotation;
    /* 0x44 */ float m_rangeSquared; /* the square of the constructor's range */
};
CHECK_SIZEOF_GC(EnergyCoreTask, 0x48);
CHECK_SIZEOF_PS2(EnergyCoreTask, 0x50);

/* EnergyCore::SetEnergyCoreTask (class name from RTTI; the gadget's descriptor is "ENERGY_CORE"):
 * the placed energy core. It reads its position, rotation and parameter from its owner and, once
 * its core has been touched, plays COMMON_EFFECT_ECORE_HERO_GET or COMMON_EFFECT_ECORE_DARK_GET (by
 * type) at its position and finishes (behaviour inferred). Member and method names are inferred. */
class SetEnergyCoreTask : public Gadget {
  public:
    SetEnergyCoreTask(Task *parent, SetAdapter *owner);
    virtual ~SetEnergyCoreTask();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and parameter, when there is an owner (name
     * inferred). */
    void CopyFromOwner(SetAdapter *owner) {
        if (owner) {
            owner->GetPosition(&m_position);
            owner->GetRotation(&m_rotation);
            owner->GetParams(&m_type, sizeof(m_type));
        }
    }
    /* Passes the position and rotation to the core (name inferred). */
    void UpdateTransform();

    static const char *s_name;

    /* 0x30 */ boost::scoped_ptr<EnergyCore> m_core;
    /* 0x34 */ Vector3 m_position;
    /* 0x40 */ Angle3 m_rotation;
    /* 0x4C */ s32 m_type; /* Type: the parameter "type" */
};
CHECK_SIZEOF_GC(SetEnergyCoreTask, 0x50);
CHECK_SIZEOF_PS2(SetEnergyCoreTask, 0x60);

} // namespace EnergyCore

#endif
