/* RenderWare pipeline library: editing pipelines. Locking a pipeline expands its nodes into
 * fixed-size slots of its superblock so that nodes can be added and connected; unlocking sorts
 * the nodes, works out which clusters flow where and packs the superblock again. */
#include "rw/rwcore.h"
#include <string.h>

/* The size of a locked pipeline's superblock: a slot per node for the node, its output array and
 * its top-sort data */
#define rxLOCKEDSUPERBLOCKSIZE()                                                                   \
    (sizeof(RxPipelineNode) * RXPIPELINEGLOBAL(maxNodesPerPipe) +                                  \
     sizeof(RwUInt32) * RXNODEMAXOUTPUTS * RXPIPELINEGLOBAL(maxNodesPerPipe) +                     \
     sizeof(RxPipelineNodeTopSortData) * RXPIPELINEGLOBAL(maxNodesPerPipe))

/* The scratch space of an unlocking pipeline: the free part of its superblock, taken from the top
 * down (StalacTiteAlloc) and from the bottom up (StalacMiteAlloc) */
typedef struct P2MemoryLimits {
    /* 0x0 */ RwUInt8 *StalacTiteBase; /* the top of the free part */
    /* 0x4 */ RwUInt8 *StalacMiteBase; /* its bottom */
} P2MemoryLimits;
CHECK_SIZEOF(P2MemoryLimits, 0x8);

static P2MemoryLimits gMemoryLimits = {NULL, NULL};

/* The state of the topological sort of an unlocking pipeline's nodes */
typedef struct tagTopSortData {
    /* 0x0 */ RxPipeline *pipeline;
    /* 0x4 */ RwUInt32 nodesArraySlot; /* the next node slot to fill */
} tagTopSortData;
CHECK_SIZEOF(tagTopSortData, 0x8);

void *StalacTiteAlloc(RwUInt32 size) {
    size = (size + 3) & ~3;
    gMemoryLimits.StalacTiteBase -= size;
    if (gMemoryLimits.StalacTiteBase < gMemoryLimits.StalacMiteBase) {
        gMemoryLimits.StalacTiteBase += size;
        RWERRORCORE((E_RW_NOMEM, size));
        return NULL;
    }
    return gMemoryLimits.StalacTiteBase;
}

void *StalacMiteAlloc(RwUInt32 size) {
    size = (size + 3) & ~3;
    gMemoryLimits.StalacMiteBase += size;
    if (gMemoryLimits.StalacMiteBase > gMemoryLimits.StalacTiteBase) {
        gMemoryLimits.StalacMiteBase -= size;
        RWERRORCORE((E_RW_NOMEM, size));
        return NULL;
    }
    return gMemoryLimits.StalacMiteBase - size;
}

RwUInt32 PipelineCalcNumUniqueClusters(RxPipeline *pipeline) {
    RwUInt32 lastAddress;
    RwUInt32 newAddress;
    RwUInt32 numUniqueClusters;
    RwUInt32 i;
    RwUInt32 j;

    numUniqueClusters = 0;
    newAddress = 0;

    /* count the distinct cluster definitions by finding them in increasing address order */
    for (;;) {
        lastAddress = newAddress;
        newAddress = (RwUInt32)-1;
        for (i = 0; i < pipeline->numNodes; i++) {
            RxNodeDefinition *nodeDef = pipeline->nodes[i].nodeDef;

            for (j = 0; j < nodeDef->io.numClustersOfInterest; j++) {
                RwUInt32 address = (RwUInt32)nodeDef->io.clustersOfInterest[j].clusterDef;

                if (address > lastAddress && address < newAddress) {
                    newAddress = address;
                }
            }
        }
        if (newAddress == (RwUInt32)-1) {
            break;
        }
        numUniqueClusters++;
    }
    return numUniqueClusters;
}

/* Moves a pipeline's superblock to a new allocation of newSize bytes and rebases the pointers
 * into it */
