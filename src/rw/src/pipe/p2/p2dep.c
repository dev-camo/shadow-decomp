/* RenderWare pipeline library: the dependency pass of unlocking a pipeline. Working back from the
 * last node, each node collects the clusters that it and the nodes after it require, dropping
 * requirements that every path to them invalidates; the clusters that each node passes on to the
 * next are then traced into scopes, each scope is given a packet slot, and the slots,
 * the pipeline clusters and the embedded packet are laid out in the scratch space of the
 * pipeline's superblock. */
#include "rw/rwcore.h"
#include <string.h>

/* Called once for each distinct cluster definition of a list of scopes (name and second parameter
 * inferred; the one callback here ignores it) */
typedef void (*rxEnumClustersCallBack)(RxClusterDefinition *clusterDef, RwUInt32 clusterIndex,
                                       void *data);

/* Finds the entry for a cluster in a node's requirements; NULL if there is none */
static RwReqEntry *_ReqSearch4Cluster(rxReq *req, RxClusterDefinition *clusterDef) {
    if (req->numReqs != 0) {
        RwReqEntry *reqentry = req->reqs;
        RwUInt32 n;

        for (n = 0; n < req->numReqs; n++) {
            if (reqentry->clusterDef == clusterDef) {
                return reqentry;
            }
            reqentry++;
        }
    }
    return NULL;
}

/* Removes an entry from a node's requirements, moving the last entry into its place */
static void _ReqDeleteEntry(rxReq *req, RwReqEntry *reqentry) {
    if (reqentry != &req->reqs[req->numReqs - 1]) {
        *reqentry = req->reqs[req->numReqs - 1];
    }
    req->numReqs--;
}

/* The index of a cluster among a node's clusters of interest; -1 if it is not one of them */
static RwUInt32 _IoSpecSearch4Cluster(RxIoSpec *iospec, RxClusterDefinition *clusterDef) {
    RwUInt32 i;

    for (i = 0; i < iospec->numClustersOfInterest; i++) {
        if (iospec->clustersOfInterest[i].clusterDef == clusterDef) {
            return i;
        }
    }
    return (RwUInt32)-1;
}

/* An entry of a node's requirements by index; NULL past the last one (name inferred). MWCC types
 * a conditional with the plain (void *)0 NULL as void *; the typed null keeps it an entry pointer
 * (with plain NULL, _TraceClusterScopes and _ForAllNodesWriteClusterAllocations allocate registers
 * differently). */
#define ReqGetEntry(req, index)                                                                    \
    ((index) < (req)->numReqs ? &(req)->reqs[index] : (RwReqEntry *)NULL)

/* One input of a node invalidates a cluster: when none of its inputs leaves the cluster valid any
 * more, the node no longer requires it, and neither do the nodes after it that only get the
 * cluster from this node */
static void _PropDownElimPath(RxPipeline *pipeline, RxPipelineNode *node,
                              RxClusterDefinition *clusterDef) {
    RwUInt32 i;
    rxReq *req = node->topSortData->req;
    RxIoSpec *iospec = &node->nodeDef->io;
    RwReqEntry *reqentry = _ReqSearch4Cluster(req, clusterDef);

    if (reqentry != NULL) {
        if (--reqentry->inputs == 0) {
            _ReqDeleteEntry(node->topSortData->req, reqentry);
            for (i = 0; i < node->numOutputs; i++) {
                if (node->outputs[i] != (RwUInt32)-1) {
                    RxOutputSpec *outspec = &node->nodeDef->io.outputs[i];
                    RwUInt32 n = _IoSpecSearch4Cluster(iospec, clusterDef);
                    RxClusterValid presinout;

                    if (n == (RwUInt32)-1) {
                        presinout = outspec->allOtherClusters;
                    } else {
                        presinout = outspec->outputClusters[n];
                    }
                    if (presinout == rxCLVALID_NOCHANGE) {
                        _PropDownElimPath(pipeline, &pipeline->nodes[node->outputs[i]], clusterDef);
                    }
                }
            }
        }
    }
}

