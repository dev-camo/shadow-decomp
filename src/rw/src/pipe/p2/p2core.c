/* RenderWare pipeline library: opening and closing the library, and creating, executing and
 * destroying pipelines. */
#include "rw/rwcore.h"
#include <string.h>

static RwFreeList _rxPipesFreeList; /* the storage of the pipeline free list */

RwUInt32 _rxHeapInitialSize = 0x1000;              /* the size the execution heap is created with */
RwUInt32 _rxPipelineMaxNodes = 64;                 /* the most nodes a pipeline can have */
static RwInt32 _rxPipesFreeListBlockSize = 64;     /* pipelines per free list block */
static RwInt32 _rxPipesFreeListPreallocBlocks = 1; /* free list blocks allocated up front */

RxHeap *_rxHeapGlobal;
RwBool RxPipelineInstanced; /* whether the library is open */

/* Closes the pipeline library */
RwBool _rxPipelineClose(void) {
    if (RxPipelineInstanced) {
        RwFreeListDestroy(RXPIPELINEGLOBAL(pipesFreeList));
        RXPIPELINEGLOBAL(pipesFreeList) = NULL;
        RxHeapDestroy(_rxHeapGlobal);
        _rxHeapGlobal = NULL;
        RxPipelineInstanced = FALSE;
    }
    return TRUE;
}

/* Opens the pipeline library: creates the execution heap and the pipeline free list and sets the
 * default render states */
RwBool _rxPipelineOpen(void) {
    if (!RxPipelineInstanced) {
        _rxHeapGlobal = RxHeapCreate(_rxHeapInitialSize);
        if (_rxHeapGlobal == NULL) {
            return FALSE;
        }

        RXPIPELINEGLOBAL(pipesFreeList) = RwFreeListCreateAndPreallocateSpace(
            sizeof(RxPipeline), _rxPipesFreeListBlockSize, sizeof(RwUInt32),
            _rxPipesFreeListPreallocBlocks, &_rxPipesFreeList,
            rwMEMHINTDUR_GLOBAL | rwID_PIPEMODULE);
        if (RXPIPELINEGLOBAL(pipesFreeList) == NULL) {
            RxHeapDestroy(_rxHeapGlobal);
            _rxHeapGlobal = NULL;
            return FALSE;
        }

        RXPIPELINEGLOBAL(maxNodesPerPipe) = _rxPipelineMaxNodes;
        RxRenderStateVectorSetDefaultRenderStateVector(&RXPIPELINEGLOBAL(defaultRenderState));
        RXPIPELINEGLOBAL(allPipelines).link.prev = NULL;
        RXPIPELINEGLOBAL(allPipelines).link.next = NULL;
        RxPipelineInstanced = TRUE;
        return TRUE;
    }
    return FALSE;
}

RxPipelineNode *PipelineNodeDestroy(RxPipelineNode *node, RxPipeline *pipeline) {
    if (!pipeline->locked) {
        /* terminate the pipeline node, and the node definition after its last pipeline */
        if (node->nodeDef->nodeMethods.pipelineNodeTerm != NULL) {
            node->nodeDef->nodeMethods.pipelineNodeTerm(node);
        }
        node->nodeDef->InputPipesCnt--;
        if (node->nodeDef->InputPipesCnt == 0) {
            if (node->nodeDef->nodeMethods.nodeTerm != NULL) {
                node->nodeDef->nodeMethods.nodeTerm(node->nodeDef);
            }
            if (node->nodeDef->editable) {
                RwFree(node->nodeDef);
                node->nodeDef = NULL;
            }
        }
        if (node->initializationData != NULL) {
            RwFree(node->initializationData);
            node->initializationData = NULL;
            node->initializationDataSize = 0;
        }
        memset(node, 0, sizeof(RxPipelineNode));
    } else {
        RwInt32 nodeIndex;

        if (node->initializationData != NULL) {
            RwFree(node->initializationData);
            node->initializationData = NULL;
            node->initializationDataSize = 0;
        }
        if (node->nodeDef->InputPipesCnt == 0 && node->nodeDef->editable) {
            RwFree(node->nodeDef);
            node->nodeDef = NULL;
        }

        /* close the gap in the node array and in the output and top-sort arrays behind it */
        nodeIndex = node - &pipeline->nodes[0];
        if ((RwUInt32)nodeIndex < pipeline->numNodes - 1) {
            RxPipelineNodeTopSortData *topSortData;
            RxPipelineNodeTopSortData *nextTopSortData;
            RwUInt32 *output;
            RwUInt32 *nextOutput;
            RwUInt32 i;
            RwUInt32 j;

            output = (RwUInt32 *)&pipeline->nodes[RXPIPELINEGLOBAL(maxNodesPerPipe)];
            output += RXNODEMAXOUTPUTS * nodeIndex;
            nextOutput = output + RXNODEMAXOUTPUTS;
            for (i = nodeIndex; i < pipeline->numNodes - 1; i++) {
                memcpy(output, nextOutput, sizeof(RwUInt32) * RXNODEMAXOUTPUTS);
                output = nextOutput;
                nextOutput += RXNODEMAXOUTPUTS;
            }

            /* the top-sort entries move from the first one on, not from the node's own */
            output = (RwUInt32 *)&pipeline->nodes[RXPIPELINEGLOBAL(maxNodesPerPipe)];
            topSortData =
                (RxPipelineNodeTopSortData *)(output +
                                              RXNODEMAXOUTPUTS * RXPIPELINEGLOBAL(maxNodesPerPipe));
            nextTopSortData = topSortData + 1;
            for (i = nodeIndex; i < pipeline->numNodes - 1; i++) {
                memcpy(topSortData, nextTopSortData, sizeof(RxPipelineNodeTopSortData));
                topSortData = nextTopSortData;
                nextTopSortData++;
            }

            for (i = nodeIndex; i < pipeline->numNodes - 1; i++) {
                memcpy(&pipeline->nodes[i], &pipeline->nodes[i + 1], sizeof(RxPipelineNode));
                pipeline->nodes[i].outputs -= RXNODEMAXOUTPUTS;
                pipeline->nodes[i].topSortData--;
            }

            /* outputs to the removed node now lead nowhere; later nodes moved down one */
            for (i = 0; i < pipeline->numNodes - 1; i++) {
                for (j = 0; j < pipeline->nodes[i].numOutputs; j++) {
                    if (pipeline->nodes[i].outputs[j] >= (RwUInt32)nodeIndex) {
                        if (pipeline->nodes[i].outputs[j] == (RwUInt32)nodeIndex) {
                            pipeline->nodes[i].outputs[j] = (RwUInt32)-1;
                        } else {
                            pipeline->nodes[i].outputs[j]--;
                        }
                    }
                }
            }
        }
    }
    pipeline->numNodes--;
    return node;
}

