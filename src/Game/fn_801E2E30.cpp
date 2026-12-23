/* Game/fn_801E2E30.cpp (placeholder file name): TPauseManager, the task that opens and runs the
 * pause menu, and the functions of its file that are not members. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/TPauseManager.h"
#include "Game/Mission.h"
#include "Game/Singleton.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_803560C8.h"
#include "Game/fn_8040D608.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The class name that the constructor stores in m_name (placeholder name). */
const char *lbl_805E8D18 = "TPauseManager";

/* The bounds that Update clamps the pad index from fn_801E3A28 to (placeholder names).
 *
 * Matching workaround: explicit_zero_data keeps the zero lower bound in .sdata, where the original
 * has it (0x805E8D1C in the USA release, before the upper bound); without it the variable is
 * emitted in .sbss. Revisit when the original declaration is found. */
#pragma explicit_zero_data on
static int lbl_805E8D1C = 0;
#pragma explicit_zero_data reset
static int lbl_805E8D20 = 1;

/* While it is set, state 0 calls fn_801E2E88 and state 7 calls fn_801E2E30; Update clears it at
 * the end of each frame it runs the state machine, and nothing in this file sets it (placeholder
 * name). */
static bool lbl_805EF9F0;

TPauseManager *lbl_805EF9F4;

/* Returns a when a is less than b, otherwise b (name inferred). */
static const int &MinInt(const int &a, const int &b) {
    return a < b ? a : b;
}

/* Returns b when a is less than b, otherwise a (name inferred). */
static const int &MaxInt(const int &a, const int &b) {
    return a < b ? b : a;
}

/* Returns value limited to low and high (name inferred). */
static const int &ClampInt(const int &value, const int &low, const int &high) {
    return MinInt(MaxInt(value, low), high);
}

/* Tests all requested button bits (name inferred). The unchecked pad index must be 0 to 5.
 * Matching workaround: with direct subscripts, the final 0x10 test in fn_801E3404 uses an
 * indexed load where the original adds the pad offset first. Revisit when the original pad
 * interface is known. */
static inline bool HasButtons(const UnkObject_80051734 &input, u32 pad, u32 mask) {
    return (input.field_0x28[pad].field_0x8 & mask) == mask;
}

extern "C" void fn_801E4094(TPauseManager *manager) {
    fn_801E2F28(manager);
    fn_801E2EDC(manager);
    manager->field_0x30 = 0;
}

TPauseManager::TPauseManager(Task *parent) : Task(parent) {
    field_0x3C = 0;
    field_0x3D = 1;
    field_0x3E = 1;
    field_0x40 = 0.0f;
    field_0x44 = 0;
    field_0x46 = -1;
    field_0x48 = 0;
    field_0x4C = 0;
    field_0x4D = 1;
    field_0x54 = -1;
    m_name = lbl_805E8D18;
    SetUpdateWhilePaused();
    fn_801E4094(this);
}

TPauseManager::~TPauseManager() {}

/* The parent is fetched only when the allocation succeeds; when it fails, the null result is
 * stored and the next call tries again. */
extern "C" void fn_801E3F24(void) {
    if (lbl_805EF9F4 == 0) {
        lbl_805EF9F4 = new TPauseManager(UnkTaskManager_8001C4F8::Instance()->GetLayer(0));
    }
}

extern "C" void fn_801E3EC4(TPauseManager *manager) {
    switch (manager->field_0x48) {
    case 1:
        UnkTaskManager_8001C4F8::Instance()->Pause();
        break;
    case 2:
        UnkTaskManager_8001C4F8::Instance()->Resume();
        break;
    }
    manager->field_0x48 = 0;
}