/* Creates the requirement list of a node in the scratch space; NULL when it runs out */
static inline rxReq *_ReqCreate(RwUInt32 maxReqs, RxPipelineNode *node) {
    rxReq *req = StalacTiteAlloc(sizeof(rxReq));

    if (req != NULL) {
        req->reqs = StalacTiteAlloc(maxReqs * sizeof(RwReqEntry));
        if (req->reqs != NULL) {
            req->maxReqs = maxReqs;
            req->numReqs = 0;
            req->node = node;
            req->slotsUsed = 0;
            return req;
        }
    }
    return NULL;
}

/* Adds a cluster to a node's requirements, or makes an existing entry required when the new
 * requirement is; returns the entry */
static inline RwReqEntry *_ReqAddEntry(rxReq *req, RxClusterDefinition *clusterDef,
                                       RxClusterValidityReq required, RwUInt32 inputs,
                                       RxPipelineNode *originatingNode) {
    RwReqEntry *reqentry = _ReqSearch4Cluster(req, clusterDef);

    if (reqentry != NULL) {
        if (required == rxCLREQ_REQUIRED) {
            reqentry->required = rxCLREQ_REQUIRED;
            reqentry->originatingNode = originatingNode;
        }
        return reqentry;
    }

    reqentry = &req->reqs[req->numReqs];
    req->numReqs++;
    reqentry->clusterDef = clusterDef;
    reqentry->required = required;
    reqentry->inputs = inputs;
    reqentry->next = NULL;
    reqentry->req = req;
    reqentry->st = NULL;
    reqentry->outbf = 0;
    reqentry->assignedslot = (RwUInt32)-1;
    reqentry->originatingNode = originatingNode;
    return reqentry;
}

/* From the last node back, gathers what each node and the nodes after it require. A cluster an
 * output leaves unchanged is required from the node itself; one the output invalidates no longer
 * reaches the next node through that input; one the output creates satisfies the requirement,
 * and an output that does not create a required cluster is an error. Returns 0 or the error
 * code. */
static RwUInt32 _PropagateDependenciesAndKillDeadPaths(RxPipeline *pipeline) {
    RxNodeDefinition *nodeDef;
    RwUInt32 i = pipeline->numNodes;
    RxPipelineNode *node = &pipeline->nodes[i - 1];

    do {
        RwUInt32 numUniqueClusters;
        rxReq *req;
        RwUInt32 j;
        RwUInt32 k;

        nodeDef = node->nodeDef;
        for (j = 0; j < nodeDef->io.numClustersOfInterest; j++) {
            RxClusterDefinition *cluster = nodeDef->io.clustersOfInterest[j].clusterDef;

            if (cluster == NULL) {
                RWERRORCORE((E_RX_DEP_NULLCLUSTERDEF, node->nodeDef->name, j));
                return E_RX_DEP_NULLCLUSTERDEF;
            }
            for (k = j + 1; k < nodeDef->io.numClustersOfInterest; k++) {
                RxClusterDefinition *cluster2 = nodeDef->io.clustersOfInterest[k].clusterDef;

                if (cluster == cluster2) {
                    RWERRORCORE(
                        (E_RX_DEP_DUPLICATECLUSTERDEFS, node->nodeDef->name, cluster2->name));
                    return E_RX_DEP_DUPLICATECLUSTERDEFS;
                }
            }
        }

        numUniqueClusters = PipelineCalcNumUniqueClusters(pipeline);
        req = _ReqCreate(numUniqueClusters, node);
        node->topSortData->req = req;
        if (req == NULL) {
            RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
            return E_RX_DEP_OUTOFMEMORY;
        }

        for (j = 0; j < node->numOutputs; j++) {
            if (node->outputs[j] != (RwUInt32)-1) {
                RxPipelineNode *outnode = &pipeline->nodes[node->outputs[j]];
                RxOutputSpec *outspec = &node->nodeDef->io.outputs[j];

                for (k = 0; k < outnode->topSortData->req->numReqs; k++) {
                    RwReqEntry *nextEntry = ReqGetEntry(outnode->topSortData->req, k);
                    RxClusterDefinition *cluster = nextEntry->clusterDef;
                    RwUInt32 n = _IoSpecSearch4Cluster(&nodeDef->io, cluster);
                    RxClusterValid presinout;

                    if (n == (RwUInt32)-1) {
                        presinout = outspec->allOtherClusters;
                    } else {
                        presinout = outspec->outputClusters[n];
                    }
                    if (presinout == rxCLVALID_NOCHANGE) {
                        RwReqEntry *entry =
                            _ReqAddEntry(node->topSortData->req, cluster, nextEntry->required,
                                         node->topSortData->numIns, nextEntry->originatingNode);

                        if (entry == NULL) {
                            RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
                            return E_RX_DEP_OUTOFMEMORY;
                        }
                    } else if (nextEntry->required == rxCLREQ_REQUIRED) {
                        if (presinout != rxCLVALID_VALID) {
                            RWERRORCORE((E_RX_DEP_DEPENDENCIESMISMATCH, nextEntry->clusterDef->name,
                                         nextEntry->originatingNode->nodeDef->name,
                                         node->nodeDef->name, j, outspec->name));
                            return E_RX_DEP_DEPENDENCIESMISMATCH;
                        }
                    } else if (presinout == rxCLVALID_INVALID) {
                        _PropDownElimPath(pipeline, outnode, cluster);
                    }
                }
            }
        }

        for (j = 0; j < nodeDef->io.numClustersOfInterest; j++) {
            if (nodeDef->io.inputRequirements[j] != rxCLREQ_DONTWANT) {
                RwReqEntry *entry = _ReqAddEntry(
                    node->topSortData->req, nodeDef->io.clustersOfInterest[j].clusterDef,
                    nodeDef->io.inputRequirements[j], node->topSortData->numIns, node);

                if (entry == NULL) {
                    RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
                    return E_RX_DEP_OUTOFMEMORY;
                }
            }
        }
        node--;
    } while (--i != 0);
    return 0;
}

