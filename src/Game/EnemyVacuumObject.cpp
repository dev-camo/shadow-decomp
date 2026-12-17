/* @unnamed@EnemyVacuumObject_cpp@::CEnemyVacuumObject (class name from RTTI, with VacuumObject as
 * its only direct base): an enemy's model while a VacuumCommand pulls it in, and the functions
 * that create it (described in Game/EnemyVacuumObject.h). When it is released it is thrown out as
 * an EnemyVacuumBullet. File name from the class's RTTI name. It follows VacuumContainer's
 * Container closely. Method and member names are inferred. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/EnemyVacuumObject.h"
#include "Game/EnemyVacuumBullet.h"
#include "Game/Unk802CD448.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/VacuumObject.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The rate per second at which the x angle of a pulled-in or thrown model turns (-18; name
 * inferred). fn_8028CFBC returns it to EnemyVacuumBullet.cpp. */
static const float s_turnRateX = -18.0f;

namespace {

class CEnemyVacuumObject : public VacuumObject {
  public:
    /* The VacuumObject argument is 1 when flag is set, otherwise fn_80237E34(command). */
    CEnemyVacuumObject(VacuumCommand *command, const boost::shared_ptr<Unk802CD448> &model,
                       bool flag);
    virtual ~CEnemyVacuumObject();
    /* Passes the rotation to VacuumObject's version and keeps it in m_rotation. Requires rotation
     * non-null. */
    virtual void fn_80238268(const UnkRotation3 *rotation);
    /* Advances the base object by dt, then gives VacuumObject's fn_80238268 a rotation that depends
     * on t, fn_8023800C's result, as in VacuumContainer's Container: m_rotation when t <= 0, the
     * rotation that fn_8040F364 makes from m_forward and m_up turned by the matrix when t >= 1,
     * and fn_8040F16C's blend of the two otherwise. m_spinX and m_spinZ advance by t * dt times
     * s_turnRateX and lbl_805EFEE8 (each wrapped by fn_8040E99C) and are added to the x and z
     * angles. Then the model is placed (UpdateModelMatrix) and, when there is one, its
     * fn_802CD614 value is raised by 2 * dt towards 1 and it is updated with dt. */
    virtual void Update(float dt);
    /* Sets bit 0 of fn_802380B8's flags and throws the model out from the position, with the
     * rotation and target as its velocity (fn_8028CD0C). Requires target non-null. */
    virtual void fn_80238184(const Fn8040Vector3 *target);
    /* fn_80237F10's matrix, translated by (0, 0, 5); as in Container, the matrix may be one that
     * fn_80237F10 left unwritten. */
    virtual Fn8040Matrix34 fn_80237EE4();

    /* When there is a model, passes it the translation to the position turned by the rotation
     * angles about y, x and z, in that order. */
    void UpdateModelMatrix();

  private:
    /* 0x08 */ Fn8040Vector3 m_forward;
    /* 0x14 */ Fn8040Vector3 m_up;
    /* The rotation that fn_80238268 was last given; the constructor zeroes it. */
    /* 0x20 */ UnkRotation3 m_rotation;
    /* 0x2C */ float m_spinX;
    /* 0x30 */ float m_spinZ;
    /* 0x34 */ boost::shared_ptr<Unk802CD448> m_model;
};
CHECK_SIZEOF(CEnemyVacuumObject, 0x3C);

/* Creates a CEnemyVacuumObject, gives it position and rotation and effect 0x252 and starts a
 * VacuumObjectTask for it (behaviour from its body; name inferred). */
void fn_8028D520(VacuumCommand *command, const boost::shared_ptr<Unk802CD448> &model,
                 const Fn8040Vector3 *position, const UnkRotation3 *rotation, bool flag) {
    boost::shared_ptr<VacuumObject> object =
        boost::shared_ptr<VacuumObject>(new CEnemyVacuumObject(command, model, flag));

    object->fn_802382E0(position);
    object->fn_80238268(rotation);
    object->fn_802380C4(0x252);
    new VacuumObjectTask(object);
}

CEnemyVacuumObject::CEnemyVacuumObject(VacuumCommand *command,
                                       const boost::shared_ptr<Unk802CD448> &model, bool flag)
    : VacuumObject(flag ? 1 : fn_80237E34(command), command), m_forward(0.0f, 0.0f, -1.0f),
      m_up(0.0f, -1.0f, 0.0f), m_rotation(0.0f, 0.0f, 0.0f) {
    m_model = model;
    m_spinX = 0.0f;
    m_spinZ = 0.0f;
}

CEnemyVacuumObject::~CEnemyVacuumObject() {}

void CEnemyVacuumObject::fn_80238268(const UnkRotation3 *rotation) {
    VacuumObject::fn_80238268(rotation);
    m_rotation = *rotation;
}

void CEnemyVacuumObject::Update(float dt) {
    VacuumObject::Update(dt);

    float progress = fn_8023800C();
    Fn8040Matrix34 *matrix = fn_80238000();
    UnkRotation3 targetRotation =
        fn_8040F364(fn_8040B618(*matrix, m_forward), fn_8040B618(*matrix, m_up));
    UnkRotation3 rotation(0.0f, 0.0f, 0.0f);

    /* As in Container, the first test is not chained to the second, so the rotation it stores is
     * always replaced. */
    if (progress <= 0.0f) {
        rotation = m_rotation;
    }
    if (progress >= 1.0f) {
        rotation = targetRotation;
    } else {
        rotation = fn_8040F16C(&m_rotation, &targetRotation, 2, progress);
    }

    float turn = progress * dt;

    m_spinX = fn_8040E99C(m_spinX + s_turnRateX * turn);
    m_spinZ = fn_8040E99C(m_spinZ + lbl_805EFEE8 * turn);
    rotation.x += m_spinX;
    rotation.z += m_spinZ;
    VacuumObject::fn_80238268(&rotation);

    UpdateModelMatrix();
    if (m_model.get() != 0) {
        float blend = m_model->fn_802CD614();
        if (blend < 1.0f) {
            blend += 2.0f * dt;
            if (blend > 1.0f) {
                blend = 1.0f;
            }
            m_model->fn_802CD638(blend);
        }
        m_model->fn_802CD824(dt);
        m_model->fn_802CD7E8();
    }
}

void CEnemyVacuumObject::fn_80238184(const Fn8040Vector3 *target) {
    fn_802380B8()->Set(1);

    Fn8040Vector3 position = fn_802382B0();
    UnkRotation3 rotation = fn_80238248();

    fn_8028CD0C(fn_80238058(), m_model, position, *target, &rotation);
}

Fn8040Matrix34 CEnemyVacuumObject::fn_80237EE4() {
    Fn8040Matrix34 matrix = fn_80237F10();
    Fn8040Vector3 offset(0.0f, 0.0f, 5.0f);

    fn_8040B59C(&matrix, offset);
    return matrix;
}

void CEnemyVacuumObject::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Fn8040Vector3 position = fn_802382B0();
        UnkRotation3 rotation = fn_80238248();
        Fn8040Matrix34 matrix(fn_8040B034(position));

        fn_8040B848(&matrix, rotation.y);
        fn_8040B884(&matrix, rotation.x);
        fn_8040B80C(&matrix, rotation.z);
        m_model->fn_802CD6F0(matrix);
    }
}

} // namespace

void fn_8028CFC4(VacuumCommand *command, const boost::shared_ptr<Unk802CD448> &model,
                 const Fn8040Vector3 *position, const UnkRotation3 *rotation, bool flag) {
    fn_8028D520(command, model, position, rotation, flag);
}

float fn_8028CFBC() {
    return s_turnRateX;
}
