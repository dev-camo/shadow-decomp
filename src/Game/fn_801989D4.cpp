/* Two SoldierCommonBase members and an Enemy accessor; original filename unknown. The functions
 * are defined in reverse address order: the compiler emits functions in reverse definition
 * order. */
#include "Game/SoldierCommonBase.h"
#include "Game/GunSoldierStateData.h"
#include "Game/SharedConstants.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"

Fn8040Vector3 *fn_80198BD8(Enemy *enemy) {
    return &enemy->field_0x48;
}

/* Sets record 3's vector to a random x between -field_0x284 and field_0x284, turned about the y
 * axis by a random angle between 0 and pi, plus field_0x48 (behaviour inferred from the callees). */
void SoldierCommonBase::fn_80198B5C() {
    Fn8040Vector3 &offset = field_0x288[3].field_0x0;
    offset.x = fn_8040EC80(-field_0x284, field_0x284);
    offset.y = 0.0f;
    offset.z = 0.0f;
    offset = fn_8040D0AC(offset, fn_8040EC80(0.0f, lbl_805FAD38));
    fn_8040CFF8(&offset, fn_80198BD8(this));
}

/* Sets up field_0x270-field_0x27C and the records at field_0x288 from the parameters and
 * position: record 0 always; then by field_0x27C (fn_8018D694's result) 2 sets up records 2 and 1,
 * 1 sets up record 1, and 3 sets field_0x284 to parameters.field_0x40 (at most
 * parameters.field_0x0) and sets up record 3; 0 and other values set up no further record. */
void SoldierCommonBase::fn_801989D4(const UnkParameters_8018ED00 &parameters,
                                    const Fn8040Vector3 &position) {
    field_0x270 = parameters.field_0x1C != 0;
    field_0x274 = parameters.field_0x24;
    field_0x278 = parameters.field_0x20;
    field_0x27C = fn_8018D694();

    field_0x288[0].field_0x0.x = position.x;
    field_0x288[0].field_0x0.y = position.y;
    field_0x288[0].field_0x0.z = position.z;
    field_0x288[0].field_0xC = parameters.field_0x2C;
    field_0x288[0].field_0x10 = parameters.field_0x30;
    field_0x288[0].field_0x14 = parameters.field_0x28;

    switch (field_0x27C) {
    case 0:
        break;
    case 2:
        field_0x288[2].field_0x0 = position;
        field_0x288[2].field_0x0.x += parameters.field_0x48;
        field_0x288[2].field_0x0.z += parameters.field_0x4C;
        field_0x288[2].field_0xC = parameters.field_0x54;
        field_0x288[2].field_0x10 = parameters.field_0x58;
        field_0x288[2].field_0x14 = parameters.field_0x50;
        // fall through
    case 1:
        field_0x288[1].field_0x0 = position;
        field_0x288[1].field_0x0.x += parameters.field_0x34;
        field_0x288[1].field_0x0.z += parameters.field_0x38;
        field_0x288[1].field_0xC = parameters.field_0x40;
        field_0x288[1].field_0x10 = parameters.field_0x44;
        field_0x288[1].field_0x14 = parameters.field_0x3C;
        break;
    case 3:
        field_0x284 = parameters.field_0x40;
        if (field_0x284 > parameters.field_0x0) {
            field_0x284 = parameters.field_0x0;
        }
        fn_80198B5C();
        field_0x288[3].field_0xC = parameters.field_0x2C;
        field_0x288[3].field_0x10 = parameters.field_0x30;
        field_0x288[3].field_0x14 = parameters.field_0x28;
        break;
    }
}