/* From the first node on, adds the clusters that each node forces present or that its outputs
 * create, and marks in each entry the outputs that pass its cluster on. Returns 0 or the error
 * code. */
static RwUInt32 _ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields(RxPipeline *pipeline) {
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 k;
    RxPipelineNode *node;

    i = pipeline->numNodes;
    node = &pipeline->nodes[0];

    do {
        RxIoSpec *iospec = &node->nodeDef->io;

        for (j = 0; j < iospec->numClustersOfInterest; j++) {
            RxClusterRef *clusterRef = &iospec->clustersOfInterest[j];

            if (clusterRef->forcePresent) {
                RwReqEntry *entry = _ReqAddEntry(node->topSortData->req, clusterRef->clusterDef,
                                                 rxCLREQ_DONTWANT, 1, node);

                if (entry == NULL) {
                    RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
                    return E_RX_DEP_OUTOFMEMORY;
                }
            }
        }

        for (j = 0; j < node->numOutputs; j++) {
            if (node->outputs[j] != (RwUInt32)-1) {
                RxPipelineNode *outnode = &pipeline->nodes[node->outputs[j]];
                RxOutputSpec *outspec = &node->nodeDef->io.outputs[j];

                for (k = 0; k < outnode->topSortData->req->numReqs; k++) {
                    RwReqEntry *nextEntry = ReqGetEntry(outnode->topSortData->req, k);
                    RwUInt32 n = _IoSpecSearch4Cluster(iospec, nextEntry->clusterDef);
                    RxClusterValid presinout;

                    if (n == (RwUInt32)-1) {
                        presinout = outspec->allOtherClusters;
                    } else {
                        presinout = outspec->outputClusters[n];
                    }
                    if (presinout != rxCLVALID_INVALID) {
                        RwReqEntry *entry;

                        if (presinout != rxCLVALID_NOCHANGE) {
                            entry = _ReqAddEntry(node->topSortData->req, nextEntry->clusterDef,
                                                 rxCLREQ_DONTWANT, 1, node);
                            if (entry == NULL) {
                                RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
                                return E_RX_DEP_OUTOFMEMORY;
                            }
                        } else {
                            entry =
                                _ReqSearch4Cluster(node->topSortData->req, nextEntry->clusterDef);
                        }
                        if (entry != NULL) {
                            entry->outbf |= 1 << j;
                        }
                    }
                }
            }
        }
        node++;
    } while (--i != 0);
    return 0;
}

/* Creates a scope in the scratch space and puts it at the head of the list; NULL when the
 * scratch space runs out */
static inline RwScopeTrace *_ScopeTraceCreate(RwScopeTrace **headref) {
    RwScopeTrace *scopetrace = StalacTiteAlloc(sizeof(RwScopeTrace));

    if (scopetrace != NULL) {
        scopetrace->continuation = NULL;
        scopetrace->head = NULL;
        scopetrace->parent = NULL;
        scopetrace->next = *headref;
        *headref = scopetrace;
        return scopetrace;
    }
    return NULL;
}

