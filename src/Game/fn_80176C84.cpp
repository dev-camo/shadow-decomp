#include "Game/HandleUser.h"
#include "Game/PlayerManage.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkObject_8003A52C.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

/* Placeholder view of the manager returned by fn_80177D14 (USA 0x80177D14). Only the bytes
 * at 0x14 and 0x29 are accessed here; full size and class name are not established. */
struct UnkStageManager_80177D14 {
    /* 0x00 */ u8 field_0x0[0x14];
    /* 0x14 */ u8 field_0x14;
    /* 0x15 */ u8 field_0x15[0x29 - 0x15];
    /* 0x29 */ u8 field_0x29;
};
CHECK_OFFSETOF(UnkStageManager_80177D14, field_0x14, 0x14);
CHECK_OFFSETOF(UnkStageManager_80177D14, field_0x29, 0x29);

#if defined(VERSION_GUPE8P)
/* TBlockManage (class name from RTTI; inherits Task at +0x0 and HandleUser at +0x28).
 * Recovered view covering the fields checked by TStageInitalizeTask::fn_80176FE8. */
class TBlockManage : public Task, public HandleUser {
  public:
    /* 0x030 */ u8 field_0x30[0x40 - 0x30];
    /* 0x040 */ s32 field_0x40;
    /* 0x044 */ u8 field_0x44[0x978 - 0x44];
    /* 0x978 */ u8 field_0x978;
    /* 0x979 */ u8 field_0x979;
};
CHECK_OFFSETOF(TBlockManage, field_0x40, 0x40);
CHECK_OFFSETOF(TBlockManage, field_0x978, 0x978);
CHECK_OFFSETOF(TBlockManage, field_0x979, 0x979);
#endif

extern "C" {
/* External helpers (signatures inferred from call sites and callee bodies). */
int fn_802BEB68(void);
void fn_802BEB90(void);
UnkStageManager_80177D14 *fn_80177D14(void);
const Fn8040Vector3 *fn_8016F380(UnkManager_80079808 *manager, s32 index);
void fn_800B7F88(s32 playerId, const Fn8040Vector3 &pos, const Fn8040Vector3 &rot);
void fn_800B7E44(s32 playerId);
void fn_800AD298(s32 charId, s32 playerIdx, s32 unk);
void fn_8003ACA8(UnkObject_8003A52C *object, const Fn8040Vector3 *pos);
void fn_800452F8(bool enable);
#if defined(VERSION_GUPE8P)
UnkHandle_80039ED4 fn_80021C80(int index);
HandleUser *fn_80045A98(const UnkHandle_80039ED4 &handle);
#endif
}

const Fn8040Vector3 *fn_8016F360(UnkManager_80079808 *manager, s32 index);

extern s32 lbl_805EFC20;

const char *lbl_805E6970 = "TStageInitalizeTask";

/* TStageInitalizeTask (class name from RTTI, original spelling): waits for TBlockManage to
 * finish loading, spawns players, and marks stage initialization complete. Member names are
 * placeholders/inferred. */
class TStageInitalizeTask : public Task {
  public:
    TStageInitalizeTask(Task *parent, u32 pendingMask);
    virtual ~TStageInitalizeTask();
    virtual void Update(float dt);

    bool fn_80176FE8(bool spawnPlayers);

    /* 0x28 */ u32 m_pendingMask;
    /* 0x2C */ s32 m_waitFrames;
    /* 0x30 */ s32 m_countdown;
    /* 0x34 */ Fn8040Vector3 m_startPos;
    /* 0x40 */ u8 m_blockTriggered;
};
CHECK_SIZEOF(TStageInitalizeTask, 0x48);

extern "C" void fn_80176E84(bool useOffset);

TStageInitalizeTask::~TStageInitalizeTask() {}

TStageInitalizeTask::TStageInitalizeTask(Task *parent, u32 pendingMask) : Task(parent) {
    m_name = lbl_805E6970;
    m_pendingMask = pendingMask;
    m_blockTriggered = 0;
    m_waitFrames = 0;
    m_countdown = 0x1E;
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
    m_flags |= 0x100;
}

void TStageInitalizeTask::Update(float dt) {
    (void)dt;
    m_countdown--;
    if (m_countdown == 0) {
        fn_800452F8(false);
    }
    if (m_blockTriggered == 0 && (m_pendingMask & 3) != 0) {
        if (lbl_8051CE88[0] != 0) {
            m_startPos = *fn_8016F380(fn_80079808(), 0);
            fn_8003ACA8(lbl_8051CE88[0], &m_startPos);
            fn_8003A52C(lbl_8051CE88[0]);
            m_blockTriggered = 1;
        } else {
            return;
        }
    }
    if ((m_pendingMask & 1) != 0) {
        if (fn_80176FE8(true)) {
            m_pendingMask &= ~1U;
        }
    }
    if ((m_pendingMask & 2) != 0) {
        if (fn_80176FE8(false)) {
            m_pendingMask &= ~2U;
        }
    }
    if (m_pendingMask == 0) {
        m_waitFrames++;
        if (m_waitFrames >= 3) {
            UnkStageManager_80177D14 *stageMgr = fn_80177D14();
            if (stageMgr != 0) {
                stageMgr->field_0x14 = 1;
                fn_802BEB90();
                fn_800A8D9C(fn_80074194());
                fn_800A8DFC(fn_80074194());
            }
            lbl_805EFC20 = 1;
            m_flags |= 1;
        }
    }
}