static inline RwBool ReallocAndFixupSuperBlock(RxPipeline *pipeline, RwUInt32 newSize) {
    void *oldBlock = pipeline->superBlock;
    void *newBlock = RwRealloc(oldBlock, newSize,
                               rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL | rwID_PIPEMODULE);

    if (newBlock != NULL) {
        RwUInt32 numNodes = pipeline->numNodes;
        RwInt32 diff = (RwUInt8 *)newBlock - (RwUInt8 *)oldBlock;
        RwUInt32 i;

        pipeline->superBlock = newBlock;
        pipeline->superBlockSize = newSize;
        pipeline->nodes = pipeline->superBlock;
        if (pipeline->embeddedPacket != NULL) {
            pipeline->embeddedPacket = (RxPacket *)((RwUInt8 *)pipeline->embeddedPacket + diff);
        }
        if (pipeline->inputRequirements != NULL) {
            pipeline->inputRequirements =
                (RxPipelineRequiresCluster *)((RwUInt8 *)pipeline->inputRequirements + diff);
        }
        for (i = 0; i < numNodes; i++) {
            if (pipeline->nodes[i].outputs != NULL) {
                pipeline->nodes[i].outputs =
                    (RwUInt32 *)((RwUInt8 *)pipeline->nodes[i].outputs + diff);
            }
            if (pipeline->nodes[i].slotClusterRefs != NULL) {
                pipeline->nodes[i].slotClusterRefs =
                    (RxPipelineCluster **)((RwUInt8 *)pipeline->nodes[i].slotClusterRefs + diff);
            }
            if (pipeline->nodes[i].slotsContinue != NULL) {
                pipeline->nodes[i].slotsContinue =
                    (RwUInt32 *)((RwUInt8 *)pipeline->nodes[i].slotsContinue + diff);
            }
            if (pipeline->nodes[i].privateData != NULL) {
                pipeline->nodes[i].privateData = (RwUInt8 *)pipeline->nodes[i].privateData + diff;
            }
            if (pipeline->nodes[i].inputToClusterSlot != NULL) {
                pipeline->nodes[i].inputToClusterSlot =
                    (RwUInt32 *)((RwUInt8 *)pipeline->nodes[i].inputToClusterSlot + diff);
            }
            if (pipeline->nodes[i].topSortData != NULL) {
                pipeline->nodes[i].topSortData =
                    (RxPipelineNodeTopSortData *)((RwUInt8 *)pipeline->nodes[i].topSortData + diff);
            }
        }
    } else {
        RWERRORCORE((E_RW_NOMEM, newSize));
        return FALSE;
    }
    return TRUE;
}

/* Gives the nodes of a locked pipeline their output array and top-sort slots, copying the nodes of
 * srcPipe first when it is another pipeline; FALSE if an initialisation data copy fails */
static RwBool LockPipelineExpandData(RxPipeline *dstPipe, RxPipeline *srcPipe) {
    RxPipelineNodeTopSortData *topSortArray;
    RwUInt32 *outputs;
    RwInt32 i;

    if (dstPipe != srcPipe) {
        for (i = srcPipe->numNodes - 1; i >= 0; i--) {
            memcpy(&dstPipe->nodes[i], &srcPipe->nodes[i], sizeof(RxPipelineNode));
            dstPipe->nodes[i].slotClusterRefs = NULL;
            dstPipe->nodes[i].slotsContinue = NULL;
            dstPipe->nodes[i].privateData = NULL;
            dstPipe->nodes[i].inputToClusterSlot = NULL;
            if (dstPipe->nodes[i].initializationDataSize != 0) {
                dstPipe->nodes[i].initializationData = RwMalloc(
                    dstPipe->nodes[i].initializationDataSize, rwMEMHINTDUR_EVENT | rwID_PIPEMODULE);
                if (dstPipe->nodes[i].initializationData == NULL) {
                    RWERRORCORE((E_RW_NOMEM, dstPipe->nodes[i].initializationDataSize));
                    return FALSE;
                }
                memcpy(dstPipe->nodes[i].initializationData, srcPipe->nodes[i].initializationData,
                       dstPipe->nodes[i].initializationDataSize);
            }
        }
        dstPipe->numNodes = srcPipe->numNodes;
    }

    outputs = (RwUInt32 *)&dstPipe->nodes[RXPIPELINEGLOBAL(maxNodesPerPipe)];
    for (i = srcPipe->numNodes - 1; i >= 0; i--) {
        dstPipe->nodes[i].outputs = &outputs[i * RXNODEMAXOUTPUTS];
        if (srcPipe->nodes[i].outputs != NULL) {
            memcpy(dstPipe->nodes[i].outputs, srcPipe->nodes[i].outputs,
                   RXNODEMAXOUTPUTS * sizeof(RwUInt32));
        }
    }

    topSortArray =
        (RxPipelineNodeTopSortData *)&outputs[RXNODEMAXOUTPUTS * RXPIPELINEGLOBAL(maxNodesPerPipe)];
    for (i = 0; (RwUInt32)i < srcPipe->numNodes; i++) {
        topSortArray[i].numIns = 0;
        topSortArray[i].numInsVisited = 0;
        topSortArray[i].req = NULL;
        dstPipe->nodes[i].topSortData = &topSortArray[i];
    }
    return TRUE;
}

