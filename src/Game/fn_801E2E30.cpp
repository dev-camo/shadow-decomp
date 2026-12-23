/* Game/fn_801E2E30.cpp (placeholder file name): TPauseManager, the task that opens and runs the
 * pause menu. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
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

/* While it is set, PAUSE_STATE_DISABLED calls fn_801E2E88 and PAUSE_STATE_SUSPENDED calls
 * fn_801E2E30; Update clears it at the end of each frame it runs the state machine, and nothing in
 * this file sets it (placeholder name). */
static bool lbl_805EF9F0;

TPauseManager *TPauseManager::s_instance;

/* The file has Min, Max and Clamp of its own (0x801E40D0 to 0x801E4133 in USA (GUPE8P)). With
 * the shared ones of Game/MinMax.h the linker would have kept an earlier file's copy of Max
 * (0x80088094). The PS2 release (SLUS-21261) has separate ones for this file too, at 0x2D09E0.
 * They are templates, because GC/2.7 would expand an ordinary Min into Clamp. The names and the
 * unnamed namespace are inferred. */
namespace {

template <typename T> const T &Min(const T &a, const T &b) {
    return a < b ? a : b;
}

template <typename T> const T &Max(const T &a, const T &b) {
    return a < b ? b : a;
}

template <typename T> const T &Clamp(const T &value, const T &low, const T &high) {
    return Min(Max(value, low), high);
}

} // namespace

/* Tests all requested button bits (name inferred). The unchecked pad index must be 0 to 5.
 * Matching workaround: with direct subscripts, the final 0x10 test in fn_801E3404 uses an
 * indexed load where the original adds the pad offset first. Revisit when the original pad
 * interface is known. */
static inline bool HasButtons(const UnkObject_80051734 &input, u32 pad, u32 mask) {
    return (input.field_0x28[pad].field_0x8 & mask) == mask;
}

TPauseManager::TPauseManager(Task *parent) : Task(parent) {
    field_0x3C = 0;
    field_0x3D = 1;
    field_0x3E = 1;
    field_0x40 = 0.0f;
    field_0x44 = 0;
    field_0x46 = -1;
    m_request = REQUEST_NONE;
    field_0x4C = 0;
    field_0x4D = 1;
    field_0x54 = -1;
    m_name = lbl_805E8D18;
    SetUpdateWhilePaused();
    Disable();
}

TPauseManager::~TPauseManager() {}

/* The parent is fetched only when the allocation succeeds; when it fails, the null result is
 * stored and the next call tries again. */
void TPauseManager::fn_801E3F24() {
    if (s_instance == 0) {
        s_instance = new TPauseManager(UnkTaskManager_8001C4F8::Instance()->GetLayer(0));
    }
}

