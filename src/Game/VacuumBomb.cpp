/* VacuumBomb::Bomb, the bomb/mine/healing-unit model while a character pulls it in (class name
 * from RTTI at USA 0x80510B90, with VacuumObject as its base), and fn_8033F0F8, which creates it.
 * File name inferred from the class's namespace. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/fn_8033F0F8.h"
#include "Game/CharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/ThrowContainer.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/VacuumObject.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

extern "C" {
/* Spawns the thrown-bomb object when a VacuumBomb::Bomb is released (USA 0x8033ED10; signature
 * inferred from the call in VacuumBomb::Bomb::fn_80238184). */
void fn_8033ED10(const boost::weak_ptr<CharInfo> &owner,
                 const boost::shared_ptr<GadgetModelInfo> &model, int kind,
                 const Fn8040Vector3 &position, const UnkRotation3 *rotation,
                 const Fn8040Vector3 *target, float spinRate, float scale);
}

/* The scale of the model (name inferred), set at startup by this file's static initializer. */
static const float s_scale = lbl_805F72B0 / 10.0f;

namespace VacuumBomb {

/* VacuumBomb::Bomb (class name from RTTI, with VacuumObject as its only base): the 0x3C-byte
 * vacuumed bomb/mine/healing-unit object (mirrors VacuumContainer::Container). Member names and
 * non-virtual method names are inferred from the code. */
class Bomb : public VacuumObject {
  public:
    Bomb(VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model, int kind);
    virtual ~Bomb();
    /* Passes rotation on to VacuumObject's implementation and keeps a copy in m_rotation. Requires
     * rotation non-null. */
    virtual void fn_80238268(const UnkRotation3 *rotation);
    /* Advances the base object by dt, turns the model from m_rotation toward the axis frame built
     * from m_forward and m_up, advances m_spin, updates the model matrix, and ticks m_model when
     * non-null. */
    virtual void Update(float dt);
    /* Sets bit 1 of the flags returned by fn_802380B8 and hands owner, m_model, m_kind, position,
     * current rotation angles, target, lbl_805EFEE8, and s_scale to fn_8033ED10. */
    virtual void fn_80238184(const Fn8040Vector3 *target);
    /* Returns VacuumObject's matrix (fn_80237F10) translated by (0, 0, 5) in its local frame. */
    virtual Fn8040Matrix34 fn_80237EE4();

    /* Places m_model (when non-null) at fn_802382B0(), rotated by ApplyRotation and scaled by
     * s_scale (name inferred). */
    void UpdateModelMatrix();
    /* Applies the object's rotation (y, x, z) followed by m_spin about x (name inferred). */
    void ApplyRotation(Fn8040Matrix34 *matrix);
    /* Selects the dominant axis for m_forward and orthogonal m_up from the offset to
     * fn_80238000() (name inferred). */
    void ChooseAxes();