/* Creates a node of nodespec in the next node slot of a locked pipeline; FALSE if the definition
 * has too many outputs or clusters of interest */
static RwBool _NodeCreate(RxPipeline *pipeline, RxPipelineNode *node, RxNodeDefinition *nodespec) {
    RwBool result;
    RwUInt32 numOutputs = nodespec->io.numOutputs;

    result = TRUE;

    memset(node, 0, sizeof(RxPipelineNode));
    if (numOutputs > RXNODEMAXOUTPUTS) {
        RWERRORCORE((E_RX_NODETOOMANYOUTPUTS));
        result = FALSE;
    }
    if (nodespec->io.numClustersOfInterest > RXNODEMAXCLUSTERSOFINTEREST) {
        RWERRORCORE((E_RX_NODETOOMANYCLUSTERSOFINTEREST));
        result = FALSE;
    }
    /* the output count is the value tested against the pipeline's node limit */
    if (numOutputs >= RXPIPELINEGLOBAL(maxNodesPerPipe)) {
        RWERRORCORE((E_RX_PIPELINETOOMANYNODES));
        result = FALSE;
    }

    if (result) {
        RwUInt32 *outputs;
        RwUInt32 i;
        RxPipelineNodeTopSortData *topSortData;

        /* the node's output array follows the node slots */
        outputs = (RwUInt32 *)(pipeline->nodes + RXPIPELINEGLOBAL(maxNodesPerPipe));
        outputs += pipeline->numNodes * RXNODEMAXOUTPUTS;
        node->outputs = outputs;
        node->numOutputs = numOutputs;
        for (i = 0; i < node->numOutputs; i++) {
            *outputs = (RwUInt32)-1;
            outputs++;
        }

        /* the node's top-sort slot follows the node slots and their output arrays */
        topSortData =
            (RxPipelineNodeTopSortData *)(pipeline->nodes + RXPIPELINEGLOBAL(maxNodesPerPipe));
        topSortData =
            (RxPipelineNodeTopSortData *)((RwUInt32 *)topSortData +
                                          RXPIPELINEGLOBAL(maxNodesPerPipe) * RXNODEMAXOUTPUTS);
        topSortData += pipeline->numNodes;
        topSortData->numIns = 0;
        topSortData->numInsVisited = 0;
        topSortData->req = NULL;
        node->topSortData = topSortData;
        node->initializationData = NULL;
        node->initializationDataSize = 0;
        node->nodeDef = nodespec;
        pipeline->numNodes++;
    }
    return result;
}

/* Moves node nodeIndex into the next sorted slot, then sorts each node it leads to once all of
 * that node's inputs have been sorted */