void TPauseManager::Update(float dt) {
    if (field_0x3E == 0) {
        field_0x40 -= dt;
        if (field_0x40 <= 0.0f) {
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE000, 0, 0);
            field_0x3E = 1;
        }
    }

    if (field_0x3C != 0) {
        return;
    }

    int state = field_0x30;
    switch (state) {
    case 1: {
        /* fn_801E3A28 returns 0 or 1 here, or field_0x54; the clamp keeps the state 2 or 3. */
        int pad = fn_801E3A28(this);
        if (pad >= 0) {
            pad = ClampInt(pad, lbl_805E8D1C, lbl_805E8D20);
            fn_801E2F88(this);
            field_0x30 = pad + 2;
            field_0x34.field_0x0[1] = 0;
        }
        break;
    }
    case 9:
        if (!fn_803560C8(1, field_0x50)) {
            fn_801E2EDC(this);
            field_0x30 = 1;
            UnkManager_80074470::Instance()->fn_80175EEC(3, true);
        }
        break;
    case 0:
        if (lbl_805EF9F0) {
            fn_801E2E88(this);
        }
        break;
    case 2:
    case 3:
        if (state != 2) {
            field_0x50 = UnkObjectSingleton_80051734::Instance()->field_0x11C[1];
        } else {
            field_0x50 = UnkObjectSingleton_80051734::Instance()->field_0x11C[0];
        }
        switch (fn_801E3404(this)) {
        case 1:
            fn_801E2F28(this);
            field_0x30 = 9;
            break;
        case 2:
            field_0x30 = 4;
            break;
        case 3:
            fn_801E2F28(this);
            fn_801E2EDC(this);
            UnkManager_80074470::Instance()->fn_80175EEC(7, true);
            field_0x30 = 1;
            break;
        case 4:
            /* Entry 2 of the pause text: fn_801E333C has already requested the action. */
            break;
        }
        break;
    case 4:
        if (fn_801E3260(this)) {
            field_0x30 = 2;
        }
        break;
    case 5:
        switch (fn_801E31E8(this)) {
        case 1:
            fn_801E2F28(this);
            fn_801E2EDC(this);
            field_0x30 = 1;
            break;
        case 2: {
            UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
            if (field_0x50 == object->field_0x11C[1]) {
                field_0x30 = 3;
            } else {
                field_0x30 = 2;
            }
            break;
        }
        }
        break;
    case 6:
        switch (fn_801E3120(this)) {
        case 1:
            fn_801E2F28(this);
            fn_801E2EDC(this);
            field_0x30 = 1;
            break;
        case 2: {
            UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
            if (field_0x50 == object->field_0x11C[1]) {
                field_0x30 = 3;
            } else {
                field_0x30 = 2;
            }
            break;
        }
        }
        break;
    case 7:
        if (lbl_805EF9F0) {
            fn_801E2E30(this);
        } else {
            fn_801E30C4(this);
        }
        break;
    case 8:
        field_0x48 = 1;
        field_0x30 = 7;
        break;
    }

    lbl_805EF9F0 = false;
    field_0x54 = -1;
}

extern "C" void fn_801E3B40(TPauseManager *manager, u32 pad) {
    if (UnkManager_80074470::Instance()->field_0x8 == 3 &&
        UnkManager_80074470::Instance()->field_0xC == 0 && fn_80044E10() == 0 &&
        manager->field_0x30 != 0) {
        manager->field_0x54 =
            UnkObjectSingleton_80051734::Instance()->field_0x11C[1] == pad ? 1 : 0;
    }
}

extern "C" int fn_801E3A28(TPauseManager *manager) {
    if (UnkManager_80074470::Instance()->field_0x8 != 3) {
        return -1;
    }
    if (UnkManager_80074470::Instance()->field_0xC != 0) {
        return -1;
    }
    if (fn_80044E10() != 0) {
        return -1;
    }
    if (manager->field_0x30 == 0) {
        return -1;
    }

    /* Both pad words at 0x11C must be 0 to 5: they index the element array unchecked at
     * 0x801E3AB4 and 0x801E3B00 (USA). */
    u32 pad = UnkObjectSingleton_80051734::Instance()->field_0x11C[0];
    if (manager->field_0x4D) {
        if (HasButtons(*UnkObjectSingleton_80051734::Instance(), pad, 0x400)) {
            return 0;
        }
    }
    if (lbl_8057D6A0.field_0xA8.field_0xA) {
        pad = UnkObjectSingleton_80051734::Instance()->field_0x11C[1];
        if (manager->field_0x4D) {
            if (HasButtons(*UnkObjectSingleton_80051734::Instance(), pad, 0x400)) {
                return 1;
            }
        }
    }

    if (manager->field_0x54 >= 0) {
        return manager->field_0x54;
    }
    return -1;
}

