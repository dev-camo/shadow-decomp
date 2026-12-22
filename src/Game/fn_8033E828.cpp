/* Container reward-spawn helpers fn_8033E828 and fn_8033E9A0 (USA (GUPE8P) 0x8033E828..0x8033ED10):
 * fn_8033E828 dispatches container contents by select (0..6); fn_8033E9A0 checks save flags and
 * invokes fn_80221BA8 for each unlocked special weapon (incrementing the dispatch count after each
 * call even if task allocation or item creation inside fn_80221BA8 fails), falling back to a single
 * fn_80221BA8 call with fallbackWeapon only when no unlocked-item calls to fn_80221BA8 were made
 * (save == 0 or no unlock flag group matched). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * Preconditions (unchecked in the bytes): in fn_8033E828, position must be non-null for select in
 * 1..6 and rotation must be non-null for select in {1, 2, 4, 5, 6} (case 3 reads only position);
 * in fn_8033E9A0, position and rotation must be non-null, and velocity must be non-null when no
 * unlocked-item calls to fn_80221BA8 are made. */
#include "Game/fn_8033E644.h"
#include "Game/EnergyCore.h"
#include "Game/HealingUnit.h"
#include "Game/ItemBox.h"
#include "Game/ScatteringRing.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/fn_80221BA8.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>

extern const float lbl_805FAD38;

static int s_specialWeaponIds[11] = {
    0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43,
};

extern "C" {

void fn_8033E9A0(const Fn8040Vector3 *position, const UnkRotation3 *rotation,
                 const Fn8040Vector3 *velocity, int fallbackWeapon) {
    /* Matching workaround: initializing the function-local static s_height from a local float
     * preserves the one-time guarded initialization in .sbss (s_height$152 + init$153 at USA
     * 0x805F0D28/0x805F0D2C and the guard branch at 0x8033E9C0..0x8033E9DC); a direct
     * `static const float s_height = 10.0f;` folds into a compile-time constant in .sdata2 and
     * drops both .sbss symbols and the guard code. Revisit when the original runtime initializer
     * expression (e.g. a unit-conversion helper) is identified. */
    float initHeight = 10.0f;
    static const float s_height = initHeight;

    int spawned = 0;
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (save != 0) {
        int weapons[6];
        for (int i = 0; i < 6; ++i) {
            weapons[i] = 0;
        }

        {
            int tier = -1;
            if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(0)) {
                tier = 0;
            }
            if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(1)) {
                tier++;
            }
            if (tier >= 0) {
                weapons[0] = s_specialWeaponIds[tier];
            }
        }

        {
            int tier = -1;
            if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(2)) {
                tier = 0;
            }
            if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(3)) {
                tier++;
            }
            if (tier >= 0) {
                weapons[1] = s_specialWeaponIds[2 + tier];
            }
        }

        {
            int tier = -1;
            if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(4)) {
                tier = 0;
            }
            if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(5)) {
                tier++;
            }
            if (tier >= 0) {
                weapons[2] = s_specialWeaponIds[4 + tier];
            }
        }

        {
            int tier = -1;
            if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(6)) {
                tier = 0;
            }
            if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(7)) {
                tier++;
            }
            if (tier >= 0) {
                weapons[3] = s_specialWeaponIds[6 + tier];
            }
        }

        {
            int tier = -1;
            if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(8)) {
                tier = 0;
            }
            if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(9)) {
                tier++;
            }
            if (tier >= 0) {
                weapons[4] = s_specialWeaponIds[8 + tier];
            }
        }

        if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(10)) {
            weapons[5] = s_specialWeaponIds[10];
        }

        Fn8040Vector3 pos(*position);
        pos.y += s_height;

        int *pWeapon = weapons;
        for (int i = 0; i < 6; ++i) {
            if (pWeapon[i] != 0) {
                Fn8040Vector3 dir(0.0f, 1.0f, -1.0f);
                Fn8040Matrix34 matrix;
                fn_8040B6F8(&matrix);
                fn_8040B848(&matrix, rotation->y);
                fn_8040B848(&matrix, (60.0f * (float)i) * (lbl_805FAD38 / 180.0f));
                dir = fn_8040B67C(matrix, dir);
                fn_8040CE38(&dir, 10.0f);
                fn_80221BA8(pos, *rotation, dir, pWeapon[i], -1);
                spawned++;
            }
        }
    }

    if (spawned == 0) {
        Fn8040Vector3 pos(*position);
        pos.y += s_height;
        fn_80221BA8(pos, *rotation, *velocity, fallbackWeapon, -1);
    }
}

void fn_8033E828(int select, int value, const Fn8040Vector3 *position,
                 const UnkRotation3 *rotation) {
    switch (select) {
    case 0:
        break;
    case 1: {
        Fn8040Vector3 pos(*position);
        UnkRotation3 rot(*rotation);
        fn_8010B824(value, &pos, &rot, 0.5f);
        break;
    }
    case 2: {
        Fn8040Vector3 vel(0.0f, 1.0f, 0.0f);
        fn_80221BA8(*position, *rotation, vel, value, -1);
        break;
    }
    case 3: {
        ScatteringRing::UnkScatterRecord_800B7E40 record;
        record.position = *position;
        record.num = value;
        ScatteringRing::ScatteringRing::Create(record, true);
        break;
    }
    case 4: {
        Fn8040Vector3 pos(*position);
        pos.y -= 10.0f;
        fn_801070CC(&pos, rotation, 500.0f);
        break;
    }
    case 5: {
        Fn8040Vector3 pos(*position);
        UnkRotation3 rot(*rotation);
        EnergyCore::EnergyCoreTask::Create(value, &pos, &rot, 500.0f);
        break;
    }
    case 6: {
        Fn8040Vector3 vel(0.0f, 1.0f, 0.0f);
        fn_8033E9A0(position, rotation, &vel, value);
        break;
    }
    }
}

} // extern "C"