static void PipelineTopSort(tagTopSortData *data, RwUInt32 nodeIndex) {
    RwUInt32 i = data->nodesArraySlot; /* the slot to fill, then the output being followed */
    RxPipelineNode *curNode;

    if (i != nodeIndex) {
        RwUInt32 *outputsI = data->pipeline->nodes[i].outputs;
        RwUInt32 *outputsJ = data->pipeline->nodes[nodeIndex].outputs;
        RxPipelineNodeTopSortData *topSortDataI;
        RxPipelineNodeTopSortData *topSortDataJ;
        RxPipelineNodeTopSortData tempTopSortData;
        RxPipelineNode tmpNode;
        RwUInt32 k;

        /* swap the two nodes, leaving their output arrays and top-sort data with them */
        for (k = 0; k < RXNODEMAXOUTPUTS; k++) {
            RwUInt32 tmpOutput = outputsI[k];

            outputsI[k] = outputsJ[k];
            outputsJ[k] = tmpOutput;
        }
        data->pipeline->nodes[i].outputs = outputsJ;
        data->pipeline->nodes[nodeIndex].outputs = outputsI;

        topSortDataI = data->pipeline->nodes[i].topSortData;
        topSortDataJ = data->pipeline->nodes[nodeIndex].topSortData;
        tempTopSortData = *topSortDataI;
        *topSortDataI = *topSortDataJ;
        *topSortDataJ = tempTopSortData;
        data->pipeline->nodes[i].topSortData = topSortDataJ;
        data->pipeline->nodes[nodeIndex].topSortData = topSortDataI;

        tmpNode = data->pipeline->nodes[i];
        data->pipeline->nodes[i] = data->pipeline->nodes[nodeIndex];
        data->pipeline->nodes[nodeIndex] = tmpNode;

        /* the outputs that led to either node now lead to the other slot */
        for (k = 0; k < data->pipeline->numNodes; k++) {
            RwUInt32 l;
            RxPipelineNode *node = &data->pipeline->nodes[k];

            for (l = 0; l < node->numOutputs; l++) {
                if (node->outputs[l] == i) {
                    node->outputs[l] = nodeIndex;
                } else if (node->outputs[l] == nodeIndex) {
                    node->outputs[l] = i;
                }
            }
        }
    }

    curNode = &data->pipeline->nodes[data->nodesArraySlot];
    data->nodesArraySlot++;
    if (curNode->numOutputs != 0) {
        for (i = 0; i < curNode->numOutputs; i++) {
            RwUInt32 outIndex = curNode->outputs[i];

            if (outIndex != (RwUInt32)-1) {
                RxPipelineNode *outNode = &data->pipeline->nodes[outIndex];

                outNode->topSortData->numInsVisited++;
                if (outNode->topSortData->numIns == outNode->topSortData->numInsVisited) {
                    PipelineTopSort(data, outIndex);
                }
            }
        }
    }
}

/* Counts, for each node of an unlocking pipeline, the outputs that lead to it */
static inline void PipelineTallyInputs(RxPipeline *pipeline) {
    RxPipelineNode *nodes;
    RwUInt32 i;

    nodes = &pipeline->nodes[0];
    for (i = 0; i < pipeline->numNodes; i++) {
        if (nodes->nodeDef != NULL) {
            nodes->topSortData->numInsVisited = 0;
            nodes->topSortData->numIns = 0;
        }
        nodes++;
    }
    nodes = &pipeline->nodes[0];
    for (i = 0; i < pipeline->numNodes; i++) {
        if (nodes->nodeDef != NULL && nodes->numOutputs != 0) {
            RwUInt32 count = nodes->numOutputs;
            RwUInt32 *outputs = &nodes->outputs[0];

            do {
                if ((RwInt32)*outputs != -1) {
                    pipeline->nodes[*outputs].topSortData->numIns++;
                }
                outputs++;
            } while (--count);
        }
        nodes++;
    }
}

/* Sorts the nodes of an unlocking pipeline so that each comes before the nodes its outputs lead
 * to, starting from the entry point; NULL if the pipeline is fragmented or cyclic */
static inline RxPipeline *PipelineUnlockTopSort(RxPipeline *pipeline) {
    tagTopSortData data;
    RwUInt32 i;

    data.pipeline = pipeline;
    data.nodesArraySlot = 0;

    PipelineTallyInputs(pipeline);

    if (pipeline->nodes[pipeline->entryPoint].topSortData->numIns != 0) {
        RWERRORCORE((E_RX_INVALIDENTRYPOINT));
        return NULL;
    }
    for (i = 0; i < pipeline->numNodes; i++) {
        if (i != pipeline->entryPoint && pipeline->nodes[i].topSortData->numIns == 0) {
            RWERRORCORE((E_RX_FRAGMENTEDPIPELINE));
            return NULL;
        }
    }

    PipelineTopSort(&data, pipeline->entryPoint);
    for (i = 0; i < pipeline->numNodes; i++) {
        if (pipeline->nodes[i].topSortData->numIns !=
            pipeline->nodes[i].topSortData->numInsVisited) {
            RWERRORCORE((E_RX_CYCLICPIPELINE));
            return NULL;
        }
    }
    pipeline->entryPoint = 0;
    return pipeline;
}