RxHeap *RxHeapGetGlobalHeap(void) {
    return _rxHeapGlobal;
}

/* Runs a node; a failure becomes the pipeline's exit code */
static void ExecuteNode(RxPipeline *_pipeline, RxPipelineNode *_node,
                        RxPipelineNodeParam *_params) {
    RwUInt32 exitCode;
    const RxNodeDefinition *nodeDef = _node->nodeDef;

    exitCode = nodeDef->nodeMethods.nodeBody(_node, _params);
    if (exitCode == FALSE) {
        _rxExecCtxGlobal.exitCode = exitCode;
    }
}

RxPipeline *RxPipelineExecute(RxPipeline *pipeline, void *data, RwBool heapReset) {
    RxPipelineNode *node;

    if (heapReset) {
        RxHeapReset(_rxHeapGlobal);
    }

    _rxExecCtxGlobal.exitCode = TRUE;
    _rxExecCtxGlobal.pipeline = pipeline;
    _rxExecCtxGlobal.params.dataParam = data;
    _rxExecCtxGlobal.params.heap = _rxHeapGlobal;
    pipeline->embeddedPacketState = rxPKST_PACKETLESS;
    node = &pipeline->nodes[0];
    ExecuteNode(pipeline, node, &_rxExecCtxGlobal.params);

    /* destroy a packet the nodes left behind */
    if (pipeline->embeddedPacketState > rxPKST_UNUSED) {
        pipeline->embeddedPacketState = rxPKST_INUSE;
        _rxPacketDestroy(pipeline->embeddedPacket);
    }

    _rxExecCtxGlobal.params.dataParam = NULL;
    _rxExecCtxGlobal.pipeline = NULL;
    _rxExecCtxGlobal.params.heap = NULL;
    if (_rxExecCtxGlobal.exitCode) {
        return pipeline;
    }
    return NULL;
}

RxPipeline *RxPipelineCreate(void) {
    RxPipeline *pipeline =
        RwFreeListAlloc(RXPIPELINEGLOBAL(pipesFreeList), rwMEMHINTDUR_EVENT | rwID_PIPEMODULE);

    if (pipeline != NULL) {
        memset(pipeline, 0, sizeof(RxPipeline));
        pipeline->locked = FALSE;
        return pipeline;
    }
    RWERRORCORE((E_RW_NOMEM, sizeof(RxPipeline)));
    return NULL;
}

void _rxPipelineDestroy(RxPipeline *Pipeline) {
    if (Pipeline != NULL) {
        RwUInt32 numNodes;
        RwUInt32 i;
        RxPipelineNode *Node;

        Node = Pipeline->nodes;
        numNodes = Pipeline->numNodes;
        for (i = 0; i < numNodes; i++) {
            PipelineNodeDestroy(Node, Pipeline);
            Node++;
        }
        Pipeline->nodes = NULL;
        if (Pipeline->superBlock != NULL) {
            RwFree(Pipeline->superBlock);
            Pipeline->superBlock = NULL;
            Pipeline->superBlockSize = 0;
        }
        RwFreeListFree(RXPIPELINEGLOBAL(pipesFreeList), Pipeline);
    }
}
