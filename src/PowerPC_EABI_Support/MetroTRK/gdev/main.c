/* MetroTRK communication through the GDEV debugger hardware: the same interface as ddh/main.c,
 * on top of the debugger driver (DBInitComm, DBRead, DBWrite) instead of the AMC EXI2 calls.
 *
 * Not yet matching: gdev_cc_read differs by one register copy of size (see configure.py). */
#include "MetroTRK/trk.h"
#include <dolphin/db/DBInterface.h>
#include "MetroTRK/custconn/CircleBuffer.h"

#define GDEV_BUF_SIZE (0x500)

static CircleBuffer gRecvCB;
static u8 gRecvBuf[GDEV_BUF_SIZE];
static BOOL gIsInitialized;

int gdev_cc_initialize(void *inputPendingPtrRef, __OSInterruptHandler monitorCallback) {
    MWTRACE(1, "CALLING EXI2_Init\n");
    DBInitComm((u8 **)inputPendingPtrRef, (MTRCallbackType)monitorCallback);
    MWTRACE(1, "DONE CALLING EXI2_Init\n");
    CircleBufferInitialize(&gRecvCB, gRecvBuf, GDEV_BUF_SIZE);
    return 0;
}

int gdev_cc_shutdown(void) {
    return 0;
}

int gdev_cc_open(void) {
    if (gIsInitialized) {
        return DDH_ERR_ALREADY_INITIALIZED;
    }

    gIsInitialized = TRUE;
    return 0;
}

int gdev_cc_close(void) {
    return 0;
}

/* Reads size bytes, polling the driver into the receive buffer until enough have arrived. Each
 * poll reads size bytes from the driver but adds only the count DBQueryData reported. */
int gdev_cc_read(u8 *dest, int size) {
    u8 buff[GDEV_BUF_SIZE];
    int originalDataSize;
    u32 result;
    int expectedDataSize;
    int poll;

    result = 0;
    if (!gIsInitialized) {
        return DDH_ERR_NOT_INITIALIZED;
    }

    MWTRACE(1, "Expected packet size : 0x%08x (%ld)\n", size, size);

    originalDataSize = expectedDataSize = size;
    while (CBGetBytesAvailableForRead(&gRecvCB) < expectedDataSize) {
        result = 0;

        poll = DBQueryData();
        if (poll != 0) {
            result = DBRead((u32 *)buff, expectedDataSize);
            if (result == 0) {
                CircleBufferWriteBytes(&gRecvCB, buff, poll);
            }
        }
    }

    if (result == 0) {
        CircleBufferReadBytes(&gRecvCB, dest, originalDataSize);
    } else {
        MWTRACE(8, "cc_read : error reading bytes from EXI2 %ld\n", result);
    }

    return result;
}

int gdev_cc_write(const u8 *src, int size) {
    int written;
    int remaining;
    const u8 *cur;

    cur = src;
    remaining = size;

    if (gIsInitialized == FALSE) {
        MWTRACE(8, "cc not initialized\n");
        return DDH_ERR_NOT_INITIALIZED;
    }

    MWTRACE(8, "cc_write : Output data 0x%08x %ld bytes\n", src, size);

    while (remaining > 0) {
        MWTRACE(1, "cc_write sending %ld bytes\n", remaining);
        written = DBWrite((void *)cur, remaining);
        if (written == 0) {
            break;
        }
        cur += written;
        remaining -= written;
    }

    return 0;
}

int gdev_cc_pre_continue(void) {
    DBClose();
    return 0;
}

int gdev_cc_post_stop(void) {
    DBOpen();
    return 0;
}

int gdev_cc_peek(void) {
    int poll;
    u8 buff[GDEV_BUF_SIZE];

    poll = DBQueryData();
    if (poll <= 0) {
        return 0;
    }

    if (DBRead((u32 *)buff, poll) == 0) {
        CircleBufferWriteBytes(&gRecvCB, buff, poll);
    } else {
        return DDH_ERR_READ_ERROR;
    }

    return poll;
}

int gdev_cc_initinterrupts(void) {
    DBInitInterrupts();
    return 0;
}