/* Polls block readiness and, when ready, optionally spawns players and updates the block target
 * position. Native input requirements on the ready path:
 * - When spawnPlayers is true, fn_80176C3C must return a non-null stage record for
 *   lbl_8057D6A0.field_0xA8.field_0x0 (dereferenced immediately without a null check).
 * - On the ready path in every region, lbl_8051CE88[0] must hold a live object: fn_8003ACA8
 *   stores through its first argument without a null check, and in USA (GUPE8P) the readiness
 *   check tests the handle-derived TBlockManage pointer rather than lbl_8051CE88[0]. */
bool TStageInitalizeTask::fn_80176FE8(bool spawnPlayers) {
#if defined(VERSION_GUPE8P)
    UnkHandle_80039ED4 handle = fn_80021C80(0);
    TBlockManage *block = dynamic_cast<TBlockManage *>(fn_80045A98(handle));
#else
    UnkObject_8003A52C *block = lbl_8051CE88[0];
#endif
    if (block != 0 && block->field_0x979 != 0 &&
        (block->field_0x978 | (block->field_0x40 != 0)) == 0) {
        if (spawnPlayers == true) {
            const UnkRecord_80176C3C *record =
                fn_80176C3C(fn_800B74B4(), lbl_8057D6A0.field_0xA8.field_0x0);
            if ((record->field_0x8 & 4) == 0) {
                fn_800AD298(0xE, 0, 0);
            } else {
                s32 char0 = lbl_8057D6A0.field_0x13C;
                s32 char1 = lbl_8057D6A0.field_0x140;
                if (char0 > 0x13 || char0 < 0xE) {
                    char0 = 0xE;
                }
                if (char1 > 0x13 || char1 < 0xE) {
                    char1 = 0xE;
                }
                fn_800AD298(char0, 0, 0);
                fn_800AD298(char1, 1, 1);
            }
            fn_80176E84(spawnPlayers);
        }
        const UnkRecord_80176C3C *current = fn_80176C3C(fn_800B74B4(), -1);
        if (current != 0 && (current->field_0x8 & 8) != 0) {
            fn_800B7E44(lbl_805EE588);
        }
        fn_8003ACA8(lbl_8051CE88[0], 0);
        return true;
    }
    return false;
}

extern "C" void fn_80176E84(bool useOffset) {
    UnkManager_80079808 *manager = fn_80079808();
    if (fn_80177D14()->field_0x29 != 0 || lbl_8057D6A0.field_0x126 != 0) {
        Fn8040Vector3 pos(-100000.0f, -100000.0f, -100000.0f);
        fn_800B7F88(lbl_805EE588, pos, *fn_8016F360(manager, lbl_805EE588));
    } else if (useOffset == true) {
        fn_800B7F88(lbl_805EE588, *fn_8016F380(manager, lbl_805EE588),
                    *fn_8016F360(manager, lbl_805EE588));

        const Fn8040Vector3 &pos1 =
            *fn_8016F380(manager, lbl_805E4968) + Fn8040Vector3(10.0f, 0.0f, 0.0f);
        fn_800B7F88(lbl_805E4968, pos1, *fn_8016F360(manager, lbl_805E4968));
    } else {
        fn_800B7F88(lbl_805EE588, *fn_8016F380(manager, lbl_805EE588),
                    *fn_8016F360(manager, lbl_805EE588));
        fn_800B7F88(lbl_805E4968, *fn_8016F380(manager, lbl_805E4968),
                    *fn_8016F360(manager, lbl_805E4968));
    }
}

/* TStageKeyNoInput (class name from RTTI): idle-timeout task that resets its timer on input
 * and requests stage action 0x10 when the timeout elapses. Member names are inferred. */
class TStageKeyNoInput : public Task {
  public:
    TStageKeyNoInput(Task *parent, float timeout);
    virtual ~TStageKeyNoInput();
    virtual void Update(float dt);

    /* 0x28 */ float m_elapsed;
    /* 0x2C */ float m_timeout;
    /* 0x30 */ s32 m_delayFrames;
};
CHECK_SIZEOF(TStageKeyNoInput, 0x38);

TStageKeyNoInput::TStageKeyNoInput(Task *parent, float timeout) : Task(parent) {
    m_name = "TStageKeyNoInput";
    m_timeout = timeout;
    m_elapsed = 0.0f;
    m_delayFrames = 0x3C;
    m_flags |= 0x100;
}

void TStageKeyNoInput::Update(float dt) {
    if (fn_802BEB68() != 0) {
        return;
    }
    if (m_delayFrames == 0) {
        if ((fn_80051734()->GetElement(4).field_0x0 & 1) != 1 &&
            (fn_80051734()->GetElement(4).field_0x0 & 2) != 2 &&
            (fn_80051734()->GetElement(4).field_0x0 & 8) != 8 &&
            (fn_80051734()->GetElement(4).field_0x0 & 0x10) != 0x10 &&
            0.0f == fn_80051734()->GetElement(4).field_0x10 &&
            0.0f == fn_80051734()->GetElement(4).field_0x14) {
            m_elapsed += dt;
            if (m_elapsed >= m_timeout) {
                UnkManager_80074470 *manager = fn_80074470();
                manager->field_0x10 = 2;
                fn_80074470()->fn_80175EEC(0x10, false);
                m_flags |= 1;
            }
        } else {
            m_elapsed = 0.0f;
        }
    } else {
        m_delayFrames--;
    }
}

TStageKeyNoInput::~TStageKeyNoInput() {}
