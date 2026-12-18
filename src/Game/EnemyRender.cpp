/* EnemyRender and EnemyRender::Impl (class names from RTTI): the model of an enemy, its motion and
 * its motion events. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits a file's functions last-defined first). Method names are placeholders;
 * descriptions are from the bodies. */
#include "Game/EnemyRender.h"
#include "Game/EnemyDispFunc.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

class EnemyRender::Impl {
  public:
    Impl() : field_0x34(0.0f), field_0x38(1.0f) {}
    /* Calls the motion's fn_801A4AF0 and the model's fn_801A3B58 before the members are
     * destroyed (inlined into checked_delete, USA (GUPE8P) 0x802CDDE4). */
    ~Impl() {
        m_motion.fn_801A4AF0();
        m_model.fn_801A3B58();
    }

    /* Returns the motion. */
    Unk801A4430 *fn_802CDE74();
    /* Passes target minus the motion's position (fn_801A46C0) to the motion's fn_801A45E0
     * (behaviour from its body). */
    void fn_802CDE7C(const Fn8040Vector3 *target);
    /* Advances the motion by the global frame time times field_0x38 (behaviour from its body;
     * the parameter is inferred from EnemyRender::fn_802CD824, which passes its float on, and is
     * not read). */
    void fn_802CDEDC(float dt);
    /* Sets up the model's parts from the resource key and descriptor. */
    void fn_802CDF28(int key, const Unk801A35ACDescriptor &parts, _stMtnPlayWork *control);

    /* 0x00 */ Unk801A35AC m_model;
    /* 0x08 */ Unk801A4430 m_motion;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38; /* motion speed factor */
};
CHECK_SIZEOF(EnemyRender::Impl, 0x3C);

EnemyRender::EnemyRender() : field_0x0(new Impl) {}

EnemyRender::~EnemyRender() {}

boost::shared_ptr<EnemyRender> fn_802CDB08(int key, const Unk801A35ACDescriptor &parts,
                                           unsigned int resourceId, unsigned int resourceValue) {
    boost::shared_ptr<EnemyRender> render = boost::shared_ptr<EnemyRender>(new EnemyRender);
    if (render) {
        render->fn_802CD870(key, parts, resourceId, resourceValue);
        return render;
    }
    return boost::shared_ptr<EnemyRender>();
}

/* Not matching: the original also saves this in r31 across the call and never reads it, which
 * suggests a statement after the call that generates no code; its form is not recovered. */
void EnemyRender::Impl::fn_802CDF28(int key, const Unk801A35ACDescriptor &parts,
                                    _stMtnPlayWork *control) {
    m_model.fn_801A3CE4(key, parts, control);
}

void EnemyRender::Impl::fn_802CDEDC(float dt) {
    m_motion.fn_801A4848(lbl_8057D6A0.field_0xC.field_0x18 * field_0x38);
    m_motion.fn_801A4934();
}

void EnemyRender::Impl::fn_802CDE7C(const Fn8040Vector3 *target) {
    Fn8040Vector3 position;
    m_motion.fn_801A46C0(&position);
    Fn8040Vector3 offset(*target - position);
    m_motion.fn_801A45E0(&offset);
}

Unk801A4430 *EnemyRender::Impl::fn_802CDE74() {
    return &m_motion;
}

boost::shared_ptr<EnemyRender> fn_802CD8E4(int key, const Unk801A35ACDescriptor &parts) {
    boost::shared_ptr<EnemyRender> render = boost::shared_ptr<EnemyRender>(new EnemyRender);
    if (render) {
        render->fn_802CD848(key, parts);
        return render;
    }
    return boost::shared_ptr<EnemyRender>();
}

void EnemyRender::fn_802CD870(int key, const Unk801A35ACDescriptor &parts, unsigned int resourceId,
                              unsigned int firstMotionId) {
    Impl *impl = fn_802CD448();
    if (resourceId != 0) {
        impl->m_motion.fn_801A4B30(resourceId, firstMotionId, 1);
    }
    Unk801A4430 *motion = &field_0x0->m_motion;
    if (motion != NULL) {
        field_0x0->fn_802CDF28(key, parts, motion->m_control);
    }
}

