/* The effect launchers declared in EnemyDispCommon.h (behaviour from their bodies); original
 * filename unknown. They follow EnemyDispCommon's file in the DOL, after the template copies that
 * end that file, so they belong to a file of their own. Each passes the frame time scale
 * lbl_8057D6A0.field_0xC.field_0x18 to its effect creator. */
#include "Game/EffectElement.h"
#include "Game/EnemyDispCommon.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_8040_vector_types.h"

boost::weak_ptr<Effect::System::EffectElement> fn_801A1F54(const Fn8040Vector3 *position,
                                                           const Fn8040Vector3 *vector, int id) {
    return fn_801D2AFC(0, *position, vector, id, &lbl_8057D6A0.field_0xC.field_0x18);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801A1F1C(const Fn8040Vector3 *position, int id) {
    return fn_801A1F54(position, &lbl_805E07A0, id);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801A1ED8(const Fn8040Matrix34 *matrix, int id) {
    return fn_801D2B74(0, matrix, id, &lbl_8057D6A0.field_0xC.field_0x18);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801A1E8C(const Fn8040Vector3 *position,
                                                           const Fn8040Vector3 *vector, int id) {
    return fn_801D2BEC(0, position, vector, id, &lbl_8057D6A0.field_0xC.field_0x18);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801A1E48(const Fn8040Matrix34 *matrix, int id) {
    return fn_801D2C28(0, matrix, id, &lbl_8057D6A0.field_0xC.field_0x18);
}