extern "C" int fn_801E3404(TPauseManager *manager) {
    if (manager->field_0x4D == 0 ||
        !fn_802E5810(
            Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance()) ||
        UnkManager_80074470::Instance()->field_0x8 == 10) {
        return 0;
    }

    /* Word 0 of field_0x34 must be 0 to 2: word 0 - 1 (raised to 0 only when negative) and word
     * 0 + 1 (lowered to 2 only when above it) index the record's field_0x1C unchecked at 0x801E36BC
     * and 0x801E378C (USA). This record and those of the later FindRecord calls are used without
     * a null test (first at 0x801E36BC, 0x801E378C, 0x801E3944, 0x801E3814, 0x801E382C and
     * 0x801E38D4). The pad's word at 0x11C of
     * fn_80051734's object must be 0 to 5: it indexes the element array unchecked (first at
     * 0x801E3490). */
    const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->FindRecord(-1);
    u32 pad;
    if (manager->field_0x30 != 2) {
        pad = UnkObjectSingleton_80051734::Instance()->field_0x11C[1];
    } else {
        pad = UnkObjectSingleton_80051734::Instance()->field_0x11C[0];
    }

    UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
    bool down;
    if (HasButtons(*object, pad, 0x80080)) {
        down = true;
    } else if (HasButtons(*object, pad, 0x80)) {
        down = true;
    } else if (HasButtons(*object, pad, 0x80000)) {
        down = true;
    } else {
        down = false;
    }
    if (down) {
        manager->field_0x34.field_0x0[1]++;
        if (manager->field_0x3D == 0 && manager->field_0x34.field_0x0[1] == 1) {
            manager->field_0x34.field_0x0[1] = 2;
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, 0);
        } else if (manager->field_0x34.field_0x0[1] >= 3) {
            manager->field_0x34.field_0x0[1] = 2;
        } else {
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, 0);
        }
    } else {
        UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
        bool up;
        if (HasButtons(*object, pad, 0x40040)) {
            up = true;
        } else if (HasButtons(*object, pad, 0x40)) {
            up = true;
        } else if (HasButtons(*object, pad, 0x40000)) {
            up = true;
        } else {
            up = false;
        }
        if (up) {
            manager->field_0x34.field_0x0[1]--;
            if (manager->field_0x3D == 0 && manager->field_0x34.field_0x0[1] == 1) {
                manager->field_0x34.field_0x0[1] = 0;
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, 0);
            } else if (manager->field_0x34.field_0x0[1] < 0) {
                manager->field_0x34.field_0x0[1] = 0;
            } else {
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, 0);
            }
        } else {
            UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
            bool left;
            if (HasButtons(*object, pad, 0x100100)) {
                left = true;
            } else if (HasButtons(*object, pad, 0x100)) {
                left = true;
            } else if (HasButtons(*object, pad, 0x100000)) {
                left = true;
            } else {
                left = false;
            }
            if (left) {
                int selection = manager->field_0x34.field_0x0[0];
                int next = selection - 1;
                if (next < 0) {
                    next = 0;
                }
                if (record->field_0x1C[next][1] == -1) {
                    next--;
                    if (next < 0) {
                        next = 0;
                    }
                    if (record->field_0x1C[next][1] == -1) {
                        next = selection;
                    }
                }
                if (next != selection) {
                    manager->field_0x34.field_0x0[0] = next;
                    manager->field_0x34.field_0x0[1] = 0;
                    fn_801E32C4(manager);
                }
            } else {
                UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
                bool right;
                if (HasButtons(*object, pad, 0x200200)) {
                    right = true;
                } else if (HasButtons(*object, pad, 0x200)) {
                    right = true;
                } else if (HasButtons(*object, pad, 0x200000)) {
                    right = true;
                } else {
                    right = false;
                }
                if (right) {
                    int selection = manager->field_0x34.field_0x0[0];
                    int next = selection + 1;
                    if (next >= 3) {
                        next = 2;
                    }
                    if (record->field_0x1C[next][1] == -1) {
                        next++;
                        if (next >= 3) {
                            next = 2;
                        }
                        if (record->field_0x1C[next][1] == -1) {
                            next = selection;
                        }
                    }
                    if (next != selection) {
                        manager->field_0x34.field_0x0[0] = next;
                        manager->field_0x34.field_0x0[1] = 0;
                        fn_801E32C4(manager);
                    }
                }
            }
        }
    }

    if (lbl_8057D6A0.field_0xCC.field_0x0 == 1 && lbl_8057D6A0.field_0xA8.field_0x9 == 0 &&
        lbl_8057D6A0.field_0xCC.field_0x59 == 0 &&
        (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 0x10) == 0 &&
        (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 0x4) == 0 &&
        HasButtons(*UnkObjectSingleton_80051734::Instance(), pad, 0x10)) {
        if (lbl_8057D6A0.field_0x38.rom >= 6 || lbl_8057D6A0.field_0x38.rom < 3) {
            return 2;
        }
    } else if (fn_80356260(0, pad)) {
        return fn_801E333C(manager);
    } else if (fn_80356260(1, pad)) {
        if (manager->field_0x34.field_0x0[1] == 0) {
            if (lbl_8057D6A0.field_0xA8.field_0x9 != 0 ||
                (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 0x10) != 0) {
                return fn_801E333C(manager);
            }

            int selection = manager->field_0x34.field_0x0[0];
            boost::shared_ptr<Mission::Mission> mission =
                fn_800740E4(UnkManager_8006D6A8::Instance(), selection).lock();
            if (selection == 1 && record->field_0x1C[selection][1] == -1) {
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE005, 0, 0);
            } else if (selection != 1 && mission.get() != 0 && !mission->GetField0x14()) {
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE005, 0, 0);
            } else {
                UnkManager_8006D6A8::Instance()->fn_8016DE3C(
                    static_cast<UnkMissionType>(manager->field_0x34.field_0x0[0]));
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE003, 0, 0);
                return fn_801E333C(manager);
            }
        } else {
            return fn_801E333C(manager);
        }
    }
    return 0;
}