void TPauseManager::fn_801E3EC4() {
    switch (m_request) {
    case REQUEST_PAUSE:
        UnkTaskManager_8001C4F8::Instance()->Pause();
        break;
    case REQUEST_RESUME:
        UnkTaskManager_8001C4F8::Instance()->Resume();
        break;
    }
    m_request = REQUEST_NONE;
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

    UnkPauseState state = m_status.state;
    switch (state) {
    case PAUSE_STATE_READY: {
        /* fn_801E3A28 returns 0 or 1 here, or field_0x54; the clamp keeps the state one of the
         * menu's two. */
        int pad = fn_801E3A28();
        if (pad >= 0) {
            pad = Clamp(pad, 0, 1);
            fn_801E2F88();
            m_status.state = static_cast<UnkPauseState>(PAUSE_STATE_MENU_PAD_1 + pad);
            m_status.selections.field_0x0[1] = 0;
        }
        break;
    }
    case PAUSE_STATE_CLOSING:
        if (!fn_803560C8(1, field_0x50)) {
            fn_801E2EDC();
            m_status.state = PAUSE_STATE_READY;
            UnkManager_80074470::Instance()->fn_80175EEC(3, true);
        }
        break;
    case PAUSE_STATE_DISABLED:
        if (lbl_805EF9F0) {
            fn_801E2E88();
        }
        break;
    case PAUSE_STATE_MENU_PAD_1:
    case PAUSE_STATE_MENU_PAD_2:
        if (state != PAUSE_STATE_MENU_PAD_1) {
            field_0x50 = UnkObjectSingleton_80051734::Instance()->field_0x11C[1];
        } else {
            field_0x50 = UnkObjectSingleton_80051734::Instance()->field_0x11C[0];
        }
        switch (fn_801E3404()) {
        case 1:
            fn_801E2F28();
            m_status.state = PAUSE_STATE_CLOSING;
            break;
        case 2:
            m_status.state = PAUSE_STATE_STORY_ROUTE;
            break;
        case 3:
            fn_801E2F28();
            fn_801E2EDC();
            UnkManager_80074470::Instance()->fn_80175EEC(7, true);
            m_status.state = PAUSE_STATE_READY;
            break;
        case 4:
            /* Entry 2 of the pause text: fn_801E333C has already requested the action. */
            break;
        }
        break;
    case PAUSE_STATE_STORY_ROUTE:
        if (fn_801E3260()) {
            m_status.state = PAUSE_STATE_MENU_PAD_1;
        }
        break;
    case PAUSE_STATE_CONFIRM_RESTART:
        switch (fn_801E31E8()) {
        case 1:
            fn_801E2F28();
            fn_801E2EDC();
            m_status.state = PAUSE_STATE_READY;
            break;
        case 2: {
            UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
            if (field_0x50 == object->field_0x11C[1]) {
                m_status.state = PAUSE_STATE_MENU_PAD_2;
            } else {
                m_status.state = PAUSE_STATE_MENU_PAD_1;
            }
            break;
        }
        }
        break;
    case PAUSE_STATE_CONFIRM_QUIT:
        switch (fn_801E3120()) {
        case 1:
            fn_801E2F28();
            fn_801E2EDC();
            m_status.state = PAUSE_STATE_READY;
            break;
        case 2: {
            UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
            if (field_0x50 == object->field_0x11C[1]) {
                m_status.state = PAUSE_STATE_MENU_PAD_2;
            } else {
                m_status.state = PAUSE_STATE_MENU_PAD_1;
            }
            break;
        }
        }
        break;
    case PAUSE_STATE_SUSPENDED:
        if (lbl_805EF9F0) {
            fn_801E2E30();
        } else {
            fn_801E30C4();
        }
        break;
    case PAUSE_STATE_STEP:
        m_request = REQUEST_PAUSE;
        m_status.state = PAUSE_STATE_SUSPENDED;
        break;
    }

    lbl_805EF9F0 = false;
    field_0x54 = -1;
}

void TPauseManager::fn_801E3B40(u32 pad) {
    if (UnkManager_80074470::Instance()->field_0x8 == 3 &&
        UnkManager_80074470::Instance()->field_0xC == 0 &&
        fn_80044E10() == UnkManager_80044254::STATE_CLEAR &&
        m_status.state != PAUSE_STATE_DISABLED) {
        field_0x54 = UnkObjectSingleton_80051734::Instance()->field_0x11C[1] == pad ? 1 : 0;
    }
}

int TPauseManager::fn_801E3A28() {
    if (UnkManager_80074470::Instance()->field_0x8 != 3) {
        return -1;
    }
    if (UnkManager_80074470::Instance()->field_0xC != 0) {
        return -1;
    }
    if (fn_80044E10() != UnkManager_80044254::STATE_CLEAR) {
        return -1;
    }
    if (m_status.state == PAUSE_STATE_DISABLED) {
        return -1;
    }

    /* Both pad words at 0x11C must be 0 to 5: they index the element array unchecked at
     * 0x801E3AB4 and 0x801E3B00 (USA). */
    u32 pad = UnkObjectSingleton_80051734::Instance()->field_0x11C[0];
    if (field_0x4D) {
        if (HasButtons(*UnkObjectSingleton_80051734::Instance(), pad, 0x400)) {
            return 0;
        }
    }
    if (lbl_8057D6A0.field_0xA8.field_0xA) {
        pad = UnkObjectSingleton_80051734::Instance()->field_0x11C[1];
        if (field_0x4D) {
            if (HasButtons(*UnkObjectSingleton_80051734::Instance(), pad, 0x400)) {
                return 1;
            }
        }
    }

    if (field_0x54 >= 0) {
        return field_0x54;
    }
    return -1;
}