/* Adds a requirement to a scope */
static inline void _ScopeTraceAddEntry(RwScopeTrace *scopetrace, RwReqEntry *reqentry) {
    reqentry->next = scopetrace->head;
    scopetrace->head = reqentry;
}

/* Merges the scope of q into the scope of p, unless they already are one scope; *headref is the
 * first of the list of scopes */
static inline void _ScopeTraceMerge(RwScopeTrace **headref, RwScopeTrace *p, RwScopeTrace *q) {
    RwScopeTrace *proot = p;
    RwScopeTrace *qroot = q;

    while (proot->parent != NULL) {
        proot = proot->parent;
    }
    while (qroot->parent != NULL) {
        qroot = qroot->parent;
    }
    if (proot != qroot) {
        RwScopeTrace *prootfinalpage = proot;

        while (prootfinalpage->continuation != NULL) {
            prootfinalpage = prootfinalpage->continuation;
        }
        prootfinalpage->continuation = qroot;
        qroot->parent = proot;

        /* unlink the scope of q from the list of scopes */
        while (*headref != qroot) {
            headref = &(*headref)->next;
        }
        *headref = (*headref)->next;
    }
}

/* Gives every requirement a scope: an entry that the previous node passes on (an output keeps
 * the cluster valid) joins the scope of that node's entry. Returns 0 or the error code. */
static RwUInt32 _TraceClusterScopes(RxPipeline *pipeline, RwScopeTrace **stheadref) {
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 k;
    RxPipelineNode *node;

    i = pipeline->numNodes;
    node = &pipeline->nodes[0];
    do {
        for (k = 0; k < node->topSortData->req->numReqs; k++) {
            RwReqEntry *reqentry = ReqGetEntry(node->topSortData->req, k);

            if (reqentry->st == NULL) {
                if ((reqentry->st = _ScopeTraceCreate(stheadref)) == NULL) {
                    RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
                    return E_RX_DEP_OUTOFMEMORY;
                }
                _ScopeTraceAddEntry(reqentry->st, reqentry);
            }
        }

        for (j = 0; j < node->numOutputs; j++) {
            if (node->outputs[j] != (RwUInt32)-1) {
                RxPipelineNode *outnode = &pipeline->nodes[node->outputs[j]];

                for (k = 0; k < outnode->topSortData->req->numReqs; k++) {
                    RwReqEntry *reqentry = ReqGetEntry(outnode->topSortData->req, k);

                    if (reqentry->required != rxCLREQ_DONTWANT) {
                        RwReqEntry *drivingreqe =
                            _ReqSearch4Cluster(node->topSortData->req, reqentry->clusterDef);

                        if (drivingreqe != NULL && (drivingreqe->outbf & (1 << j))) {
                            if (reqentry->st == NULL) {
                                _ScopeTraceAddEntry(drivingreqe->st, reqentry);
                                reqentry->st = drivingreqe->st;
                            } else {
                                _ScopeTraceMerge(stheadref, reqentry->st, drivingreqe->st);
                            }
                        }
                    }
                }
            }
        }
        node++;
    } while (--i != 0);
    return 0;
}

/* Gives each scope the lowest packet slot that none of its nodes uses yet and sets the pipeline's
 * slot count. Returns 0. */
static RwUInt32 _AssignClusterSlots(RxPipeline *pipeline, RwScopeTrace **stheadref) {
    RwUInt32 numslotsused = 0;
    RwScopeTrace *st = *stheadref;

    while (st != NULL) {
        RwScopeTrace *st2;
        RwUInt32 unavailslots = 0;
        RwUInt32 assignedslot;

        st2 = st;
        do {
            RwReqEntry *reqentry = st2->head;

            while (reqentry != NULL) {
                unavailslots |= reqentry->req->slotsUsed;
                reqentry = reqentry->next;
            }
            st2 = st2->continuation;
        } while (st2 != NULL);

        assignedslot = 0;
        while (unavailslots & 1) {
            unavailslots >>= 1;
            assignedslot++;
        }
        if (assignedslot >= numslotsused) {
            numslotsused = assignedslot + 1;
        }

        st2 = st;
        do {
            RwReqEntry *reqentry = st2->head;

            while (reqentry != NULL) {
                reqentry->assignedslot = assignedslot;
                reqentry->req->slotsUsed |= 1 << assignedslot;
                reqentry = reqentry->next;
            }
            st2 = st2->continuation;
        } while (st2 != NULL);

        st = st->next;
    }
    pipeline->packetNumClusterSlots = numslotsused;
    return 0;
}

