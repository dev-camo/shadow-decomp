/* CRI ADX manager for the GameCube (adx_mgc.c, ADXGC Ver.1.30): runs the servers of the library
 * (svm.c) in threads of their own and provides the lock that the library uses.
 *
 * The vsync and the fs thread run once for each refresh of the screen. The mwidle thread does the
 * decoding: it goes to sleep when nothing is left to do, and the vsync thread wakes it up. The safe
 * thread runs only while somebody has the lock; it does nothing but count, and so keeps the threads
 * with a lower priority from running. The servers of the main group are run by the game
 * (ADXM_ExecMain). */
#include <dolphin/os.h>
#include <dolphin/vi.h>

#include "CRI/adx.h"
#include "CRI/adx_t.h"
#include "CRI/svm.h"
#include "layout_check.h"

#define ADXM_STACK_SIZE 0x2000
#define ADXM_SAFE_STACK_SIZE 0x1000

/* number of attempts to get the mwidle thread to its border */
#define ADXM_BORDER_RETRY 200000000

typedef struct {
    void (*func)(void *obj);
    void *obj;
} ADXM_CB;

CHECK_SIZEOF(ADXM_CB, 8);

/* volatile: ADXM_SetupThrd reads this pointer without using it, here and in the PlayStation 2
 * release (SLUS-21261, 0x13D1A0). */
const Char8 *const volatile adxgc_build = "\nADXGC Ver.1.30 Build:Feb 28 2005 15:49:04\n";

void (*adxgc_exec_svr)(void) = NULL; /* nothing here uses it */
Sint32 adxm_init_level = 0;
static ADXM_TPRM adxm_save_tprm = {0};

/* volatile: adxm_unlock loads the new value again before it tests it */
volatile Sint32 adxm_lock_level = 0;
Sint32 adxm_goto_border_flag = 0;
/* volatile: adxm_safe_proc loads and stores it in every round */
volatile Sint32 adxm_safe_cnt = 0;
Sint32 adxm_vsync_cnt = 0;
Sint32 adxm_fs_cnt = 0;
Sint32 adxm_mwidle_cnt = 0;
Sint32 adxm_mwidle_exec_flag = 0;
static Sint32 adxm_x24 = 0; /* nothing uses it; the name is made up */

/* called when the mwidle thread goes to sleep and when the vsync thread has woken it up */
ADXM_CB adxm_mwidle_sleep_cb = {0};

static Uint8 adxm_stack_safe[ADXM_SAFE_STACK_SIZE];
static Uint8 adxm_stack_vsync[ADXM_STACK_SIZE];
static Uint8 adxm_stack_fs[ADXM_STACK_SIZE];
static Uint8 adxm_stack_mwidle[ADXM_STACK_SIZE];

/* A thread runs as long as its first flag is 1 and sets the second one when it ends. The function
 * that ends the threads (ADXM_ShutdownThrd) is not in this game. volatile: shared by the
 * threads. */
volatile Sint32 adxm_safe_act;
volatile Sint32 adxm_safe_end;
volatile Sint32 adxm_mwidle_act;
volatile Sint32 adxm_mwidle_end;
volatile Sint32 adxm_vsync_act;
volatile Sint32 adxm_vsync_end;
volatile Sint32 adxm_fs_act;
volatile Sint32 adxm_fs_end;

Sint32 adxm_set_prio;
Sint32 adxm_cur_prio;
OSThread adxm_safe_thread;
OSThread adxm_fs_thread;
OSThread adxm_vsync_thread;
OSThread adxm_mwidle_thread;
OSThread *adxm_main_thread;

void adxm_lock(void *obj);
void adxm_unlock(void *obj);
void adxm_goto_mwidle_border(void *obj);
void adxm_safe_proc(void);
void adxm_vsync_proc(void);
void adxm_fs_proc(void);
void adxm_mwidle_proc(void);

void ADXM_WaitVsync(void) {
    VIWaitForRetrace();
}

/* Runs the servers of the main group; the game has to call this function regularly. */
Sint32 ADXM_ExecMain(void) {
    return SVM_ExecSvrMain();
}

/* The library's lock: gives the thread that takes it a priority above that of the others and starts
 * the safe thread. */
void adxm_lock(void *obj) {
    BOOL enabled;
    OSThread *thread;
    Sint32 prio;

    if (adxm_lock_level == 0) {
        enabled = OSDisableInterrupts();
        OSDisableScheduler();
        adxm_set_prio = 1;
        thread = OSGetCurrentThread();
        prio = OSGetThreadPriority(thread);
        OSSetThreadPriority(thread, adxm_save_tprm.prio_lock);
        adxm_cur_prio = prio;
        adxm_set_prio = 0;
        OSEnableScheduler();
        OSRestoreInterrupts(enabled);
        OSResumeThread(&adxm_safe_thread);
    }
    adxm_lock_level++;
}

void adxm_unlock(void *obj) {
    OSThread *thread;

    adxm_lock_level--;
    if (adxm_lock_level == 0) {
        thread = OSGetCurrentThread();
        OSSuspendThread(&adxm_safe_thread);
        OSSetThreadPriority(thread, adxm_cur_prio);
    }
}