int TPauseManager::fn_801E3404() {
    if (field_0x4D == 0 ||
        !fn_802E5810(
            Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance()) ||
        UnkManager_80074470::Instance()->field_0x8 == 10) {
        return 0;
    }

    /* Word 0 of m_status.selections must be 0 to 2: word 0 - 1 (raised to 0 only when negative)
     * and word 0 + 1 (lowered to 2 only when above it) index the record's field_0x1C unchecked at
     * 0x801E36BC and 0x801E378C (USA). This record and those of the later FindRecord calls are
     * used without a null test (first at 0x801E36BC, 0x801E378C, 0x801E3944, 0x801E3814,
     * 0x801E382C and 0x801E38D4). The pad's word at 0x11C of UnkObject_80051734 must be 0 to 5: it
     * indexes the element array unchecked (first at 0x801E3490). */
    const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->FindRecord(-1);
    u32 pad;
    if (m_status.state != PAUSE_STATE_MENU_PAD_1) {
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
        m_status.selections.field_0x0[1]++;
        if (field_0x3D == 0 && m_status.selections.field_0x0[1] == 1) {
            m_status.selections.field_0x0[1] = 2;
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, 0);
        } else if (m_status.selections.field_0x0[1] >= 3) {
            m_status.selections.field_0x0[1] = 2;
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
            m_status.selections.field_0x0[1]--;
            if (field_0x3D == 0 && m_status.selections.field_0x0[1] == 1) {
                m_status.selections.field_0x0[1] = 0;
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, 0);
            } else if (m_status.selections.field_0x0[1] < 0) {
                m_status.selections.field_0x0[1] = 0;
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
                int selection = m_status.selections.field_0x0[0];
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
                    m_status.selections.field_0x0[0] = next;
                    m_status.selections.field_0x0[1] = 0;
                    fn_801E32C4();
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
                    int selection = m_status.selections.field_0x0[0];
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
                        m_status.selections.field_0x0[0] = next;
                        m_status.selections.field_0x0[1] = 0;
                        fn_801E32C4();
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
        if (lbl_8057D6A0.field_0x38.rom >= ROM_ALPHA ||
            lbl_8057D6A0.field_0x38.rom < ROM_E3_MEDIA) {
            return 2;
        }
    } else if (fn_80356260(0, pad)) {
        return fn_801E333C();
    } else if (fn_80356260(1, pad)) {
        if (m_status.selections.field_0x0[1] == 0) {
            if (lbl_8057D6A0.field_0xA8.field_0x9 != 0 ||
                (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 0x10) != 0) {
                return fn_801E333C();
            }

            int selection = m_status.selections.field_0x0[0];
            boost::shared_ptr<Mission::Mission> mission =
                fn_800740E4(UnkManager_8006D6A8::Instance(), selection).lock();
            if (selection == 1 && record->field_0x1C[selection][1] == -1) {
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE005, 0, 0);
            } else if (selection != 1 && mission.get() != 0 && !mission->GetField0x14()) {
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE005, 0, 0);
            } else {
                UnkManager_8006D6A8::Instance()->fn_8016DE3C(
                    static_cast<UnkMissionType>(m_status.selections.field_0x0[0]));
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE003, 0, 0);
                return fn_801E333C();
            }
        } else {
            return fn_801E333C();
        }
    }
    return 0;
}