/* The size of the nodes of a pipeline and their output arrays once packed; every node is counted
 * with the output count of the first one */
static inline RwUInt32 CalcNodesOutputsCompactedMemSize(RxPipeline *pipeline) {
    RwUInt32 size;
    RwUInt32 i;

    size = pipeline->numNodes * sizeof(RxPipelineNode);
    for (i = 0; i < pipeline->numNodes; i++) {
        size += pipeline->nodes[0].numOutputs * sizeof(RwUInt32);
    }
    return size;
}

/* The size of what unlocking allocates from the bottom of the superblock and keeps: the cluster
 * tables, the per-node slot tables and private data, and the packet */
static inline RwUInt32 CalcUnlockPersistentMemSize(RxPipeline *pipeline, RwUInt32 numClusters) {
    RwUInt32 blockSize = 0;
    RxPipelineNode *node;
    RwUInt32 i;

    blockSize += numClusters * sizeof(RxPipelineCluster);
    blockSize += numClusters * sizeof(RxPipelineRequiresCluster);
    blockSize += pipeline->numNodes * numClusters * sizeof(RwUInt32);
    blockSize += pipeline->numNodes * (numClusters + 1) * sizeof(RwUInt32);
    for (i = 0; i < pipeline->numNodes; i++) {
        node = &pipeline->nodes[i];
        if (node->nodeDef->pipelineNodePrivateDataSize != 0) {
            blockSize += node->nodeDef->pipelineNodePrivateDataSize;
        }
        blockSize += sizeof(RwUInt32) * node->nodeDef->io.numClustersOfInterest;
    }
    blockSize += sizeof(RxPacket) + sizeof(RxCluster) * (numClusters - 1);
    return blockSize;
}