/* Waits until the mwidle thread is between two passes over its servers. */
void adxm_goto_mwidle_border(void *obj) {
    Sint32 i;

    if (adxm_mwidle_end == 1) {
        return;
    }
    adxm_goto_border_flag = 1;
    OSSetThreadPriority(&adxm_mwidle_thread, adxm_save_tprm.prio_lock);
    for (i = 0; i < ADXM_BORDER_RETRY; i++) {
        OSResumeThread(&adxm_mwidle_thread);
        if (adxm_goto_border_flag == 0) {
            break;
        }
    }
    if (i == ADXM_BORDER_RETRY) {
        SVM_CallErr1("1060102: Internal Error: adxm_goto_mwidle_border");
    }
    OSSetThreadPriority(&adxm_mwidle_thread, adxm_save_tprm.prio_mwidle);
}

void adxm_safe_proc(void) {
    while (adxm_safe_act == 1) {
        adxm_safe_cnt++;
    }
    adxm_safe_end = 1;
}

void adxm_vsync_proc(void) {
    while (adxm_vsync_act == 1) {
        VIWaitForRetrace();
        adxm_vsync_cnt++;
        adxt_vsync_cnt++;
        SVM_ExecSvrVsync();
        if (adxm_mwidle_end == 0) {
            OSResumeThread(&adxm_mwidle_thread);
            if (adxm_mwidle_sleep_cb.func != NULL) {
                adxm_mwidle_sleep_cb.func(adxm_mwidle_sleep_cb.obj);
            }
        }
    }
    adxm_vsync_end = 1;
}

void adxm_fs_proc(void) {
    while (adxm_fs_act == 1) {
        VIWaitForRetrace();
        adxm_fs_cnt++;
        SVM_ExecSvrFs();
    }
    adxm_fs_end = 1;
}

void adxm_mwidle_proc(void) {
    while (adxm_mwidle_act == 1) {
        adxm_mwidle_cnt++;
        if (SVM_ExecSvrMwIdle() == 0 || adxm_goto_border_flag == 1) {
            if (adxm_goto_border_flag == 1) {
                adxm_goto_border_flag = 0;
                OSSetThreadPriority(&adxm_mwidle_thread, adxm_save_tprm.prio_mwidle);
            }
            if (adxm_mwidle_sleep_cb.func != NULL) {
                adxm_mwidle_sleep_cb.func(adxm_mwidle_sleep_cb.obj);
            }
            OSSuspendThread(&adxm_mwidle_thread);
        }
    }
    adxm_mwidle_end = 1;
}

/* The only function that sets adxm_mwidle_sleep_cb. Nothing in this game calls it, so the linker
 * dropped it. */
void ADXM_SetCbSleepMwIdle(void (*func)(void *obj), void *obj) {
    adxm_mwidle_sleep_cb.func = func;
    adxm_mwidle_sleep_cb.obj = obj;
}

/* Starts the threads. tprm can be NULL. */
void ADXM_SetupThrd(ADXM_TPRM *tprm) {
    adxgc_build;
    if (adxm_init_level == 0) {
        SVM_Init();
        SVM_SetCbLock(adxm_lock, NULL);
        SVM_SetCbUnlock(adxm_unlock, NULL);
        if (tprm == NULL) {
            adxm_save_tprm.prio_main = 16;
            adxm_save_tprm.prio_lock = 1;
            adxm_save_tprm.prio_safe = 8;
            adxm_save_tprm.prio_vsync = 12;
            adxm_save_tprm.prio_fs = 14;
            adxm_save_tprm.prio_mwidle = 24;
        } else {
            adxm_save_tprm = *tprm;
        }
        OSCreateThread(&adxm_safe_thread, (void *(*)(void *))adxm_safe_proc, NULL,
                       adxm_stack_safe + ADXM_SAFE_STACK_SIZE, ADXM_SAFE_STACK_SIZE,
                       adxm_save_tprm.prio_safe, OS_THREAD_ATTR_DETACH);
        OSCreateThread(&adxm_vsync_thread, (void *(*)(void *))adxm_vsync_proc, NULL,
                       adxm_stack_vsync + ADXM_STACK_SIZE, ADXM_STACK_SIZE,
                       adxm_save_tprm.prio_vsync, OS_THREAD_ATTR_DETACH);
        OSCreateThread(&adxm_fs_thread, (void *(*)(void *))adxm_fs_proc, NULL,
                       adxm_stack_fs + ADXM_STACK_SIZE, ADXM_STACK_SIZE, adxm_save_tprm.prio_fs,
                       OS_THREAD_ATTR_DETACH);
        OSCreateThread(&adxm_mwidle_thread, (void *(*)(void *))adxm_mwidle_proc, NULL,
                       adxm_stack_mwidle + ADXM_STACK_SIZE, ADXM_STACK_SIZE,
                       adxm_save_tprm.prio_mwidle, OS_THREAD_ATTR_DETACH);
        adxm_main_thread = OSGetCurrentThread();
        adxm_safe_act = adxm_vsync_act = adxm_mwidle_act = adxm_fs_act = 1;
        adxm_safe_end = adxm_vsync_end = adxm_mwidle_end = adxm_fs_end = 0;
        adxm_set_prio = 0;
        OSResumeThread(&adxm_vsync_thread);
        OSResumeThread(&adxm_fs_thread);
        OSResumeThread(&adxm_mwidle_thread);
        SVM_SetCbBdr(SVM_SVTYPE_MWIDLE, adxm_goto_mwidle_border, NULL);
    }
    adxm_init_level++;
}