void EnemyRender::fn_802CD848(int key, const Unk801A35ACDescriptor &parts) {
    field_0x0->fn_802CDF28(key, parts, NULL);
}

void EnemyRender::fn_802CD824(float dt) {
    field_0x0->fn_802CDEDC(dt);
}

void EnemyRender::fn_802CD7E8() {
    Impl *impl = fn_802CD448();
    impl->m_model.fn_801A39E0(impl->field_0x34);
    impl->m_model.fn_801A38E8();
}

void EnemyRender::fn_802CD7A4(const Fn8040Matrix34 *transform) {
    Impl *impl = fn_802CD448();
    impl->m_model.fn_801A39E0(impl->field_0x34);
    impl->m_model.fn_801A386C(transform);
}

void EnemyRender::fn_802CD768(const Fn8040Vector3 &position, const UnkRotation3 &rotation) {
    fn_802CD448()->m_model.fn_801A367C(position, rotation);
}

void EnemyRender::fn_802CD728(const Fn8040Vector3 &position, const UnkRotation3 &rotation) {
    fn_802CD448()->m_motion.fn_801A4640(position, rotation);
}

void EnemyRender::fn_802CD6F0(const Fn8040Matrix34 &matrix) {
    fn_802CD448()->m_motion.fn_801A4604(matrix);
}

void EnemyRender::fn_802CD6B8(const UnkRotation3 &rotation) {
    fn_802CD448()->m_motion.fn_801A4584(rotation);
}

void EnemyRender::fn_802CD68C(unsigned short motionId, float blendFrames) {
    field_0x0->m_motion.fn_801A4898(motionId, 0, blendFrames);
}

void EnemyRender::fn_802CD668(const Fn8040Vector3 *target) {
    field_0x0->fn_802CDE7C(target);
}

void EnemyRender::fn_802CD638(float value) {
    fn_802CD448()->field_0x34 = value;
}

float EnemyRender::fn_802CD614() {
    return fn_802CD448()->field_0x34;
}

/* Not matching (also fn_802CD5CC): the original loads field_0x0 before it saves the link
 * register; this source loads it after. */
void EnemyRender::fn_802CD5F0() {
    field_0x0->m_model.fn_801A3AFC();
}

void EnemyRender::fn_802CD5CC() {
    field_0x0->m_model.fn_801A3AA0();
}

Unk801A35AC *EnemyRender::fn_802CD5AC() {
    return &fn_802CD448()->m_model;
}

Unk801A4430 *EnemyRender::fn_802CD588() {
    return &fn_802CD448()->m_motion;
}

Fn8040Matrix34 *EnemyRender::fn_802CD560(int frameId) {
    return field_0x0->m_motion.fn_801A46E4(frameId);
}

Fn8040Vector3 EnemyRender::fn_802CD508(int frameId) {
    Fn8040Matrix34 *matrix = fn_802CD560(frameId);
    if (matrix != NULL) {
        return fn_8040FB08(matrix);
    }
    return Fn8040Vector3(lbl_805E07A0);
}

Fn8040Vector3 EnemyRender::fn_802CD4AC() {
    Fn8040Vector3 rotation(lbl_805E07A0);
    field_0x0->m_motion.fn_801A469C(&rotation);
    return Fn8040Vector3(rotation);
}

Fn8040Vector3 EnemyRender::fn_802CD450() {
    Fn8040Vector3 position(lbl_805E07A0);
    field_0x0->m_motion.fn_801A46C0(&position);
    return Fn8040Vector3(position);
}

EnemyRender::Impl *EnemyRender::fn_802CD448() {
    return field_0x0.get();
}

_stMtnPlayWork *EnemyRender::fn_802CD420() {
    return fn_802CD448()->fn_802CDE74()->m_control;
}

void EnemyRender::fn_802CD270(const boost::function1<void, EnemyMotionEventArg &> &callback) {
    field_0x0->m_motion.m_callback = callback;
}

void EnemyRender::fn_802CD228() {
    field_0x0->m_motion.m_callback.fn_802CD250();
}

void EnemyRender::fn_802CD21C(float value) {
    field_0x0->field_0x38 = value;
}
