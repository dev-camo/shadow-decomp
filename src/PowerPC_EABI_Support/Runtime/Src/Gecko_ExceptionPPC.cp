#include "NMWException.h"
#include <exception>

namespace std {
void unexpected();
void terminate();

/* Thrown by __unexpected when a function's exception specification lists bad_exception. */
class bad_exception : public exception {
  public:
    bad_exception() {}
    virtual ~bad_exception() {}
    virtual const char *what() const {
        return "bad_exception";
    }
};
} // namespace std

extern char __throw_catch_compare(const char *throwtype, const char *catchtype,
                                  long *offset_result);
/* What a catch block holds while it runs: the thrown object, its type name and the destructor to
 * run when the block ends. Offsets from __end__catch (0x0 object, 0x8 destructor). */
/* A destructor as the exception tables and __throw pass it: called with the object and a flag
 * (-1 to destroy it completely, 0 in the partial cases). The flag's type is inferred: every call
 * loads a constant into r4, which does not show its width. */
typedef void (*DestructorFunc)(void *object, int flags);

struct CatchInfo {
    /* 0x00 */ void *location;
    /* 0x04 */ void *typeinfo;
    /* 0x08 */ DestructorFunc dtor;
    /* 0x0C */ void *sublocation;
    /* 0x10 */ long pointercopy;
    /* 0x14 */ void *stacktop;
};

/* An exception specification (the throw(...) list of a function): the number of listed types and
 * their mangled names. Offsets from __unexpected (count at 0x2, names from 0xC). */
struct ex_specification {
    /* 0x00 */ unsigned short flags;
    /* 0x02 */ unsigned short specs;
    /* 0x04 */ unsigned long pcoffset;
    /* 0x08 */ unsigned long cinfo_ref;
    /* 0x0C */ const char *spec[1];
};

/* True when the type name extype matches a type listed in spec. */
static inline int IsInSpecification(const char *extype, ex_specification *spec) {
    long offset;
    for (int i = 0; i < spec->specs; i++) {
        if (__throw_catch_compare(extype, spec->spec[i], &offset)) {
            return 1;
        }
    }
    return 0;
}

/* The state __throw saves for the unwinder: the callee-saved floating-point registers (each as a
 * double and as a paired single), the general registers, CR, the stack pointers and return
 * address at the throw, and the thrown object. Offsets from __throw (it starts at r1+0x18). */
struct ThrowContext {
    /* 0x000 */ struct {
        double d;
        float paired[2];
    } FPR[32];
    /* 0x200 */ long GPR[32];
    /* 0x280 */ long CR;
    /* 0x284 */ char *SP;
    /* 0x288 */ char *FP;
    /* 0x28C */ char *throwSP;
    /* 0x290 */ char *returnaddr;
    /* 0x294 */ char *throwtype;
    /* 0x298 */ void *location;
    /* 0x29C */ DestructorFunc dtor;
    /* 0x2A0 */ CatchInfo *catchinfo;
};

/* Where an exception record is found for a return address: the record, the start of the function
 * and its current action, plus the code, data and TOC bases of the module. */
struct ExceptionInfo {
    /* 0x00 */ unsigned short *exception_record;
    /* 0x04 */ char *current_function;
    /* 0x08 */ unsigned char *action_pointer;
    /* 0x0C */ char *code_section;
    /* 0x10 */ char *data_section;
    /* 0x14 */ char *TOC;
};

/* Walks the actions of one frame and then of the frames above it. */
struct ActionIterator {
    /* 0x00 */ ExceptionInfo info;
    /* 0x18 */ char *current_SP;
    /* 0x1C */ char *current_FP;
    /* 0x20 */ long current_R31;
};

/* Action kinds (the low seven bits of an action's first byte). */
typedef unsigned char exaction_type;

enum {
    EXACTION_ENDOFLIST = 0,
    EXACTION_BRANCH = 1,
    EXACTION_CATCHBLOCK = 12,
    EXACTION_ACTIVECATCHBLOCK = 13,
    EXACTION_SPECIFICATION = 15,
    EXACTION_CATCHBLOCK_32 = 16
};

struct ex_catchblock {
    /* 0x00 */ unsigned char action;
    /* 0x01 */ unsigned char unused[3];
    /* 0x04 */ char *catch_type;
    /* 0x08 */ unsigned short catch_pcoffset;
    /* 0x0A */ short cinfo_ref;
};

struct ex_activecatchblock {
    /* 0x00 */ unsigned char action;
    /* 0x01 */ unsigned char unused;
    /* 0x02 */ short cinfo_ref;
};

struct ex_catchblock_32 {
    /* 0x00 */ unsigned char action;
    /* 0x01 */ unsigned char unused[3];
    /* 0x04 */ char *catch_type;
    /* 0x08 */ unsigned long catch_pcoffset;
    /* 0x0C */ unsigned long cinfo_ref;
};

