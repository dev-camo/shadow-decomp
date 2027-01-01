#ifndef GAME_GADGET_COMMON_VACUUMCONTAINER_H
#define GAME_GADGET_COMMON_VACUUMCONTAINER_H

#include "Game/Common/ScoreData.h"
#include "Game/Common/VacuumObject.h"
#include "Game/Math/Geometry.h"
#include "Game/Gadget/Common/ContainerSpawn.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class GadgetModelInfo;
class VacuumCommand;

namespace VacuumContainer {

/* VacuumContainer::Container (class name from RTTI, with VacuumObject as its only base): the
 * CONTAINER, HRD_CONTAINER, SECRET CONTAINER or WEAPON_CONTAINER gadget's model while a character
 * pulls it in (inferred from the names). It keeps the container's model and the three values that
 * its container passes: the CONTAINER's or HRD_CONTAINER's "model", "select" and "value"
 * parameters, 0, SELECT_SECRET and the SECRET CONTAINER's "weapon" parameter, or the
 * WEAPON_CONTAINER's "kind" parameter, SELECT_WEAPON and its "weapon" parameter. While it is pulled
 * in it turns its model from its rotation towards the one that ForwardUpToRotationZXY builds from
 * m_forward and m_up (see Update) and spins it about its x axis. Member names and the names of the
 * methods that are not virtual are inferred from the code. */
class Container : public VacuumObject {
  public:
    Container(VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model,
              int modelIndex, ::Container::Select select, int value, ScoreId scoreId);
    virtual ~Container();
    /* Passes rotation on to VacuumObject's implementation and keeps a copy in m_rotation. */
    virtual void SetRotation(const Angle3 *rotation);
    /* Advances the base object by dt, then sets the object's rotation (the virtual SetRotation) to
     * a rotation that depends on t, the result of GetProgress(): zero, replaced by m_rotation when
     * t <= 0; then the rotation that ForwardUpToRotationZXY builds from m_forward and m_up turned
     * by the matrix of GetMatrix (Matrix34::TransformDirection) when t >= 1, otherwise the
     * interpolation from m_rotation to that rotation by t (SlerpRotation, ROTATE_ORDER_ZXY). Turns
     * m_spin further by dt times g_vacuumSpinRate times the result of GetProgress(), clamped to
     * 0 to 1, and wraps it with NormalizeAnglePositive. Last it places the model
     * (UpdateModelMatrix) and, when the model is not null, advances it by dt. */
    virtual void Update(float dt);
    /* Sets FLAG_SHOT of the flags that GetFlags returns and passes GetOwner's character info, the
     * model, the parameters, g_vacuumSpinRate, s_scale, the object's position (GetPosition), the
     * angles of its rotation (ApplyRotation applied to the identity matrix, read back with
     * GetRotZXY), velocity and m_scoreId to CreateThrowVacuumContainer (behaviour inferred). */
    virtual void Shoot(const Vector3 *velocity);
    /* Returns VacuumObject's matrix (GetDefaultTargetMatrix) moved by (0, 0, 5) in the matrix's
     * own frame: Matrix34::Translate turns the offset by the matrix's rotation before adding it to
     * the translation. When both weak pointers that GetDefaultTargetMatrix reads have expired, it
     * returns without writing its result (0x80237F90); this override still copies that unwritten
     * matrix and translates it. */
    virtual Matrix34 GetTargetMatrix();

    /* When the model is not null, places it at the object's position (GetPosition), turned by
     * ApplyRotation and scaled by s_scale on all three axes (name inferred). */
    void UpdateModelMatrix();
    /* Multiplies matrix by the rotations of the object's rotation (GetRotation: about y, then x,
     * then z), then by the rotation about x by m_spin and the rotation about y by s_yaw (name
     * inferred). */
    void ApplyRotation(Matrix34 *matrix);
    /* Takes the object's position minus the translation of the matrix that GetMatrix returns,
     * turns it by the negated angles of m_rotation (about y, then x, then z) and replaces
     * m_forward with the axis along which that vector's component has the largest magnitude, as
     * a unit vector with the component's sign (+1 when the component is 0 or more, -1 otherwise);
     * m_up gets m_forward's components in the order y, z, x (name inferred). Equal magnitudes
     * select y over x and z, and x over z. */
    void ChooseAxes();

    /* 0x08 */ Vector3 m_forward;
    /* 0x14 */ Vector3 m_up;
    /* The rotation that SetRotation was last given; the constructor zeroes it. */
    /* 0x20 */ Angle3 m_rotation;
    /* 0x2C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* The CONTAINER's or HRD_CONTAINER's "model", "select" and "value" parameters (see Container.h
     * and ContainerHard.h), 0, SELECT_SECRET and the "weapon" parameter (see ContainerSecret.h), or
     * the "kind" parameter, SELECT_WEAPON and the "weapon" parameter (see ContainerWeapon.h). */
    /* 0x34 */ s32 m_modelIndex;
    /* 0x38 */ ::Container::Select m_select;
    /* 0x3C */ s32 m_value;
    /* The angle about the x axis that Update advances (0 after construction). */
    /* 0x40 */ float m_spin;
    /* 0x44 */ ScoreId m_scoreId;
};
CHECK_SIZEOF_GC(Container, 0x48);
CHECK_SIZEOF_PS2(Container, 0x60);

} // namespace VacuumContainer

/* Builds a VacuumContainer::Container from command, model, modelIndex, select, value and scoreId
 * and keeps it in a shared_ptr<VacuumObject> (when the allocation fails, the pointer is empty and
 * the calls below are still made through it); passes position and rotation to its virtual
 * SetPosition and SetRotation, passes COMMON_EFFECT_ENE_BULLET_A to its SetEffect, calls its
 * ChooseAxes and creates a VacuumObjectTask for it, which is constructed only when the task's own
 * allocation succeeds (behaviour and name inferred from the body; confirmed cdecl, free or static
 * member function, in the North American Xbox release at 0x1BF390). The CONTAINER gadget's
 * container calls it for a VacuumCommand, with its "model", "select" and "value" parameters, its
 * own position and rotation and an id, and so does the HRD_CONTAINER gadget's container
 * (ContainerHard.h); the SECRET CONTAINER gadget's container (ContainerSecret.h) passes
 * 0, SELECT_SECRET and its "weapon" parameter in place of the three parameters, and the
 * WEAPON_CONTAINER gadget's container (ContainerWeapon.h) its "kind" parameter, SELECT_WEAPON
 * and its "weapon" parameter.
 *
 * The signature is inferred: the bytes give the eight integer register arguments, but not the
 * parameter types, the pointer or reference spellings or the const qualifiers. */
void CreateVacuumContainer(VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model,
                           int modelIndex, Container::Select select, int value,
                           const Vector3 *position, const Angle3 *rotation, ScoreId scoreId);

#endif
