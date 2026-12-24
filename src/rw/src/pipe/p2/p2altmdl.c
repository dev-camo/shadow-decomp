/* RenderWare pipeline library: the execution context and destroying packets. */
#include "rw/rwcore.h"

RxExecutionContext _rxExecCtxGlobal;

/* Destroys a packet: frees the heap data of each of its clusters that has any and empties them,
 * and marks its pipeline's embedded packet unused */
void _rxPacketDestroy(RxPacket *packet) {
    RxPipeline *pipeline = packet->pipeline;
    RwUInt32 n;
    RxCluster *cl;

    pipeline->embeddedPacketState = rxPKST_UNUSED;

    n = packet->numClusters;
    cl = packet->clusters;
    do {
        if (cl->clusterRef != NULL) {
            if (cl->data != NULL && !(cl->flags & rxCLFLAGS_EXTERNAL)) {
                RxHeapFree(_rxHeapGlobal, cl->data);
            }
            /* Matching workaround: the original clears flags and stride with one 32-bit store
             * (USA (GUPE8P) 0x8049B1B0); assigning the two 16-bit members separately (in either
             * order, or chained) compiles to two sth stores (measured, the function grows from
             * 0xAC to 0xB0 bytes). The store relies on stride directly following flags, which
             * rwcore.h checks next to RxCluster. Accessing the pair through a 32-bit pointer is
             * outside strict C aliasing rules; it is kept only for this original-toolchain
             * store. Revisit when the original's 32-bit access to the pair (member, union or
             * struct copy) is found. */
            *(RwUInt32 *)&cl->flags = 0;
            cl->data = NULL;
            cl->numAlloced = 0;
            cl->numUsed = 0;
            cl->clusterRef = NULL;
        }
        cl++;
    } while (--n != 0);
    packet->flags = 0;
}