/* registered exception-table fragment (names from MSL's Gecko_ExceptionPPC.cp) */
typedef struct ProcessInfo {
    /* 0x00 */ struct __eti_init_info *exception_info;
    /* 0x04 */ char *TOC;
    /* 0x08 */ int active;
} ProcessInfo;
CHECK_SIZEOF(ProcessInfo, 0xC);

typedef struct FragmentSearchInfo {
    /* 0x00 */ ExceptionIndex *index_begin;
    /* 0x04 */ ExceptionIndex *index_end;
    /* 0x08 */ char *address_base; /* Set to 0 for single-segment DOLs; MWCC treats null-base
                                    * pointer arithmetic as plain address arithmetic from 0. */
    /* 0x0C */ unsigned int field_0xC;
    /* 0x10 */ unsigned char *relative_base;
    /* 0x14 */ unsigned int field_0x14;
    /* 0x18 */ char *toc;
    /* 0x1C */ int active;
} FragmentSearchInfo;
CHECK_SIZEOF(FragmentSearchInfo, 0x20);

typedef struct LongExceptionEntry {
    /* 0x00 */ unsigned int start;
    /* 0x04 */ unsigned short length;
    /* 0x06 */ unsigned short exception_offset;
} LongExceptionEntry;
CHECK_SIZEOF(LongExceptionEntry, 0x8);

typedef struct ShortExceptionEntry {
    /* 0x00 */ unsigned short start;
    /* 0x02 */ unsigned short end;
    /* 0x04 */ unsigned short exception_offset;
} ShortExceptionEntry;
CHECK_SIZEOF(ShortExceptionEntry, 0x6);

static void ExPPC_FindExceptionRecord(char *returnaddr, ExceptionInfo *info);
static void ExPPC_ThrowHandler(ThrowContext *context);
static void ExPPC_UnwindStack(ThrowContext *context, ExceptionInfo *info, void *catcher);
static char *ExPPC_PopStackFrame(ThrowContext *context, ExceptionInfo *info);
static exaction_type ExPPC_NextAction(ActionIterator *iter);
/* Jumps to a catch handler: restores the registers saved in context, sets the TOC (r2) and jumps
 * to address with the stack at the throw. The function name is inferred from what it does. */
// clang-format off
static asm void ExPPC_LongJump(register ThrowContext *context, register void *newRTOC,
                               register void *newPC) {
    nofralloc
    mr r8, newPC
    mr r2, newRTOC
    lwz r0, context->CR
    mtcrf 255, r0
    lmw r13, context->GPR[13]
    addi r7, r3, 0xe8
    psq_lx f14, 0, r7, 0, 0
    lfd f14, 0xe0(r3)
    addi r7, r3, 0xf8
    psq_lx f15, 0, r7, 0, 0
    lfd f15, 0xf0(r3)
    addi r7, r3, 0x108
    psq_lx f16, 0, r7, 0, 0
    lfd f16, 0x100(r3)
    addi r7, r3, 0x118
    psq_lx f17, 0, r7, 0, 0
    lfd f17, 0x110(r3)
    addi r7, r3, 0x128
    psq_lx f18, 0, r7, 0, 0
    lfd f18, 0x120(r3)
    addi r7, r3, 0x138
    psq_lx f19, 0, r7, 0, 0
    lfd f19, 0x130(r3)
    addi r7, r3, 0x148
    psq_lx f20, 0, r7, 0, 0
    lfd f20, 0x140(r3)
    addi r7, r3, 0x158
    psq_lx f21, 0, r7, 0, 0
    lfd f21, 0x150(r3)
    addi r7, r3, 0x168
    psq_lx f22, 0, r7, 0, 0
    lfd f22, 0x160(r3)
    addi r7, r3, 0x178
    psq_lx f23, 0, r7, 0, 0
    lfd f23, 0x170(r3)
    addi r7, r3, 0x188
    psq_lx f24, 0, r7, 0, 0
    lfd f24, 0x180(r3)
    addi r7, r3, 0x198
    psq_lx f25, 0, r7, 0, 0
    lfd f25, 0x190(r3)
    addi r7, r3, 0x1a8
    psq_lx f26, 0, r7, 0, 0
    lfd f26, 0x1a0(r3)
    addi r7, r3, 0x1b8
    psq_lx f27, 0, r7, 0, 0
    lfd f27, 0x1b0(r3)
    addi r7, r3, 0x1c8
    psq_lx f28, 0, r7, 0, 0
    lfd f28, 0x1c0(r3)
    addi r7, r3, 0x1d8
    psq_lx f29, 0, r7, 0, 0
    lfd f29, 0x1d0(r3)
    addi r7, r3, 0x1e8
    psq_lx f30, 0, r7, 0, 0
    lfd f30, 0x1e0(r3)
    addi r7, r3, 0x1f8
    psq_lx f31, 0, r7, 0, 0
    lfd f31, 0x1f0(r3)
    mtlr r8
    lwz r1, context->throwSP
    lwz r3, context->SP
    lwz r3, 0(r3)
    stw r3, 0(r1)
    blr
}
// clang-format on

