/* MetroTRK communication through the GDEV debugger hardware: the same interface as ddh/main.c,
 * on top of the debugger driver (DBInitComm, DBRead, DBWrite) instead of the AMC EXI2 calls.
 *
 * Not yet matching: gdev_cc_read differs in one register of its loop compare (see configure.py). */
#include "MetroTRK/trk.h"
#include <dolphin/db/DBInterface.h>
#include "MetroTRK/custconn/CircleBuffer.h"

#define GDEV_BUF_SIZE (0x500)

static CircleBuffer gRecvCB;
static u8 gRecvBuf[GDEV_BUF_SIZE];
static BOOL gIsInitialized;

/* The glue passes TRKEXICallBack, an (s16, OSContext *) handler, while the driver stores a
 * one-argument callback. The driver's MWCallback calls it with 0 and leaves its own incoming
 * context in r4, so the handler still receives that context. This relies on the PowerPC register
 * convention, not on a portable C function pointer conversion. */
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

/* Reads size bytes into dest, polling the driver into the receive buffer until enough have
 * arrived. Only a nonzero DBQueryData count starts a read. The read requests size bytes (the driver
 * rounds the transfer up to whole words), but only the reported count is queued, so the request
 * must fit the 0x500-byte stack buffer and the reported count must not exceed the bytes read or the
 * ring's free space. A failed ring write is ignored. DBRead always returns 0, so the error trace is
 * never reached with this driver. */
int gdev_cc_read(u8 *dest, int size) {
    u8 buff[GDEV_BUF_SIZE];
    u32 originalDataSize;
    u32 result;
    u32 expectedDataSize;
    int poll;

    result = 0;
    if (!gIsInitialized) {
        return DDH_ERR_NOT_INITIALIZED;
    }

    MWTRACE(1, "Expected packet size : 0x%08x (%ld)\n", size, size);

    originalDataSize = size;
    expectedDataSize = originalDataSize;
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

/* Sends size bytes from src. The driver reads whole words, so src must be word aligned and
 * readable up to size rounded up to a multiple of 4. The loop advances by the value DBWrite
 * returns, as ddh_cc_write does with its byte count, but DBWrite always returns 0, so the loop ends
 * after the first call, which sends everything. */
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

/* Moves the data the driver has into the receive buffer and returns its count, or 0 when there is
 * none. The reported count must fit the 0x500-byte stack buffer (rounded up to whole words, as the
 * driver reads them); the code does not check this bound. A failed ring write is ignored. */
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