RxPipeline *RxLockedPipeUnlock(RxPipeline *pipeline) {
    if (pipeline != NULL && pipeline->locked) {
        if (pipeline->numNodes != 0) {
            RxPipelineNodeTopSortData *newTopSortData;
            RxPipelineNodeTopSortData *topSortData;
            RwUInt32 numUniqueClusters;
            RwUInt32 unlockStartBlockSize;
            RwUInt32 unlockEndBlockSize;
            RwUInt32 topSortBlockSize;
            RwUInt32 depChaseBlockSize;
            RwUInt32 totalOutputs = 0;
            RwUInt32 *newOutputs;
            RwUInt32 *outputs;
            RwBool error = FALSE;
            RwUInt32 doneNodes = 0;
            RwInt32 i;

            if (pipeline->entryPoint >= pipeline->numNodes ||
                pipeline->nodes[pipeline->entryPoint].nodeDef == NULL) {
                RWERRORCORE((E_RX_INVALIDENTRYPOINT));
                return NULL;
            }

            /* the superblock must hold the locked layout while the nodes are sorted and the
             * unlocked layout afterwards: the nodes and their output arrays, the top-sort data,
             * the dependency pass's scratch, then what the pass allocates from the bottom */
            numUniqueClusters = PipelineCalcNumUniqueClusters(pipeline);
            topSortBlockSize = rxLOCKEDSUPERBLOCKSIZE();
            depChaseBlockSize =
                sizeof(RxPipelineNodeTopSortData) * RXPIPELINEGLOBAL(maxNodesPerPipe);
            depChaseBlockSize += CalcNodesOutputsCompactedMemSize(pipeline);
            depChaseBlockSize += pipeline->numNodes * sizeof(rxReq) +
                                 pipeline->numNodes * numUniqueClusters * sizeof(RwReqEntry) +
                                 pipeline->numNodes * numUniqueClusters * sizeof(RwScopeTrace);
            depChaseBlockSize += CalcUnlockPersistentMemSize(pipeline, numUniqueClusters);

            unlockStartBlockSize = topSortBlockSize;
            if (depChaseBlockSize > unlockStartBlockSize) {
                unlockStartBlockSize = depChaseBlockSize;
            }
            if (unlockStartBlockSize > pipeline->superBlockSize &&
                !ReallocAndFixupSuperBlock(pipeline, unlockStartBlockSize)) {
                return NULL;
            }

            gMemoryLimits.StalacTiteBase = (RwUInt8 *)pipeline->superBlock + unlockStartBlockSize;
            gMemoryLimits.StalacMiteBase = NULL;

            pipeline = PipelineUnlockTopSort(pipeline);
            if (pipeline == NULL) {
                return NULL;
            }

            /* move the top-sort data to the end of the superblock and the output arrays, trimmed,
             * behind the nodes */
            outputs = (RwUInt32 *)&pipeline->nodes[RXPIPELINEGLOBAL(maxNodesPerPipe)];
            topSortData =
                (RxPipelineNodeTopSortData *)(outputs +
                                              RXNODEMAXOUTPUTS * RXPIPELINEGLOBAL(maxNodesPerPipe));
            topSortData += pipeline->numNodes - 1;
            newTopSortData = (RxPipelineNodeTopSortData *)((RwUInt8 *)pipeline->superBlock +
                                                           unlockStartBlockSize);
            newTopSortData--;
            for (i = pipeline->numNodes - 1; i >= 0; i--) {
                memcpy(newTopSortData, topSortData, sizeof(RxPipelineNodeTopSortData));
                pipeline->nodes[i].topSortData = newTopSortData;
                topSortData--;
                newTopSortData--;
            }

            newOutputs = (RwUInt32 *)&pipeline->nodes[pipeline->numNodes];
            for (i = 0; (RwUInt32)i < pipeline->numNodes; i++) {
                if (pipeline->nodes[i].numOutputs == 0) {
                    pipeline->nodes[i].outputs = NULL;
                } else {
                    memcpy(newOutputs, outputs, pipeline->nodes[i].numOutputs * sizeof(RwUInt32));
                    pipeline->nodes[i].outputs = newOutputs;
                }
                outputs += RXNODEMAXOUTPUTS;
                newOutputs += pipeline->nodes[i].numOutputs;
                totalOutputs += pipeline->nodes[i].numOutputs;
            }

            gMemoryLimits.StalacMiteBase = (RwUInt8 *)&outputs[totalOutputs];
            gMemoryLimits.StalacTiteBase = (RwUInt8 *)topSortData;

            if (_rxChaseDependencies(pipeline) != 0) {
                return NULL;
            }

            /* give back the unused end of the superblock, then initialise the nodes */
            unlockEndBlockSize = gMemoryLimits.StalacMiteBase - (RwUInt8 *)pipeline->superBlock;
            if (!ReallocAndFixupSuperBlock(pipeline, unlockEndBlockSize)) {
                goto relock;
            }
            for (i = 0; (RwUInt32)i < pipeline->numNodes; i++) {
                pipeline->nodes[i].topSortData = NULL;
            }

            for (i = pipeline->numNodes - 1; i >= 0; i--) {
                RxNodeDefinition *nodeDef = pipeline->nodes[i].nodeDef;
                RxPipelineNode *node = &pipeline->nodes[i];

                if (nodeDef->InputPipesCnt++ == 0 && nodeDef->nodeMethods.nodeInit != NULL &&
                    nodeDef->nodeMethods.nodeInit(nodeDef) == FALSE) {
                    doneNodes = (pipeline->numNodes - 1) - i;
                    error = TRUE;
                    break;
                }
                if (nodeDef->nodeMethods.pipelineNodeInit != NULL &&
                    nodeDef->nodeMethods.pipelineNodeInit(node) == FALSE) {
                    nodeDef->InputPipesCnt--;
                    if (nodeDef->InputPipesCnt == 0 && nodeDef->nodeMethods.nodeTerm != NULL) {
                        nodeDef->nodeMethods.nodeTerm(nodeDef);
                    }
                    doneNodes = (pipeline->numNodes - 1) - i;
                    error = TRUE;
                    break;
                }
            }

            if (error == FALSE) {
                for (i = pipeline->numNodes - 1; i >= 0; i--) {
                    RxNodeDefinition *nodeDef = pipeline->nodes[i].nodeDef;
                    RxPipelineNode *node = &pipeline->nodes[i];

                    if (nodeDef->nodeMethods.pipelineNodeConfig != NULL &&
                        nodeDef->nodeMethods.pipelineNodeConfig(node, pipeline) == FALSE) {
                        doneNodes = pipeline->numNodes;
                        error = TRUE;
                        break;
                    }
                }
            }

            if (error != FALSE) {
                /* terminate the nodes that were initialised */
                for (i = pipeline->numNodes - doneNodes; (RwUInt32)i < pipeline->numNodes; i++) {
                    RxNodeDefinition *nodeDef = pipeline->nodes[i].nodeDef;
                    RxPipelineNode *node = &pipeline->nodes[i];

                    if (nodeDef->nodeMethods.pipelineNodeTerm != NULL) {
                        nodeDef->nodeMethods.pipelineNodeTerm(node);
                    }
                    nodeDef->InputPipesCnt--;
                    if (nodeDef->InputPipesCnt == 0 && nodeDef->nodeMethods.nodeTerm != NULL) {
                        nodeDef->nodeMethods.nodeTerm(nodeDef);
                    }
                }
                goto relock;
            }
        }

        pipeline->locked = FALSE;
        return pipeline;
    }

    if (pipeline == NULL) {
        RWERRORCORE((E_RW_NULLP));
    } else {
        RWERRORCORE((E_RX_UNLOCKEDPIPE));
    }
    return NULL;

relock:
    /* back to the locked layout */
    LockPipelineExpandData(pipeline, pipeline);
    return NULL;
}

