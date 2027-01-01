# Macros for the files that splat writes. The quotes let C++ names with "<", "," or "@" through.

# A function.
.macro glabel label, visibility=global
    .\visibility "\label"
    .type "\label", @function
    "\label":
.endm

# The end of a function.
.macro endlabel label
    .size "\label", . - "\label"
.endm

# A data object.
.macro dlabel label, visibility=global
    .\visibility "\label"
    .type "\label", @object
    "\label":
.endm

# The end of a data object.
.macro enddlabel label
    .size "\label", . - "\label"
.endm

# A label that a jump table names.
.macro jlabel label
    \label:
.endm

# The same place for a jump table in another file.
.macro shared_jlabel label
    .global \label
    \label:
.endm

# A place in a function that something jumps to. It is no function of its own, so it gets no type.
.macro alabel label, visibility=global
    "\label":
.endm