/* Throws an exception: saves the caller's registers in a ThrowContext on the stack and hands it to
 * the unwinder, which does not return here. throwtype is the mangled type name of the object at
 * location; dtor destroys it. */
// clang-format off
extern "C" asm void __throw(char *throwtype, void *location, DestructorFunc dtor) {
    nofralloc
    stwu r1, -0x2c0(r1)
    mflr r0
    stw r0, 0x2c4(r1)
    stw r3, 0x8(r1)
    stw r4, 0xc(r1)
    stw r5, 0x10(r1)
    stmw r13, 0x24c(r1)
    stfd f14, 0xf8(r1)
    addi r3, r1, 0x100
    psq_stx f14, 0, r3, 0, 0
    stfd f15, 0x108(r1)
    addi r3, r1, 0x110
    psq_stx f15, 0, r3, 0, 0
    stfd f16, 0x118(r1)
    addi r3, r1, 0x120
    psq_stx f16, 0, r3, 0, 0
    stfd f17, 0x128(r1)
    addi r3, r1, 0x130
    psq_stx f17, 0, r3, 0, 0
    stfd f18, 0x138(r1)
    addi r3, r1, 0x140
    psq_stx f18, 0, r3, 0, 0
    stfd f19, 0x148(r1)
    addi r3, r1, 0x150
    psq_stx f19, 0, r3, 0, 0
    stfd f20, 0x158(r1)
    addi r3, r1, 0x160
    psq_stx f20, 0, r3, 0, 0
    stfd f21, 0x168(r1)
    addi r3, r1, 0x170
    psq_stx f21, 0, r3, 0, 0
    stfd f22, 0x178(r1)
    addi r3, r1, 0x180
    psq_stx f22, 0, r3, 0, 0
    stfd f23, 0x188(r1)
    addi r3, r1, 0x190
    psq_stx f23, 0, r3, 0, 0
    stfd f24, 0x198(r1)
    addi r3, r1, 0x1a0
    psq_stx f24, 0, r3, 0, 0
    stfd f25, 0x1a8(r1)
    addi r3, r1, 0x1b0
    psq_stx f25, 0, r3, 0, 0
    stfd f26, 0x1b8(r1)
    addi r3, r1, 0x1c0
    psq_stx f26, 0, r3, 0, 0
    stfd f27, 0x1c8(r1)
    addi r3, r1, 0x1d0
    psq_stx f27, 0, r3, 0, 0
    stfd f28, 0x1d8(r1)
    addi r3, r1, 0x1e0
    psq_stx f28, 0, r3, 0, 0
    stfd f29, 0x1e8(r1)
    addi r3, r1, 0x1f0
    psq_stx f29, 0, r3, 0, 0
    stfd f30, 0x1f8(r1)
    addi r3, r1, 0x200
    psq_stx f30, 0, r3, 0, 0
    stfd f31, 0x208(r1)
    addi r3, r1, 0x210
    psq_stx f31, 0, r3, 0, 0
    mfcr r3
    stw r3, 0x298(r1)
    lwz r3, 0x0(r1)
    lwz r4, 0x4(r3)
    stw r3, 0x29c(r1)
    stw r3, 0x2a4(r1)
    stw r4, 0x2a8(r1)
    lwz r3, 0x8(r1)
    stw r3, 0x2ac(r1)
    lwz r3, 0xc(r1)
    stw r3, 0x2b0(r1)
    lwz r3, 0x10(r1)
    stw r3, 0x2b4(r1)
    addi r3, r1, 0x18
    bl ExPPC_ThrowHandler
    nop
    lwz r0, 0x2c4(r1)
    mtlr r0
    addi r1, r1, 0x2c0
    blr
}
// clang-format on
static ProcessInfo fragmentinfo[1];

/* loop form as in MSL's Gecko_ExceptionPPC.cp */
int __register_fragment(struct __eti_init_info *init_info, char *toc) {
    ProcessInfo *entry;
    int i;

    for (i = 0, entry = fragmentinfo; i < 1; ++i, ++entry) {
        if (entry->active == 0) {
            entry->exception_info = init_info;
            entry->TOC = toc;
            entry->active = 1;
            return i;
        }
    }

    return -1;
}

void __unregister_fragment(int fragment_id) {
    if (fragment_id >= 0 && fragment_id < 1) {
        ProcessInfo *entry = &fragmentinfo[fragment_id];
        entry->exception_info = 0;
        entry->TOC = 0;
        entry->active = 0;
    }
}