RxPipeline *RxPipelineLock(RxPipeline *pipeline) {
    RwUInt32 lockedBlockSize;
    RwUInt32 n;

    if (!pipeline->locked) {
        lockedBlockSize = rxLOCKEDSUPERBLOCKSIZE();

        if (pipeline->nodes != NULL) {
            if (lockedBlockSize > pipeline->superBlockSize &&
                !ReallocAndFixupSuperBlock(pipeline, lockedBlockSize)) {
                return NULL;
            }
            if (!LockPipelineExpandData(pipeline, pipeline)) {
                return NULL;
            }
        } else {
            pipeline->superBlock = RwMalloc(
                lockedBlockSize, rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_PIPEMODULE);
            if (pipeline->superBlock == NULL) {
                RWERRORCORE((E_RW_NOMEM, lockedBlockSize));
                return NULL;
            }
            pipeline->superBlockSize = lockedBlockSize;
            pipeline->nodes = pipeline->superBlock;
        }

        /* terminate the nodes while they are edited */
        pipeline->locked = TRUE;
        if (pipeline->nodes != NULL) {
            for (n = 0; n < pipeline->numNodes; n++) {
                const RxNodeMethods *nodeMethods = &pipeline->nodes[n].nodeDef->nodeMethods;

                if (nodeMethods->pipelineNodeTerm != NULL) {
                    nodeMethods->pipelineNodeTerm(&pipeline->nodes[n]);
                }
                if (--pipeline->nodes[n].nodeDef->InputPipesCnt == 0 &&
                    nodeMethods->nodeTerm != NULL) {
                    nodeMethods->nodeTerm(pipeline->nodes[n].nodeDef);
                }
                pipeline->nodes[n].slotClusterRefs = NULL;
            }
        }
    }
    return pipeline;
}

RxPipelineNode *RxPipelineFindNodeByName(RxPipeline *pipeline, const RwChar *name,
                                         RxPipelineNode *start, RwInt32 *nodeIndex) {
    RwBool check = FALSE;

    if (pipeline != NULL && name != NULL && pipeline->numNodes != 0) {
        check = TRUE;
    }

    if (check) {
        RxPipelineNode *node = pipeline->nodes;
        RwInt32 n = pipeline->numNodes;

        /* searches after start when it is given */
        if (start != NULL) {
            while (node != start && n > 0) {
                node++;
                n--;
            }
            node++;
            n--;
        }
        for (; n > 0; node++, n--) {
            if (node->nodeDef != NULL && rwstrcmp(node->nodeDef->name, name) == 0) {
                if (nodeIndex != NULL) {
                    *nodeIndex = pipeline->numNodes - n;
                }
                return node;
            }
        }
    }
    if (nodeIndex != NULL) {
        *nodeIndex = -1;
    }
    return NULL;
}

