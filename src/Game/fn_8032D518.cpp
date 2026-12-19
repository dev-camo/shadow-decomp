/* EggLastMech::Unk8032D6FC (placeholder name, Game/EggLastMech.h), the boss's part that moves it
 * along a path. File name a placeholder after its first function. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/EggLastMech.h"
#include "Game/PathCtrl.h"
#include "Game/fn_8040_vector_types.h"

namespace EggLastMech {

Unk8032D6FC::Unk8032D6FC(EggLastMech *mech) : m_mech(mech) {
    //! @bug field_0x5C is not set here, and fn_8032D674 sets it only when fn_80018150 finds the
    //! path and the vector it gets is not zero. fn_8032D518 then passes the unset value to
    //! fn_8001C91C (USA (GUPE8P) 0x8032D5D4, Japan (GUPJ8P) 0x8032DB84, PAL (GUPP8P) 0x8032EB2C).
    /* Matching workaround: the original leaves field_0x5C unset. Builds without SHADOW_MATCHING
     * start from 0; a later call that finds the path with a zero vector still keeps the value
     * it has. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
    field_0x5C = 0;
#endif
    fn_8001C7B4(UnkCollisionSingleton_8001B494::Instance(), &m_path, 1);
}

Unk8032D6FC::~Unk8032D6FC() {}

void Unk8032D6FC::fn_8032D674(const Fn8040Vector3 &direction) {
    m_path.fn_80018150(&m_mech->m_position, &direction, &field_0x5C, 0.0f);
}

void Unk8032D6FC::fn_8032D518(Fn8040Vector3 *arg0, Fn8040Vector3 *arg1) {
    if (!m_path.fn_80018150(&m_mech->m_position, &lbl_805E07A0, 0, 0.0f)) {
        return;
    }
    Fn8040Vector3 pathPosition = m_path.fn_80018634();
    float toPath = fn_8040CF50(pathPosition - m_mech->m_position);
    UnkRotation3 rotation(0.0f, 0.0f, 0.0f);
    fn_8001C91C(UnkCollisionSingleton_8001B494::Instance(), &m_path, field_0x5C, arg0,
                toPath + fn_8040CF50(m_mech->field_0x18) * m_mech->fn_8019FFE0(), &rotation, 1);
    if (arg1 != 0) {
        Fn8040Matrix34 matrix;
        fn_8040B6F8(&matrix);
        fn_8001E070(&matrix, &rotation, 1);
        *arg1 = fn_8040B67C(matrix, Fn8040Vector3(0.0f, 0.0f, field_0x5C == 1 ? 1.0f : -1.0f));
    }
}

} // namespace EggLastMech
