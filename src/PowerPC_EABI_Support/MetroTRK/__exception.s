# MetroTRK's exception vectors: one slot of 0x100 bytes for each exception, at the offset of the
# exception's own vector. __TRK_copy_vectors (dolphin_trk.c) copies the slots that the mask at
# 0x80000044 selects to the processor's vectors. The code therefore loads the address it continues
# at; only the system reset's slot has a relative branch to a function, which would lead somewhere
# else in a copy.

.include "macros.inc"

.set MSR_DR, 0x10       # data address translation
.set MSR_IR, 0x20       # instruction address translation
.set MSR_TGPR, 0x20000  # temporary general purpose registers (603e)

# Continues in TRKInterruptHandler (targimpl.c) with address translation on. r2, r3 and r4 are saved
# in SPRG1, SPRG2 and SPRG3. The handler gets the interrupted address in r2, the number of the
# exception in r3 and the interrupted MSR in r4.
.macro enter_handler exception
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, MSR_IR | MSR_DR
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, \exception
    rfi
.endm

# A 603e handles a TLB miss with temporary registers in place of r0 to r3. If they are on, this
# switches back to the normal ones. Afterwards r2 and the condition register have the interrupted
# program's values.
.macro leave_temporary_registers
    mtsprg 1, r2
    mfcr r2
    mtsprg 2, r2
    mfmsr r2
    andis. r2, r2, MSR_TGPR@h
    beq 1f
    mfmsr r2
    xoris r2, r2, MSR_TGPR@h
    sync
    mtmsr r2
    sync
    mtsprg 1, r2
1:
    mfsprg r2, 2
    mtcr r2
    mfsprg r2, 1
.endm

.section .init, "ax"
.balign 4

.fn gTRKInterruptVectorTable, global
    .asciz "Metrowerks Target Resident Kernel for PowerPC"

.org 0x100 # system reset
    b __TRK_reset

# Machine check: first drops the cache blocks of the interrupted instruction and of its data.
.org 0x200
    mtsprg 1, r2
    mfsrr0 r2
    icbi 0, r2
    mfdar r2
    dcbi 0, r2
    mfsprg r2, 1
    enter_handler 0x200

.org 0x300 # data storage
    enter_handler 0x300

.org 0x400 # instruction storage
    enter_handler 0x400

.org 0x500 # external interrupt
    enter_handler 0x500

.org 0x600 # alignment
    enter_handler 0x600

.org 0x700 # program
    enter_handler 0x700

.org 0x800 # floating-point unavailable
    enter_handler 0x800

.org 0x900 # decrementer
    enter_handler 0x900

.org 0xC00 # system call
    enter_handler 0xC00

.org 0xD00 # trace
    enter_handler 0xD00

.org 0xE00 # floating-point assist
    enter_handler 0xE00

# The performance monitor's slot also holds the vector 0xF20 (AltiVec unavailable, 7400), so the
# code for 0xF00 stands behind that.
.org 0xF00
    b performance_monitor

.org 0xF20
    enter_handler 0xF20
performance_monitor:
    enter_handler 0xF00

.org 0x1000 # instruction TLB miss (603e)
    leave_temporary_registers
    enter_handler 0x1000

.org 0x1100 # data TLB miss on a load (603e)
    leave_temporary_registers
    enter_handler 0x1100

.org 0x1200 # data TLB miss on a store (603e)
    leave_temporary_registers
    enter_handler 0x1200

.org 0x1300 # instruction address breakpoint
    enter_handler 0x1300

.org 0x1400 # system management interrupt
    enter_handler 0x1400

.org 0x1600 # AltiVec assist (7400)
    enter_handler 0x1600

.org 0x1700 # thermal management interrupt
    enter_handler 0x1700

# The breakpoints of the embedded PowerPC processors (MPC5xx and MPC8xx)
.org 0x1C00 # data breakpoint
    enter_handler 0x1C00

.org 0x1D00 # instruction breakpoint
    enter_handler 0x1D00

.org 0x1E00 # external breakpoint, maskable
    enter_handler 0x1E00

.org 0x1F00 # external breakpoint, not maskable
    enter_handler 0x1F00
.endfn gTRKInterruptVectorTable

.global gTRKInterruptVectorTableEnd
gTRKInterruptVectorTableEnd:
