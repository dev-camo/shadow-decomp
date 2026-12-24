/* CRI UTY (mcp_not.c): the memory copy for consoles without one of their own: memcpy. */
#include <string.h>

#include "CRI/cri_xpt.h"
#include "CRI/uty.h"

/* Copies nbytes from src to dst. */
void MEM_Copy(void *dst, const void *src, Uint32 nbytes) {
    memcpy(dst, src, nbytes);
}