extern "C" int fn_801E333C(const TPauseManager *manager) {
    switch (manager->field_0x34.field_0x0[1]) {
    case 0:
        return 1;
    case 1:
        return 3;
    case 2: {
        UnkManager_80074470 *stage = UnkManager_80074470::Instance();
        stage->field_0x10 = 2;
        if (lbl_8057D6A0.field_0xCC.field_0x59) {
            /* Entry 0 is used without a null test (0x801E33B8, USA). */
            UnkObject_800BB74C *route = UnkObject_800BB74C::Instance();
            route->field_0x0.field_0x30.field_0x70 =
                fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x20.field_0x0;
            UnkManager_80074470::Instance()->fn_80175EEC(10, true);
        } else {
            UnkManager_80074470::Instance()->fn_80175EEC(0x10, true);
        }
        return 4;
    }
    }
    return 1;
}

extern "C" void fn_801E32C4(TPauseManager *manager) {
    if (lbl_8057D6A0.field_0xCC.field_0x59 == 0) {
        /* The record is used without a null test (0x801E32FC, USA). */
        const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->FindRecord(-1);
        if (record->field_0x48 > 0) {
            fn_801FABE4(UnkManager_80109D64::Instance());
            fn_801FAF00(UnkManager_80109D64::Instance(), record->field_0x48,
                        manager->field_0x34.field_0x0[0], 0, 0);
        }
    }
}

extern "C" bool fn_801E3260(TPauseManager *manager) {
    /* The pad word must be 0 to 5: it indexes the element array unchecked at 0x801E3294 (USA). */
    u32 pad = UnkObjectSingleton_80051734::Instance()->field_0x11C[0];
    if (manager->field_0x4D) {
        if (HasButtons(*UnkObjectSingleton_80051734::Instance(), pad, 0x10)) {
            return true;
        }
    }
    return false;
}

extern "C" int fn_801E31E8(TPauseManager *manager) {
    switch (
        fn_802E58B4(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x13, manager->field_0x50, 0)) {
    case 2:
        UnkManager_80074470::Instance()->fn_80175EEC(7, true);
        return 1;
    case 1:
        return 2;
    }
    return 0;
}

