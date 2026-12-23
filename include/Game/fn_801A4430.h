#ifndef GAME_FN_801A4430_H
#define GAME_FN_801A4430_H

#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include <map>
#include "Game/EnemyMotionEventArg.h"
#include "layout_check.h"

/* Original name unknown; the wrapper invokes its callback only when nonempty. */
class Unk801A4430Callback {
  public:
    /* Clears m_function (name inferred; out-of-line copy in Game/EnemyRender.cpp at USA
     * 0x802CD250). */
    void Clear() {
        m_function.clear();
    }
    /* Replaces m_function (out-of-line copy in Game/EnemyRender.cpp at USA 0x802CD298). */
    Unk801A4430Callback &operator=(const boost::function1<void, EnemyMotionEventArg &> &fn) {
        m_function = fn;
        return *this;
    }
    bool fn_801A4A74() const {
        return m_function.empty();
    }
    void fn_801A4A48(EnemyMotionEventArg &event) {
        if (!m_function.empty()) {
            m_function(event);
        }
    }

    /* 0x00 */ boost::function1<void, EnemyMotionEventArg &> m_function;
};
CHECK_SIZEOF(Unk801A4430Callback, 0xC);

/* Original type name unknown; member meanings are inferred from the motion API. */
class Unk801A4430 {
  public:
    typedef std::map<unsigned int, Matrix34> MatrixMap;
    Unk801A4430();
    ~Unk801A4430();
    Matrix34 fn_801A4430(const UnkRotation3 &rotation);
    unsigned short fn_801A4494();
    void fn_801A44DC(bool enabled);
    void fn_801A4548(bool enabled);
    void fn_801A4584(const UnkRotation3 &rotation);
    void fn_801A45E0(const Vector3 *offset);
    void fn_801A4604(const Matrix34 &matrix);
    void fn_801A4640(const Vector3 &position, const UnkRotation3 &rotation);
    void fn_801A469C(Vector3 *vector);
    void fn_801A46C0(Vector3 *vector);
    Matrix34 *fn_801A46E4(unsigned int nodeId);
    bool fn_801A4810();
    void fn_801A4848(float speed);
    void fn_801A4898(unsigned short motionId, MotionBlendType type, float blendFrames);
    void fn_801A4934();
    void fn_801A4AF0();
    void fn_801A4B30(unsigned int resourceId, unsigned int firstMotionId, int arg);
    /* Returns m_control. Matching workaround: an inferred inline member (name inferred), of which
     * no copy is known. EnemyRender::fn_802CD420 calls the two functions that yield the object (USA
     * (GUPE8P) 0x802CD42C and 0x802CD430; 0x5B4148 and 0x5B4150 in the PS2 release, SLUS-21261),
     * which the compiler leaves as calls only in the object expression or an argument of an inline
     * function's call that is a whole statement. Revisit when a release with a copy turns up. */
    _stMtnPlayWork *GetControl() {
        return m_control;
    }

    /* 0x00 */ _stMtnPlayWork *m_control;
    /* 0x04 */ unsigned int m_resourceId;
    /* 0x08 */ unsigned int m_firstMotionId;
    /* 0x0C */ bool m_enabled;
    /* 0x10 */ MatrixMap m_matrices;
    /* 0x20 */ Unk801A4430Callback m_callback;
};
CHECK_SIZEOF(Unk801A4430, 0x2C);

#endif