/* A node's output by index, or NULL if it has no such output */
static inline RwUInt32 *RxPipelineNodeFindOutputByIndex(RxPipelineNode *node,
                                                        RwUInt32 outputindex) {
    if (node != NULL && node->nodeDef != NULL && outputindex < node->numOutputs) {
        return &node->outputs[outputindex];
    }
    return NULL;
}

/* A node that can be connected to, or NULL */
static inline RxPipelineNode *RxPipelineNodeFindInput(RxPipelineNode *node) {
    if (node != NULL && node->nodeDef != NULL) {
        return node;
    }
    return NULL;
}

RxPipeline *RxLockedPipeAddFragment(RxPipeline *pipeline, RwUInt32 *firstIndex,
                                    RxNodeDefinition *nodeDef0, ...) {
    RwUInt32 oldnumnodes;
    RwUInt32 fragLength;
    RwUInt32 n;
    RxNodeDefinition *nodeDef;
    RxPipelineNode *prevnode;
    va_list va;

    if (pipeline != NULL && pipeline->locked) {
        va_start(va, nodeDef0);
        fragLength = 0;
        for (nodeDef = nodeDef0; nodeDef != NULL; nodeDef = va_arg(va, RxNodeDefinition *)) {
            fragLength++;
        }
        va_end(va);

        if (fragLength != 0) {
            prevnode = NULL;
            oldnumnodes = pipeline->numNodes;
            if (oldnumnodes + fragLength > RXPIPELINEGLOBAL(maxNodesPerPipe)) {
                RWERRORCORE((E_RX_PIPELINETOOMANYNODES));
                return NULL;
            }

            /* create the nodes and chain each one's first output to the next */
            va_start(va, nodeDef0);
            n = 0;
            for (nodeDef = nodeDef0; nodeDef != NULL; nodeDef = va_arg(va, RxNodeDefinition *)) {
                RxPipelineNode *node = &pipeline->nodes[oldnumnodes + n];

                if (!_NodeCreate(pipeline, node, nodeDef)) {
                    break;
                }
                if (prevnode != NULL &&
                    RxLockedPipeAddPath(pipeline, RxPipelineNodeFindOutputByIndex(prevnode, 0),
                                        RxPipelineNodeFindInput(node)) == NULL) {
                    PipelineNodeDestroy(node, pipeline);
                    break;
                }
                prevnode = node;
                n++;
            }
            va_end(va);

            if (n == fragLength) {
                if (firstIndex != NULL) {
                    *firstIndex = oldnumnodes;
                }
                return pipeline;
            }

            /* destroy what was created */
            while (n-- != 0) {
                PipelineNodeDestroy(&pipeline->nodes[n + oldnumnodes], pipeline);
            }
        }
    } else if (pipeline == NULL) {
        RWERRORCORE((E_RW_NULLP));
    } else {
        RWERRORCORE((E_RX_UNLOCKEDPIPE));
    }
    return NULL;
}

/* The index of a node of a pipeline, or -1 if it is not one of its nodes */
static inline RwUInt32 PipelineNode2Index(RxPipeline *pipeline, RxPipelineNode *node) {
    RwUInt32 nodeIndex = node - pipeline->nodes;

    if (&pipeline->nodes[nodeIndex] == node && nodeIndex < pipeline->numNodes) {
        return nodeIndex;
    }
    return (RwUInt32)-1;
}

/* Connects an unconnected output of a node of a locked pipeline to another of its nodes; NULL on
 * failure */
RxPipeline *RxLockedPipeAddPath(RxPipeline *pipeline, RwUInt32 *out, RxPipelineNode *in) {
    if (pipeline != NULL && pipeline->locked && out != NULL && *out == (RwUInt32)-1 && in != NULL &&
        in->nodeDef != NULL) {
        RwUInt32 nodeIndex = PipelineNode2Index(pipeline, in);

        if (nodeIndex != (RwUInt32)-1) {
            *out = nodeIndex;
            return pipeline;
        }
    }
    return NULL;
}