int TPauseManager::fn_801E333C() const {
    switch (m_status.selections.field_0x0[1]) {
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
            route->field_0x0.field_0x30.progress.field_0x70 =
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

void TPauseManager::fn_801E32C4() {
    if (lbl_8057D6A0.field_0xCC.field_0x59 == 0) {
        /* The record is used without a null test (0x801E32FC, USA). */
        const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->FindRecord(-1);
        if (record->field_0x48 > 0) {
            fn_801FABE4(UnkManager_80109D64::Instance());
            fn_801FAF00(UnkManager_80109D64::Instance(), record->field_0x48,
                        m_status.selections.field_0x0[0], 0, 0);
        }
    }
}

bool TPauseManager::fn_801E3260() {
    /* The pad word must be 0 to 5: it indexes the element array unchecked at 0x801E3294 (USA). */
    u32 pad = UnkObjectSingleton_80051734::Instance()->field_0x11C[0];
    if (field_0x4D) {
        if (HasButtons(*UnkObjectSingleton_80051734::Instance(), pad, 0x10)) {
            return true;
        }
    }
    return false;
}

int TPauseManager::fn_801E31E8() {
    switch (
        fn_802E58B4(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x13, field_0x50, 0)) {
    case 2:
        UnkManager_80074470::Instance()->fn_80175EEC(7, true);
        return 1;
    case 1:
        return 2;
    }
    return 0;
}

int TPauseManager::fn_801E3120() {
    switch (
        fn_802E58B4(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x14, field_0x50, 0)) {
    case 2: {
        UnkManager_80074470 *stage = UnkManager_80074470::Instance();
        stage->field_0x10 = 2;
        if (lbl_8057D6A0.field_0xCC.field_0x59) {
            /* Entry 0 is used without a null test (0x801E3194, USA). */
            UnkObject_800BB74C *route = UnkObject_800BB74C::Instance();
            route->field_0x0.field_0x30.progress.field_0x70 =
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

void TPauseManager::fn_801E30C4() {
    Fn8040D608Object *entry = fn_80177D1C()->fn_8040D4AC(0);
    if (entry != 0) {
        switch (entry->field_0x2) {
        case 0x47:
            m_request = REQUEST_RESUME;
            m_status.state = PAUSE_STATE_STEP;
            break;
        }
    }
}

void TPauseManager::fn_801E2F88() {
    /* Entry 0 is used without a null test: the address of its field_0x20 is formed at 0x801E2FBC
     * (USA) and fn_8016EF84 reads through it. */
    if (lbl_8057D6A0.field_0xA8.field_0xA == 0 &&
        fn_8016EF84(&fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x20) > 0) {
        field_0x3D = 1;
    } else {
        field_0x3D = 0;
    }

    m_status.selections.field_0x0[1] = 0;
    m_status.selections.field_0x0[0] = UnkManager_8006D6A8::Instance()->m_selected;
    fn_801FABE4(UnkManager_80109D64::Instance());

    /* Moves the selection off a mission icon without an entry. The record is used without a null
     * test, and the selection from UnkManager_8006D6A8 must be 0 to 2: it indexes the record's
     * field_0x1C unchecked at 0x801E3014 (USA). */
    const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->FindRecord(-1);
    int selection = m_status.selections.field_0x0[0];
    if (record->field_0x1C[selection][1] == -1) {
        switch (selection) {
        case 0:
        case 1:
            m_status.selections.field_0x0[0] = selection + 1;
            break;
        default:
            m_status.selections.field_0x0[0]--;
            break;
        }
    }

    UnkTaskManager_8001C4F8::Instance()->Pause();
    lbl_8057D6A0.field_0x84 = 1;
    UnkManager_8003A840 *object = UnkManager_8003A840::Instance();
    object->field_0x180A = 1;
    field_0x3E = 0;
    field_0x40 = 0.2f;
    fn_801D520C(UnkSoundManagerSingleton_80053164::Instance());
    field_0x4C = 1;
    UnkManager_80074470::Instance()->fn_80175EEC(5, true);
    lbl_8057D6A0.field_0xA8.field_0xD = 1;
}

void TPauseManager::fn_801E2F28() {
    UnkManager_8003A840 *object = UnkManager_8003A840::Instance();
    object->field_0x180A = 0;
    if (field_0x4C) {
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE001, 0, 0);
        field_0x4C = 0;
    }
}

void TPauseManager::fn_801E2EDC() {
    m_request = REQUEST_RESUME;
    lbl_8057D6A0.field_0x84 = 0;
    fn_801D51EC(UnkSoundManagerSingleton_80053164::Instance());
    lbl_8057D6A0.field_0xA8.field_0xD = 0;
}

void TPauseManager::fn_801E2E88() {
    lbl_8057D6A0.field_0x84 = 1;
    m_status.state = PAUSE_STATE_SUSPENDED;
    m_request = REQUEST_PAUSE;
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
    UnkManager_80074470::Instance()->fn_80175EEC(5, true);
}

void TPauseManager::fn_801E2E30() {
    lbl_8057D6A0.field_0x84 = 0;
    m_status.state = PAUSE_STATE_READY;
    m_request = REQUEST_RESUME;
    fn_80203970(&lbl_8057D6A0.field_0xA8, false);
    UnkManager_80074470::Instance()->fn_80175EEC(3, true);
}