/*
 * Observed parser boundaries: module iteration ends at text_size == 0, and module text ranges are
 * half-open. The index search masks 0x80000000 for the extent and uses that bit to choose an inline
 * table pointer or a relative_base offset; its broader format meaning is unknown. The current
 * comparisons accept both index endpoints. Header bit 3 selects the long-entry path; long records
 * begin at table+4, short records at table+2, and each list stops at start == 0. Both entry range
 * checks include their start and end values. Keep the numeric bits unnamed until their format is
 * established.
 */
/* Searches the registered fragment table for the module covering pc (separate static function in
 * the Metrowerks runtime source, inlined into ExPPC_FindExceptionRecord; kept inline because plain
 * static emits an out-of-line copy under this unit's flags). */
static inline int ExPPC_FindExceptionFragment(char *pc, FragmentSearchInfo *search_info) {
    ProcessInfo *registration = fragmentinfo;
    struct __eti_init_info *module;

    if (registration->active != 0) {
        module = registration->exception_info;
        /* the module table ends with an entry whose text_size is 0 */
        while (1) {
            if (module->text_size == 0) {
                break;
            }
            if (pc >= module->text_start && pc < module->text_start + module->text_size) {
                search_info->index_begin = module->index_begin;
                search_info->index_end = module->index_end;
                search_info->address_base = 0;
                search_info->field_0xC = 0;
                search_info->relative_base = 0;
                search_info->field_0x14 = 0;
                search_info->toc = registration->TOC;
                search_info->active = registration->active;
                return 1;
            }
            module++;
        }
    }
    return 0;
}

static void ExPPC_FindExceptionRecord(char *pc, ExceptionInfo *info) {
    ExceptionIndex *index;
    FragmentSearchInfo search;
    FragmentSearchInfo *search_info = &search;
    unsigned int pc_offset;
    unsigned int long_entry_end;
    LongExceptionEntry *long_entry;
    ShortExceptionEntry *short_entry;
    int middle;
    int low;
    int high;

    info->exception_record = 0;
    info->action_pointer = 0;

    if (!ExPPC_FindExceptionFragment(pc, search_info)) {
        return;
    }

    info->code_section = search_info->address_base;
    /* address_base is 0 here; MWCC compiles this as plain address arithmetic from base 0. */
    pc_offset = pc - search_info->address_base;
    info->data_section = (char *)search_info->relative_base;
    info->TOC = search_info->toc;
    low = 0;
    high = search_info->index_end - search_info->index_begin;
    /* Matching workaround: the explicit break retains the original top-of-loop exit test (129
     * instructions, matching 100%); a while (low <= high) loop emits 132 instructions. */
    for (;;) {
        if (low > high) {
            break;
        }
        middle = (low + high) / 2;
        index = search_info->index_begin + middle;
        if (pc_offset < index->start) {
            high = middle - 1;
        } else if (pc_offset > index->start + (index->size_and_flags & 0x7FFFFFFF)) {
            low = middle + 1;
        } else {
            /* address_base is 0 here; MWCC compiles this as plain address arithmetic from base 0. */
            info->current_function = search_info->address_base + index->start;
            info->exception_record =
                ((index->size_and_flags >> 31) != 0)
                    ? (unsigned short *)&index->exception_table
                    : (unsigned short *)(search_info->relative_base + index->exception_table);
            pc_offset -= index->start;

            if (((*info->exception_record >> 3) & 1) != 0) {
                long_entry = (LongExceptionEntry *)((unsigned char *)info->exception_record + 4);

                while (long_entry->start != 0) {
                    long_entry_end = long_entry->start + long_entry->length * 4;
                    if (long_entry->start <= pc_offset && long_entry_end >= pc_offset) {
                        info->action_pointer =
                            (unsigned char *)info->exception_record + long_entry->exception_offset;
                        return;
                    }
                    long_entry++;
                }
            } else {
                short_entry = (ShortExceptionEntry *)((unsigned char *)info->exception_record + 2);

                while (short_entry->start != 0) {
                    if (short_entry->start <= pc_offset && short_entry->end >= pc_offset) {
                        info->action_pointer =
                            (unsigned char *)info->exception_record + short_entry->exception_offset;
                        return;
                    }
                    short_entry++;
                }
            }
            return;
        }
    }
}

/* Steps iter to the next action. At the end of a frame's list it moves to the calling frame:
 * restores r31 from the frame when the function saved it, finds the caller's exception record and
 * sets the caller's stack and frame pointers. Branch actions are followed. Returns the kind of the
 * new current action. */