/* Adds a pipeline cluster for a cluster definition in the scratch space; data points to the
 * first pipeline cluster, set by the first call */
static void _MyEnumPipelineClustersCallBack(RxClusterDefinition *clusterdef, RwUInt32 clusterIndex,
                                            void *data) {
    RxPipelineCluster **array = data;
    RxPipelineCluster *pipelineCluster = StalacMiteAlloc(sizeof(RxPipelineCluster));

    if (*array == NULL) {
        *array = pipelineCluster;
    }
    pipelineCluster->clusterRef = clusterdef;
    pipelineCluster->creationAttributes = clusterdef->defaultAttributes;
}

/* Calls fp, when there is one, once for each distinct cluster definition of the scopes.
 * Returns how many there are */
static inline RwUInt32 _EnumPipelineClusters(RwScopeTrace *head, rxEnumClustersCallBack fp,
                                             void *callbackprivatedata) {
    RwUInt32 numpipelineclusters = 0;
    RwScopeTrace *st;

    for (st = head; st != NULL; st = st->next) {
        RwScopeTrace *stdedupe;

        /* look for an earlier scope with the same cluster definition */
        for (stdedupe = head; stdedupe != st; stdedupe = stdedupe->next) {
            if (stdedupe->head->clusterDef == st->head->clusterDef) {
                break;
            }
        }
        if (stdedupe == st) {
            if (fp != NULL) {
                fp(st->head->clusterDef, numpipelineclusters, callbackprivatedata);
            }
            numpipelineclusters++;
        }
    }
    return numpipelineclusters;
}

/* Counts the requirements of the first node that are required or optional */
static inline RwUInt32 _CountHeadNodeRqdsAndOpts(RxPipeline *pipeline) {
    RxPipelineNode *node = &pipeline->nodes[0];
    RwUInt32 i;
    RwUInt32 count = 0;

    for (i = 0; i < node->topSortData->req->numReqs; i++) {
        RwReqEntry *reqentry = ReqGetEntry(node->topSortData->req, i);

        if (reqentry->required == rxCLREQ_REQUIRED || reqentry->required == rxCLREQ_OPTIONAL) {
            count++;
        }
    }
    return count;
}

/* Writes the required and optional requirements of the first node as the pipeline's input
 * requirements, sorted by cluster definition */
static inline void _WriteHeadNodeRqdsAndOpts2PipelineRequirements(RxPipeline *pipeline) {
    RxPipelineNode *node = &pipeline->nodes[0];
    RwUInt32 i;
    RwUInt32 count = 0;

    for (i = 0; i < node->topSortData->req->numReqs; i++) {
        RwReqEntry *reqentry = ReqGetEntry(node->topSortData->req, i);

        if (reqentry->required == rxCLREQ_REQUIRED || reqentry->required == rxCLREQ_OPTIONAL) {
            RxPipelineRequiresCluster *reqcl = &pipeline->inputRequirements[count++];

            reqcl->clusterDef = reqentry->clusterDef;
            reqcl->rqdOrOpt = reqentry->required;
            reqcl->slotIndex = reqentry->assignedslot;
        }
    }
    pipeline->numInputRequirements = count;
    _rx_rxRadixExchangeSort(pipeline->inputRequirements, pipeline->numInputRequirements,
                            sizeof(RxPipelineRequiresCluster), 0, 0, (RwUInt32)-1);
}

/* Lays out the packet tables in the scratch space: the embedded packet, the pipeline clusters,
 * each node's slot cluster table, slot continuity masks, cluster of interest slots and private
 * data, and the pipeline's input requirements sorted by cluster definition. Returns 0. */