    /* 0x08 */ Fn8040Vector3 m_forward;
    /* 0x14 */ Fn8040Vector3 m_up;
    /* 0x20 */ UnkRotation3 m_rotation;
    /* 0x2C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x34 */ s32 m_kind;
    /* 0x38 */ float m_spin;
};
CHECK_SIZEOF(Bomb, 0x3C);

Bomb::Bomb(VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model, int kind)
    : VacuumObject(fn_80237E34(command), command), m_rotation(0.0f, 0.0f, 0.0f), m_kind(kind),
      m_spin(0.0f) {
    m_model = model;
}

Bomb::~Bomb() {}

void Bomb::fn_80238268(const UnkRotation3 *rotation) {
    VacuumObject::fn_80238268(rotation);
    m_rotation = *rotation;
}

void Bomb::Update(float dt) {
    VacuumObject::Update(dt);

    float progress = fn_8023800C();
    Fn8040Matrix34 *matrix = fn_80238000();
    UnkRotation3 targetRotation =
        fn_8040F364(fn_8040B618(*matrix, m_forward), fn_8040B618(*matrix, m_up));
    UnkRotation3 rotation(0.0f, 0.0f, 0.0f);

    /* As in the original, the first test is not chained to the second, so the rotation it
     * stores is always replaced. */
    if (progress <= 0.0f) {
        rotation = m_rotation;
    }
    if (progress >= 1.0f) {
        rotation = targetRotation;
    } else {
        rotation = fn_8040F16C(&m_rotation, &targetRotation, 2, progress);
    }
    fn_80238268(&rotation);

    float speed = fn_8023800C();

    speed = fn_80070460(speed, 0.0f, 1.0f);
    m_spin += dt * (lbl_805EFEE8 * speed);
    m_spin = fn_8040E9D8(m_spin);

    UpdateModelMatrix();
    if (m_model.get() != 0) {
        m_model->fn_80162FB0(dt);
    }
}

void Bomb::fn_80238184(const Fn8040Vector3 *target) {
    fn_802380B8()->Set(1);

    Fn8040Matrix34 matrix;

    fn_8040C148(&matrix, &lbl_805E0720);
    ApplyRotation(&matrix);

    UnkRotation3 angles(0.0f, 0.0f, 0.0f);

    fn_800494F8(&angles, &matrix);

    fn_8033ED10(fn_80238058(), m_model, m_kind, fn_802382B0(), &angles, target, lbl_805EFEE8,
                s_scale);
}

Fn8040Matrix34 Bomb::fn_80237EE4() {
    Fn8040Matrix34 matrix = fn_80237F10();
    Fn8040Vector3 offset(0.0f, 0.0f, 5.0f);

    fn_8040B59C(&matrix, offset);
    return matrix;
}

void Bomb::ChooseAxes() {
    Fn8040Matrix34 *matrix = fn_80238000();

    m_forward = fn_802382B0() - fn_8040FB08(matrix);
    m_forward = fn_8040D0AC(m_forward, -m_rotation.y);
    m_forward = fn_8040D118(m_forward, -m_rotation.x);
    m_forward = fn_8040D044(m_forward, -m_rotation.z);

    float x = fn_8000A980(m_forward.x);
    float y = fn_8000A980(m_forward.y);
    float z = fn_8000A980(m_forward.z);

    if (x > y) {
        if (z > x) {
            m_forward = Fn8040Vector3(0.0f, 0.0f, m_forward.z >= 0.0f ? 1.0f : -1.0f);
        } else {
            m_forward = Fn8040Vector3(m_forward.x >= 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f);
        }
    } else if (z > y) {
        m_forward = Fn8040Vector3(0.0f, 0.0f, m_forward.z >= 0.0f ? 1.0f : -1.0f);
    } else {
        m_forward = Fn8040Vector3(0.0f, m_forward.y >= 0.0f ? 1.0f : -1.0f, 0.0f);
    }

    m_up.x = m_forward.y;
    m_up.y = m_forward.z;
    m_up.z = m_forward.x;
}

void Bomb::ApplyRotation(Fn8040Matrix34 *matrix) {
    UnkRotation3 rotation = fn_80238248();

    fn_8040B848(matrix, rotation.y);
    fn_8040B884(matrix, rotation.x);
    fn_8040B80C(matrix, rotation.z);
    fn_8040B884(matrix, m_spin);
}

void Bomb::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Fn8040Vector3 position = fn_802382B0();
        /* The original fetches the rotation here as well and leaves it unused (0x8033F388);
         * ApplyRotation fetches it again. */
        UnkRotation3 rotation = fn_80238248();
        Fn8040Matrix34 matrix(fn_8040B034(position));
        ApplyRotation(&matrix);
        fn_8040B720(&matrix, s_scale, s_scale, s_scale);
        m_model->fn_801633DC(&matrix);
    }
}

} // namespace VacuumBomb

void fn_8033F0F8(CharCommand *command, const boost::shared_ptr<GadgetModelInfo> &model, int arg2,
                 const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    VacuumBomb::Bomb *bomb =
        new VacuumBomb::Bomb(static_cast<VacuumCommand *>(command), model, arg2);
    boost::shared_ptr<VacuumObject> object = boost::shared_ptr<VacuumObject>(bomb);

    object->fn_802382E0(position);
    object->fn_80238268(rotation);
    object->fn_802380C4(0x252);
    bomb->ChooseAxes();
    new VacuumObjectTask(object);
}