static exaction_type ExPPC_NextAction(ActionIterator *iter) {
    char *SP;

    for (;;) {
        if (iter->info.action_pointer == 0 || (*iter->info.action_pointer & 0x80) != 0) {
            /* End of this frame's actions: continue in the caller. */
            unsigned short flags = *iter->info.exception_record;
            SP = *(char **)iter->current_SP;
            if ((flags >> 11) != 0) {
                iter->current_R31 = *(long *)(SP - ((flags >> 3) & 0xF8) - 4);
            }
            ExPPC_FindExceptionRecord(*(char **)(SP + 4), &iter->info);
            if (iter->info.exception_record == 0) {
                std::terminate();
            }
            iter->current_SP = SP;
            iter->current_FP = ((*iter->info.exception_record >> 4) & 1) ? (char *)iter->current_R31
                                                                         : iter->current_SP;
            if (iter->info.action_pointer == 0) {
                continue;
            }
        } else {
            switch (*iter->info.action_pointer) {
            case 2:
                iter->info.action_pointer += 8;
                break;
            case 3:
                iter->info.action_pointer += 0xC;
                break;
            case 4:
                iter->info.action_pointer += 8;
                break;
            case 5:
                iter->info.action_pointer += 0xC;
                break;
            case 6:
            case 7:
                iter->info.action_pointer += 0xC;
                break;
            case 8:
                iter->info.action_pointer += 0x10;
                break;
            case 9:
                iter->info.action_pointer += 0x14;
                break;
            case 10:
                iter->info.action_pointer += 8;
                break;
            case 11:
                iter->info.action_pointer += 0xC;
                break;
            case EXACTION_CATCHBLOCK:
                iter->info.action_pointer += 0xC;
                break;
            case EXACTION_CATCHBLOCK_32:
                iter->info.action_pointer += 0x10;
                break;
            case EXACTION_ACTIVECATCHBLOCK:
                iter->info.action_pointer += 4;
                break;
            case EXACTION_SPECIFICATION:
                iter->info.action_pointer +=
                    0xC + ((ex_specification *)iter->info.action_pointer)->specs * 4;
                break;
            default:
                std::terminate();
            }
        }

        exaction_type action = *iter->info.action_pointer & 0x7F;
        if (action == EXACTION_BRANCH) {
            iter->info.action_pointer = (unsigned char *)iter->info.exception_record +
                                        *(unsigned short *)(iter->info.action_pointer + 2);
            return *iter->info.action_pointer & 0x7F;
        }
        return action;
    }
}

/* One saved floating-point register as __throw stores it: the double and the paired single. */
struct SavedFPR {
    double d;
    float paired[2];
};

/* Pops one frame for the unwinder: reloads the callee-saved registers that the frame's function
 * saved (the counts are in its exception record header) into context, moves context to the
 * caller's stack frame and returns the frame's return address. Functions that use paired singles
 * save each FPR as 16 bytes, others as 8. */
static char *ExPPC_PopStackFrame(ThrowContext *context, ExceptionInfo *info) {
    char *SP = *(char **)context->SP;
    int pairedSingles = (*info->exception_record >> 1) & 1;
    int savedFPRs = (*info->exception_record >> 6) & 0x1F;
    int savedGPRs;
    int i;
    int j;
    SavedFPR *pairedArea;
    double *fprArea;
    long *gprArea;

    /* The FPRs are saved at the top of the frame, the GPRs right below them. */
    if (pairedSingles) {
        pairedArea = (SavedFPR *)SP - savedFPRs;
        fprArea = (double *)pairedArea;
    } else {
        fprArea = (double *)SP - savedFPRs;
    }

    if (pairedSingles) {
        for (i = 32 - savedFPRs, j = 0; i < 32; i++, j++) {
            context->FPR[i].paired[0] = pairedArea[j].paired[0];
            context->FPR[i].paired[1] = pairedArea[j].paired[1];
            context->FPR[i].d = pairedArea[j].d;
        }
    } else {
        for (i = 32 - savedFPRs, j = 0; i < 32; i++, j++) {
            context->FPR[i].d = fprArea[j];
        }
    }

    savedGPRs = *info->exception_record >> 11;
    /* In one expression, the compiler would use other registers. */
    gprArea = (long *)fprArea;
    gprArea -= savedGPRs;
    for (i = 32 - savedGPRs, j = 0; i < 32; i++, j++) {
        context->GPR[i] = gprArea[j];
    }

    context->SP = SP;
    return *(char **)(SP + 4);
}

typedef void (*DeleteFunc)(void *object);

/* The clean-up action records, by kind. In the flags byte, bit 7 says the condition (or, without
 * a condition, the object pointer) is a saved register rather than a frame slot, and bit 6 says
 * the same for the object pointer of the conditional kinds. */
struct ex_destroylocal { /* kind 2 */
    unsigned char action;
    unsigned char unused;
    short local;
    DestructorFunc dtor;
};

struct ex_destroylocalcond { /* kind 3 */
    unsigned char action;
    unsigned char flags;
    short cond;
    short local;
    short unused;
    DestructorFunc dtor;
};

struct ex_destroylocalpointer { /* kind 4 */
    unsigned char action;
    unsigned char flags;
    short pointer;
    DestructorFunc dtor;
};

struct ex_destroylocalarray { /* kind 5 */
    unsigned char action;
    unsigned char unused;
    short localarray;
    unsigned short elements;
    unsigned short element_size;
    DestructorFunc dtor;
};