extern "C" int fn_801E3120(TPauseManager *manager) {
    switch (
        fn_802E58B4(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x14, manager->field_0x50, 0)) {
    case 2: {
        UnkManager_80074470 *stage = UnkManager_80074470::Instance();
        stage->field_0x10 = 2;
        if (lbl_8057D6A0.field_0xCC.field_0x59) {
            /* Entry 0 is used without a null test (0x801E3194, USA). */
            UnkObject_800BB74C *route = UnkObject_800BB74C::Instance();
            route->field_0x0.field_0x30.field_0x70 =
                fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x20.field_0x0;
            UnkManager_80074470::Instance()->fn_80175EEC(10, true);
        } else {
            UnkManager_80074470::Instance()->fn_80175EEC(0x10, true);
        }
        return 1;
    }
    case 1:
        return 2;
    }
    return 0;
}

extern "C" void fn_801E30C4(TPauseManager *manager) {
    Fn8040D608Object *entry = fn_80177D1C()->fn_8040D4AC(0);
    if (entry != 0) {
        switch (entry->field_0x2) {
        case 0x47:
            manager->field_0x48 = 2;
            manager->field_0x30 = 8;
            break;
        }
    }
}

extern "C" void fn_801E2F88(TPauseManager *manager) {
    /* Entry 0 is used without a null test: the address of its field_0x20 is formed at 0x801E2FBC
     * (USA) and fn_8016EF84 reads through it. */
    if (lbl_8057D6A0.field_0xA8.field_0xA == 0 &&
        fn_8016EF84(&fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x20) > 0) {
        manager->field_0x3D = 1;
    } else {
        manager->field_0x3D = 0;
    }

    manager->field_0x34.field_0x0[1] = 0;
    manager->field_0x34.field_0x0[0] = UnkManager_8006D6A8::Instance()->m_selected;
    fn_801FABE4(UnkManager_80109D64::Instance());

    /* Moves the selection off a mission icon without an entry. The record is used without a null
     * test, and the selection from UnkManager_8006D6A8 must be 0 to 2: it indexes the record's
     * field_0x1C unchecked at 0x801E3014 (USA). */
    const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->FindRecord(-1);
    int selection = manager->field_0x34.field_0x0[0];
    if (record->field_0x1C[selection][1] == -1) {
        switch (selection) {
        case 0:
        case 1:
            manager->field_0x34.field_0x0[0] = selection + 1;
            break;
        default:
            manager->field_0x34.field_0x0[0]--;
            break;
        }
    }

    UnkTaskManager_8001C4F8::Instance()->Pause();
    lbl_8057D6A0.field_0x84 = 1;
    UnkManager_8003A840 *object = UnkManager_8003A840::Instance();
    object->field_0x180A = 1;
    manager->field_0x3E = 0;
    manager->field_0x40 = 0.2f;
    fn_801D520C(UnkSoundManagerSingleton_80053164::Instance());
    manager->field_0x4C = 1;
    UnkManager_80074470::Instance()->fn_80175EEC(5, true);
    lbl_8057D6A0.field_0xA8.field_0xD = 1;
}

extern "C" void fn_801E2F28(TPauseManager *manager) {
    UnkManager_8003A840 *object = UnkManager_8003A840::Instance();
    object->field_0x180A = 0;
    if (manager->field_0x4C) {
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE001, 0, 0);
        manager->field_0x4C = 0;
    }
}

extern "C" void fn_801E2EDC(TPauseManager *manager) {
    manager->field_0x48 = 2;
    lbl_8057D6A0.field_0x84 = 0;
    fn_801D51EC(UnkSoundManagerSingleton_80053164::Instance());
    lbl_8057D6A0.field_0xA8.field_0xD = 0;
}

extern "C" void fn_801E2E88(TPauseManager *manager) {
    lbl_8057D6A0.field_0x84 = 1;
    manager->field_0x30 = 7;
    manager->field_0x48 = 1;
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
    UnkManager_80074470::Instance()->fn_80175EEC(5, true);
}

extern "C" void fn_801E2E30(TPauseManager *manager) {
    lbl_8057D6A0.field_0x84 = 0;
    manager->field_0x30 = 1;
    manager->field_0x48 = 2;
    fn_80203970(&lbl_8057D6A0.field_0xA8, false);
    UnkManager_80074470::Instance()->fn_80175EEC(3, true);
}