static RwUInt32 _ForAllNodesWriteClusterAllocations(RxPipeline *pipeline, RwScopeTrace *stHead) {
    RwUInt32 numPipelineRequiresClusters;
    RwUInt32 numPipelineClusters;
    RxPipelineCluster *pipelineClusters;
    RxPipelineNode *node;
    RwUInt8 *titeBase;
    RwUInt8 *miteBase;
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 k;
    RwUInt32 slotsContinueAND;

    numPipelineRequiresClusters = _CountHeadNodeRqdsAndOpts(pipeline);
    numPipelineClusters = _EnumPipelineClusters(stHead, NULL, NULL);

    /* clear what is left of the scratch space */
    titeBase = StalacTiteAlloc(0);
    miteBase = StalacMiteAlloc(0);
    memset(miteBase, 0, titeBase - miteBase);

    pipeline->embeddedPacket = StalacMiteAlloc(
        sizeof(RxPacket) + (pipeline->packetNumClusterSlots - 1) * sizeof(RxCluster));
    pipeline->embeddedPacket->numClusters = pipeline->packetNumClusterSlots;
    pipeline->embeddedPacket->pipeline = pipeline;
    pipeline->embeddedPacketState = rxPKST_PACKETLESS;

    pipelineClusters = NULL;
    _EnumPipelineClusters(stHead, _MyEnumPipelineClustersCallBack, &pipelineClusters);

    for (i = 0; i < pipeline->numNodes; i++) {
        node = &pipeline->nodes[i];

        if (pipeline->packetNumClusterSlots != 0) {
            node->slotClusterRefs =
                StalacMiteAlloc(pipeline->packetNumClusterSlots * sizeof(RxPipelineCluster *));
        }
        node->slotsContinue =
            StalacMiteAlloc((pipeline->packetNumClusterSlots + 1) * sizeof(RwUInt32));
        if (node->nodeDef->io.numClustersOfInterest != 0) {
            node->inputToClusterSlot =
                StalacMiteAlloc(node->nodeDef->io.numClustersOfInterest * sizeof(RwUInt32));
        }
        if (node->nodeDef->pipelineNodePrivateDataSize != 0) {
            node->privateData =
                StalacMiteAlloc((node->nodeDef->pipelineNodePrivateDataSize + 3) & ~3);
        }

        /* the first continuity mask is of the outputs that pass on every cluster */
        slotsContinueAND = (RwUInt32)-1;
        for (j = 0; j < node->topSortData->req->numReqs; j++) {
            RxPipelineCluster *pipelineCluster = NULL;
            RwReqEntry *reqEntry = ReqGetEntry(node->topSortData->req, j);

            for (k = 0; k < numPipelineClusters; k++) {
                if (pipelineClusters[k].clusterRef == reqEntry->clusterDef) {
                    pipelineCluster = &pipelineClusters[k];
                    break;
                }
            }
            node->slotClusterRefs[reqEntry->assignedslot] = pipelineCluster;
            node->slotsContinue[reqEntry->assignedslot + 1] = reqEntry->outbf;
            slotsContinueAND &= reqEntry->outbf;
        }
        node->slotsContinue[0] = slotsContinueAND;

        for (j = 0; j < node->nodeDef->io.numClustersOfInterest; j++) {
            node->inputToClusterSlot[j] = (RwUInt32)-1;
            for (k = 0; k < pipeline->packetNumClusterSlots; k++) {
                if (node->slotClusterRefs[k] != NULL &&
                    node->slotClusterRefs[k]->clusterRef ==
                        node->nodeDef->io.clustersOfInterest[j].clusterDef) {
                    node->inputToClusterSlot[j] = k;
                    break;
                }
            }
        }
    }

    if (numPipelineRequiresClusters != 0) {
        pipeline->inputRequirements =
            StalacMiteAlloc(numPipelineRequiresClusters * sizeof(RxPipelineRequiresCluster));
    }
    _WriteHeadNodeRqdsAndOpts2PipelineRequirements(pipeline);
    return 0;
}

RwUInt32 _rxChaseDependencies(RxPipeline *pipeline) {
    RwScopeTrace *sthead = NULL;
    RwUInt32 result;

    result = _PropagateDependenciesAndKillDeadPaths(pipeline);
    if (result == 0) {
        result = _ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields(pipeline);
        if (result == 0) {
            result = _TraceClusterScopes(pipeline, &sthead);
            if (result == 0) {
                result = _AssignClusterSlots(pipeline, &sthead);
                if (result == 0) {
                    result = _ForAllNodesWriteClusterAllocations(pipeline, sthead);
                }
            }
        }
    }
    return result;
}