struct ex_destroymember { /* kinds 6 and 7 */
    unsigned char action;
    unsigned char flags;
    short objectptr;
    long offset;
    DestructorFunc dtor;
};

struct ex_destroymembercond { /* kind 8 */
    unsigned char action;
    unsigned char flags;
    short cond;
    short objectptr;
    short unused;
    long offset;
    DestructorFunc dtor;
};

struct ex_destroymemberarray { /* kind 9 */
    unsigned char action;
    unsigned char flags;
    short objectptr;
    long offset;
    long elements;
    long element_size;
    DestructorFunc dtor;
};

struct ex_deletepointer { /* kind 10 */
    unsigned char action;
    unsigned char flags;
    short objectptr;
    DeleteFunc deletefunc;
};

struct ex_deletepointercond { /* kind 11 */
    unsigned char action;
    unsigned char flags;
    short cond;
    short objectptr;
    short unused;
    DeleteFunc deletefunc;
};

/* Read a pointer or a "constructed" flag (a local_cond_type, or a vbase_ctor_arg_type for a
 * virtual base) an action refers to: from a saved register when
 * inRegister is set, otherwise from the frame slot at where. Macros, so that where is read only on
 * the path that uses it. */
#define EXPPC_POINTER(context, inRegister, where)                                                  \
    ((inRegister) ? (char *)(context)->GPR[where] : *(char **)((context)->FP + (where)))
#define EXPPC_CONDITION(type, context, inRegister, where)                                          \
    ((inRegister) ? (type)(context)->GPR[where] : *(type *)((context)->FP + (where)))

/* Runs the clean-up actions (destructors, deletes, ended catch blocks) of every frame between the
 * throw and catcher, popping frames as their action lists end. exception_terminate makes the
 * compiler end the program if one of them throws (action kind 14 in the exception table). */
static void ExPPC_UnwindStack(ThrowContext *context, ExceptionInfo *info, void *catcher) {
    exaction_type kind;

#pragma exception_terminate
    for (;;) {
        if (info->action_pointer == 0) {
            ExPPC_FindExceptionRecord(ExPPC_PopStackFrame(context, info), info);
            if (info->exception_record == 0) {
                std::terminate();
            }
            context->FP =
                ((*info->exception_record >> 4) & 1) ? (char *)context->GPR[31] : context->SP;
            continue;
        }

        unsigned char *action = info->action_pointer;
        kind = *action;
        switch (kind & 0x7F) {
        case EXACTION_BRANCH:
            info->action_pointer =
                (unsigned char *)info->exception_record + *(unsigned short *)(action + 2);
            break;
        case 2: {
            ex_destroylocal *ex = (ex_destroylocal *)action;
            ex->dtor(context->FP + ex->local, -1);
            info->action_pointer += sizeof(ex_destroylocal);
            break;
        }
        case 3: {
            ex_destroylocalcond *ex = (ex_destroylocalcond *)action;
            if (EXPPC_CONDITION(local_cond_type, context, ex->flags >> 7, ex->cond)) {
                ex->dtor(context->FP + ex->local, -1);
            }
            info->action_pointer += sizeof(ex_destroylocalcond);
            break;
        }
        case 4: {
            ex_destroylocalpointer *ex = (ex_destroylocalpointer *)action;
            ex->dtor(EXPPC_POINTER(context, ex->flags >> 7, ex->pointer), -1);
            info->action_pointer += sizeof(ex_destroylocalpointer);
            break;
        }
        case 5: {
            ex_destroylocalarray *ex = (ex_destroylocalarray *)action;
            int size;
            int elements;
            char *element;

            elements = ex->elements;
            size = ex->element_size;
            element = context->FP + ex->localarray;
            element += size * elements;
            while (elements > 0) {
                element -= size;
                ex->dtor(element, -1);
                elements--;
            }
            info->action_pointer += sizeof(ex_destroylocalarray);
            break;
        }
        case 6: {
            ex_destroymember *ex = (ex_destroymember *)action;
            ex->dtor(EXPPC_POINTER(context, ex->flags >> 7, ex->objectptr) + ex->offset, 0);
            info->action_pointer += sizeof(ex_destroymember);
            break;
        }
        case 7: {
            ex_destroymember *ex = (ex_destroymember *)action;
            ex->dtor(EXPPC_POINTER(context, ex->flags >> 7, ex->objectptr) + ex->offset, -1);
            info->action_pointer += sizeof(ex_destroymember);
            break;
        }
        case 8: {
            ex_destroymembercond *ex = (ex_destroymembercond *)action;
            char *object = EXPPC_POINTER(context, (ex->flags >> 6) & 1, ex->objectptr);
            if (EXPPC_CONDITION(vbase_ctor_arg_type, context, ex->flags >> 7, ex->cond)) {
                ex->dtor(object + ex->offset, 0);
            }
            info->action_pointer += sizeof(ex_destroymembercond);
            break;
        }
        case 9: {
            ex_destroymemberarray *ex = (ex_destroymemberarray *)action;
            long size;
            long elements;
            char *element;

            element = EXPPC_POINTER(context, ex->flags >> 7, ex->objectptr);
            elements = ex->elements;
            size = ex->element_size;
            element += ex->offset;
            element += size * elements;
            while (elements > 0) {
                element -= size;
                ex->dtor(element, -1);
                elements--;
            }
            info->action_pointer += sizeof(ex_destroymemberarray);
            break;
        }
        case 10: {
            ex_deletepointer *ex = (ex_deletepointer *)action;
            ex->deletefunc(EXPPC_POINTER(context, ex->flags >> 7, ex->objectptr));
            info->action_pointer += sizeof(ex_deletepointer);
            break;
        }
        case 11: {
            ex_deletepointercond *ex = (ex_deletepointercond *)action;
            char *object = EXPPC_POINTER(context, (ex->flags >> 6) & 1, ex->objectptr);
            if (EXPPC_CONDITION(local_cond_type, context, ex->flags >> 7, ex->cond)) {
                ex->deletefunc(object);
            }
            info->action_pointer += sizeof(ex_deletepointercond);
            break;
        }
        case EXACTION_CATCHBLOCK:
            if (catcher == action) {
                return;
            }
            info->action_pointer += sizeof(ex_catchblock);
            break;
        case EXACTION_CATCHBLOCK_32:
            if (catcher == action) {
                return;
            }
            info->action_pointer += sizeof(ex_catchblock_32);
            break;
        case EXACTION_ACTIVECATCHBLOCK: {
            ex_activecatchblock *ex = (ex_activecatchblock *)action;
            CatchInfo *catchinfo = (CatchInfo *)(context->FP + ex->cinfo_ref);
            if (catchinfo->dtor != 0) {
                if (context->location == catchinfo->location) {
                    /* Rethrowing the caught object: keep it alive. */
                    context->dtor = catchinfo->dtor;
                } else {
                    catchinfo->dtor(catchinfo->location, -1);
                }
            }
            info->action_pointer += sizeof(ex_activecatchblock);
            break;
        }
        case EXACTION_SPECIFICATION:
            if (catcher == action) {
                return;
            }
            info->action_pointer += 0xC + ((ex_specification *)action)->specs * 4;
            break;
        default:
            std::terminate();
        }

        if (kind & 0x80) {
            info->action_pointer = 0;
        }
    }
}

