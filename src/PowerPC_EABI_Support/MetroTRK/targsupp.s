# The MetroTRK file access stubs: each traps into the debugger, which services the request, and
# returns. They read none of their arguments (see MetroTRK/trk.h for the two the game calls).

.include "macros.inc"

.text
.balign 16

.fn TRKAccessFile, global
    twui r0, 0x0
    blr
.endfn TRKAccessFile

.fn TRKOpenFile, global
    twui r0, 0x0
    blr
.endfn TRKOpenFile

.fn TRKCloseFile, global
    twui r0, 0x0
    blr
.endfn TRKCloseFile

.fn TRKPositionFile, global
    twui r0, 0x0
    blr
.endfn TRKPositionFile