/* Called when a function throws a type its exception specification does not allow. Runs the
 * unexpected handler; if that throws, the new exception is rethrown when the specification allows
 * it, and std::bad_exception is thrown when the specification lists bad_exception. Anything else
 * terminates. catchinfo's stacktop (0x14) holds the violated specification. */
extern "C" void __unexpected(CatchInfo *catchinfo) {
    ex_specification *unexp = (ex_specification *)catchinfo->stacktop;

    /* exception_magic names this function's catch information __exception_magic, so the
     * handler can read the type it caught. The compiler resets it for each function. */
#pragma exception_magic
    try {
        std::unexpected();
    } catch (...) {
        if (IsInSpecification((char *)((CatchInfo *)&__exception_magic)->typeinfo, unexp)) {
            throw;
        }
        if (IsInSpecification("!bad_exception!!", unexp)) {
            throw std::bad_exception();
        }
        if (IsInSpecification("!std::bad_exception!!", unexp)) {
            throw std::bad_exception();
        }
    }
    std::terminate();
}
static inline exaction_type ExPPC_CurrentAction(const ActionIterator *iter) {
    if (iter->info.action_pointer == 0) {
        return EXACTION_ENDOFLIST;
    }
    return *iter->info.action_pointer & 0x7F;
}

/* Unwinds to the frame whose exception specification was violated and jumps to its __unexpected
 * handler (separate static function in the Metrowerks runtime source, inlined into
 * ExPPC_ThrowHandler; kept inline because plain static emits an out-of-line copy under this unit's
 * flags). An exception in here ends the program, as in ExPPC_UnwindStack. */
static inline void ExPPC_HandleUnexpected(ThrowContext *context, ExceptionInfo *info,
                                          ex_specification *unexp) {
    CatchInfo *catchinfo;

#pragma exception_terminate
    ExPPC_UnwindStack(context, info, unexp);
    catchinfo = (CatchInfo *)(context->FP + unexp->cinfo_ref);
    catchinfo->location = context->location;
    catchinfo->typeinfo = context->throwtype;
    catchinfo->dtor = context->dtor;
    catchinfo->stacktop = unexp;
    ExPPC_LongJump(context, info->TOC, info->current_function + unexp->pcoffset);
}

/* Finds the handler for the exception in context, unwinds to it and jumps there; terminates when
 * none is found. A null throw type rethrows the exception of the innermost active catch block. */
static void ExPPC_ThrowHandler(ThrowContext *context) {
    ExceptionInfo info;
    ActionIterator iter;
    exaction_type action;
    long offset;
    CatchInfo *catchinfo;

    ExPPC_FindExceptionRecord(context->returnaddr, &info);
    if (info.exception_record == 0) {
        std::terminate();
    }

    context->FP = ((*info.exception_record >> 4) & 1) ? (char *)context->GPR[31] : context->SP;

    if (context->throwtype == 0) {
        iter.info = info;
        iter.current_SP = context->SP;
        iter.current_FP = context->FP;
        iter.current_R31 = context->GPR[31];
        /* Find the innermost active catch block: the one being rethrown from. */
        for (action = ExPPC_CurrentAction(&iter);; action = ExPPC_NextAction(&iter)) {
            switch (action) {
            case EXACTION_ACTIVECATCHBLOCK:
                break;
            case EXACTION_ENDOFLIST:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case EXACTION_CATCHBLOCK:
            case EXACTION_SPECIFICATION:
            case EXACTION_CATCHBLOCK_32:
                continue;
            default:
                std::terminate();
            }
            break;
        }
        catchinfo = (CatchInfo *)(iter.current_FP +
                                  ((ex_activecatchblock *)iter.info.action_pointer)->cinfo_ref);
        context->throwtype = (char *)catchinfo->typeinfo;
        context->location = catchinfo->location;
        context->dtor = 0;
        context->catchinfo = catchinfo;
    } else {
        context->catchinfo = 0;
    }

    iter.info = info;
    iter.current_SP = context->SP;
    iter.current_FP = context->FP;
    iter.current_R31 = context->GPR[31];

    /* Search the frames for a matching handler. */
    for (action = ExPPC_CurrentAction(&iter);; action = ExPPC_NextAction(&iter)) {
        switch (action) {
        case EXACTION_CATCHBLOCK_32:
            if (__throw_catch_compare(context->throwtype,
                                      ((ex_catchblock_32 *)iter.info.action_pointer)->catch_type,
                                      &offset)) {
                break;
            }
            continue;
        case EXACTION_CATCHBLOCK:
            if (__throw_catch_compare(context->throwtype,
                                      ((ex_catchblock *)iter.info.action_pointer)->catch_type,
                                      &offset)) {
                break;
            }
            continue;
        case EXACTION_SPECIFICATION:
            if (!IsInSpecification(context->throwtype,
                                   (ex_specification *)iter.info.action_pointer)) {
                ExPPC_HandleUnexpected(context, &info,
                                       (ex_specification *)iter.info.action_pointer);
            }
            continue;
        case EXACTION_ENDOFLIST:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case EXACTION_ACTIVECATCHBLOCK:
            continue;
        default:
            std::terminate();
        }
        break;
    }

    /* Unwind to the handler's frame, fill in its catch information and jump to it. For a caught
     * pointer the handler gets a copy of the pointer adjusted to the caught base class. */
    if (action == EXACTION_CATCHBLOCK_32) {
        ex_catchblock_32 *catchblock = (ex_catchblock_32 *)iter.info.action_pointer;
        ExPPC_UnwindStack(context, &info, catchblock);
        catchinfo = (CatchInfo *)(context->FP + catchblock->cinfo_ref);
        catchinfo->location = context->location;
        catchinfo->typeinfo = context->throwtype;
        catchinfo->dtor = context->dtor;
        if (*context->throwtype == '*') {
            catchinfo->sublocation = &catchinfo->pointercopy;
            catchinfo->pointercopy = *(long *)context->location + offset;
        } else {
            catchinfo->sublocation = (char *)context->location + offset;
        }
        ExPPC_LongJump(context, info.TOC, info.current_function + catchblock->catch_pcoffset);
    } else {
        ex_catchblock *catchblock = (ex_catchblock *)iter.info.action_pointer;
        ExPPC_UnwindStack(context, &info, catchblock);
        catchinfo = (CatchInfo *)(context->FP + catchblock->cinfo_ref);
        catchinfo->location = context->location;
        catchinfo->typeinfo = context->throwtype;
        catchinfo->dtor = context->dtor;
        if (*context->throwtype == '*') {
            catchinfo->sublocation = &catchinfo->pointercopy;
            catchinfo->pointercopy = *(long *)context->location + offset;
        } else {
            catchinfo->sublocation = (char *)context->location + offset;
        }
        ExPPC_LongJump(context, info.TOC, info.current_function + catchblock->catch_pcoffset);
    }
}
/* Ends a catch block: destroys the caught object when it has a destructor. */
extern "C" void __end__catch(CatchInfo *catchinfo) {
    if (catchinfo->location != 0 && catchinfo->dtor != 0) {
        catchinfo->dtor(catchinfo->location, -1);
    }
}
