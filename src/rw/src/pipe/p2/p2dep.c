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
        RwReqEntry *entry = req->reqs;
        RwUInt32 i;

        for (i = 0; i < req->numReqs; i++) {
            if (entry->clusterDef == clusterDef) {
                return entry;
            }
            entry++;
        }
    }
    return NULL;
}

/* Removes an entry from a node's requirements, moving the last entry into its place */
static void _ReqDeleteEntry(rxReq *req, RwReqEntry *entry) {
    if (entry != &req->reqs[req->numReqs - 1]) {
        *entry = req->reqs[req->numReqs - 1];
    }
    req->numReqs--;
}

/* The index of a cluster among a node's clusters of interest; -1 if it is not one of them */
static RwUInt32 _IoSpecSearch4Cluster(RxIoSpec *io, RxClusterDefinition *clusterDef) {
    RwUInt32 i;

    for (i = 0; i < io->numClustersOfInterest; i++) {
        if (io->clustersOfInterest[i].clusterDef == clusterDef) {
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
    RxIoSpec *io = &node->nodeDef->io;
    RwReqEntry *entry = _ReqSearch4Cluster(req, clusterDef);

    if (entry != NULL) {
        if (--entry->inputs == 0) {
            _ReqDeleteEntry(node->topSortData->req, entry);
            for (i = 0; i < node->numOutputs; i++) {
                if (node->outputs[i] != (RwUInt32)-1) {
                    RxOutputSpec *output = &node->nodeDef->io.outputs[i];
                    RwUInt32 index = _IoSpecSearch4Cluster(io, clusterDef);
                    RxClusterValid valid;

                    if (index == (RwUInt32)-1) {
                        valid = output->allOtherClusters;
                    } else {
                        valid = output->outputClusters[index];
                    }
                    if (valid == rxCLVALID_NOCHANGE) {
                        _PropDownElimPath(pipeline, &pipeline->nodes[node->outputs[i]], clusterDef);
                    }
                }
            }
        }
    }
}

/* Creates the requirement list of a node in the scratch space; NULL when it runs out (name
 * inferred) */
static inline rxReq *ReqCreate(RwUInt32 maxReqs, RxPipelineNode *node) {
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
 * requirement is; returns the entry (name inferred) */
static inline RwReqEntry *ReqAddEntry(rxReq *req, RxClusterDefinition *clusterDef,
                                      RxClusterValidityReq rqdOrOpt, RwUInt32 numIns,
                                      RxPipelineNode *node) {
    RwReqEntry *entry = _ReqSearch4Cluster(req, clusterDef);

    if (entry != NULL) {
        if (rqdOrOpt == rxCLREQ_REQUIRED) {
            entry->required = rxCLREQ_REQUIRED;
            entry->originatingNode = node;
        }
        return entry;
    }

    entry = &req->reqs[req->numReqs];
    req->numReqs++;
    entry->clusterDef = clusterDef;
    entry->required = rqdOrOpt;
    entry->inputs = numIns;
    entry->next = NULL;
    entry->req = req;
    entry->st = NULL;
    entry->outbf = 0;
    entry->assignedslot = (RwUInt32)-1;
    entry->originatingNode = node;
    return entry;
}

/* From the last node back, gathers what each node and the nodes after it require. A cluster an
 * output leaves unchanged is required from the node itself; one the output invalidates no longer
 * reaches the next node through that input; one the output creates satisfies the requirement,
 * and an output that does not create a required cluster is an error. Returns 0 or the error
 * code. */
static RwUInt32 _PropagateDependenciesAndKillDeadPaths(RxPipeline *pipeline) {
    RxNodeDefinition *nodeDef;
    RwUInt32 count = pipeline->numNodes;
    RxPipelineNode *node = &pipeline->nodes[count - 1];

    do {
        RwUInt32 numClusters;
        rxReq *req;
        RwUInt32 i;
        RwUInt32 j;

        nodeDef = node->nodeDef;
        for (i = 0; i < nodeDef->io.numClustersOfInterest; i++) {
            RxClusterDefinition *clusterDef = nodeDef->io.clustersOfInterest[i].clusterDef;

            if (clusterDef == NULL) {
                RWERRORCORE((E_RX_DEP_NULLCLUSTERDEF, node->nodeDef->name, i));
                return E_RX_DEP_NULLCLUSTERDEF;
            }
            for (j = i + 1; j < nodeDef->io.numClustersOfInterest; j++) {
                RxClusterDefinition *other = nodeDef->io.clustersOfInterest[j].clusterDef;

                if (clusterDef == other) {
                    RWERRORCORE((E_RX_DEP_DUPLICATECLUSTERDEFS, node->nodeDef->name, other->name));
                    return E_RX_DEP_DUPLICATECLUSTERDEFS;
                }
            }
        }

        numClusters = PipelineCalcNumUniqueClusters(pipeline);
        req = ReqCreate(numClusters, node);
        node->topSortData->req = req;
        if (req == NULL) {
            RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
            return E_RX_DEP_OUTOFMEMORY;
        }

        for (i = 0; i < node->numOutputs; i++) {
            if (node->outputs[i] != (RwUInt32)-1) {
                RxPipelineNode *next = &pipeline->nodes[node->outputs[i]];
                RxOutputSpec *output = &node->nodeDef->io.outputs[i];

                for (j = 0; j < next->topSortData->req->numReqs; j++) {
                    RwReqEntry *nextEntry = ReqGetEntry(next->topSortData->req, j);
                    RxClusterDefinition *clusterDef = nextEntry->clusterDef;
                    RwUInt32 index = _IoSpecSearch4Cluster(&nodeDef->io, clusterDef);
                    RxClusterValid valid;

                    if (index == (RwUInt32)-1) {
                        valid = output->allOtherClusters;
                    } else {
                        valid = output->outputClusters[index];
                    }
                    if (valid == rxCLVALID_NOCHANGE) {
                        RwReqEntry *entry =
                            ReqAddEntry(node->topSortData->req, clusterDef, nextEntry->required,
                                        node->topSortData->numIns, nextEntry->originatingNode);

                        if (entry == NULL) {
                            RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
                            return E_RX_DEP_OUTOFMEMORY;
                        }
                    } else if (nextEntry->required == rxCLREQ_REQUIRED) {
                        if (valid != rxCLVALID_VALID) {
                            RWERRORCORE((E_RX_DEP_DEPENDENCIESMISMATCH, nextEntry->clusterDef->name,
                                         nextEntry->originatingNode->nodeDef->name,
                                         node->nodeDef->name, i, output->name));
                            return E_RX_DEP_DEPENDENCIESMISMATCH;
                        }
                    } else if (valid == rxCLVALID_INVALID) {
                        _PropDownElimPath(pipeline, next, clusterDef);
                    }
                }
            }
        }

        for (i = 0; i < nodeDef->io.numClustersOfInterest; i++) {
            if (nodeDef->io.inputRequirements[i] != rxCLREQ_DONTWANT) {
                RwReqEntry *entry = ReqAddEntry(
                    node->topSortData->req, nodeDef->io.clustersOfInterest[i].clusterDef,
                    nodeDef->io.inputRequirements[i], node->topSortData->numIns, node);

                if (entry == NULL) {
                    RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
                    return E_RX_DEP_OUTOFMEMORY;
                }
            }
        }
        node--;
    } while (--count != 0);
    return 0;
}

/* From the first node on, adds the clusters that each node forces present or that its outputs
 * create, and marks in each entry the outputs that pass its cluster on. Returns 0 or the error
 * code. */
static RwUInt32 _ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields(RxPipeline *pipeline) {
    RwUInt32 count;
    RwUInt32 i;
    RwUInt32 j;
    RxPipelineNode *node;

    count = pipeline->numNodes;
    node = &pipeline->nodes[0];

    do {
        RxIoSpec *io = &node->nodeDef->io;

        for (i = 0; i < io->numClustersOfInterest; i++) {
            RxClusterRef *clusterRef = &io->clustersOfInterest[i];

            if (clusterRef->forcePresent) {
                RwReqEntry *entry = ReqAddEntry(node->topSortData->req, clusterRef->clusterDef,
                                                rxCLREQ_DONTWANT, 1, node);

                if (entry == NULL) {
                    RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
                    return E_RX_DEP_OUTOFMEMORY;
                }
            }
        }

        for (i = 0; i < node->numOutputs; i++) {
            if (node->outputs[i] != (RwUInt32)-1) {
                RxPipelineNode *next = &pipeline->nodes[node->outputs[i]];
                RxOutputSpec *output = &node->nodeDef->io.outputs[i];

                for (j = 0; j < next->topSortData->req->numReqs; j++) {
                    RwReqEntry *nextEntry = ReqGetEntry(next->topSortData->req, j);
                    RwUInt32 index = _IoSpecSearch4Cluster(io, nextEntry->clusterDef);
                    RxClusterValid valid;

                    if (index == (RwUInt32)-1) {
                        valid = output->allOtherClusters;
                    } else {
                        valid = output->outputClusters[index];
                    }
                    if (valid != rxCLVALID_INVALID) {
                        RwReqEntry *entry;

                        if (valid != rxCLVALID_NOCHANGE) {
                            entry = ReqAddEntry(node->topSortData->req, nextEntry->clusterDef,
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
                            entry->outbf |= 1 << i;
                        }
                    }
                }
            }
        }
        node++;
    } while (--count != 0);
    return 0;
}

/* Creates a scope in the scratch space and puts it at the head of the list; NULL when the
 * scratch space runs out (name inferred) */
static inline RwScopeTrace *ScopeTraceCreate(RwScopeTrace **scopes) {
    RwScopeTrace *scope = StalacTiteAlloc(sizeof(RwScopeTrace));

    if (scope != NULL) {
        scope->continuation = NULL;
        scope->head = NULL;
        scope->parent = NULL;
        scope->next = *scopes;
        *scopes = scope;
        return scope;
    }
    return NULL;
}

/* Adds a requirement to a scope (name inferred) */
static inline void ScopeTraceAddEntry(RwScopeTrace *scope, RwReqEntry *entry) {
    entry->next = scope->head;
    scope->head = entry;
}

/* Merges the scope of other into the scope of scope, unless they already are one scope; scopes
 * is the list of scopes (name inferred) */
static inline void ScopeTraceMerge(RwScopeTrace *scope, RwScopeTrace *other,
                                   RwScopeTrace **scopes) {
    while (scope->parent != NULL) {
        scope = scope->parent;
    }
    while (other->parent != NULL) {
        other = other->parent;
    }
    if (scope != other) {
        RwScopeTrace *last = scope;

        while (last->continuation != NULL) {
            last = last->continuation;
        }
        last->continuation = other;
        other->parent = scope;

        /* unlink other from the list of scopes */
        while (*scopes != other) {
            scopes = &(*scopes)->next;
        }
        *scopes = (*scopes)->next;
    }
}

/* Gives every requirement a scope: an entry that the previous node passes on (an output keeps
 * the cluster valid) joins the scope of that node's entry. Returns 0 or the error code. */
static RwUInt32 _TraceClusterScopes(RxPipeline *pipeline, RwScopeTrace **scopes) {
    RwUInt32 count;
    RwUInt32 i;
    RwUInt32 j;
    RxPipelineNode *node;

    count = pipeline->numNodes;
    node = &pipeline->nodes[0];
    do {
        for (j = 0; j < node->topSortData->req->numReqs; j++) {
            RwReqEntry *entry = ReqGetEntry(node->topSortData->req, j);

            if (entry->st == NULL) {
                if ((entry->st = ScopeTraceCreate(scopes)) == NULL) {
                    RWERRORCORE((E_RX_DEP_OUTOFMEMORY));
                    return E_RX_DEP_OUTOFMEMORY;
                }
                ScopeTraceAddEntry(entry->st, entry);
            }
        }

        for (i = 0; i < node->numOutputs; i++) {
            if (node->outputs[i] != (RwUInt32)-1) {
                RxPipelineNode *next = &pipeline->nodes[node->outputs[i]];

                for (j = 0; j < next->topSortData->req->numReqs; j++) {
                    RwReqEntry *nextEntry = ReqGetEntry(next->topSortData->req, j);

                    if (nextEntry->required != rxCLREQ_DONTWANT) {
                        RwReqEntry *entry =
                            _ReqSearch4Cluster(node->topSortData->req, nextEntry->clusterDef);

                        if (entry != NULL && (entry->outbf & (1 << i))) {
                            if (nextEntry->st == NULL) {
                                ScopeTraceAddEntry(entry->st, nextEntry);
                                nextEntry->st = entry->st;
                            } else {
                                ScopeTraceMerge(nextEntry->st, entry->st, scopes);
                            }
                        }
                    }
                }
            }
        }
        node++;
    } while (--count != 0);
    return 0;
}

/* Gives each scope the lowest packet slot that none of its nodes uses yet and sets the pipeline's
 * slot count. Returns 0. */
static RwUInt32 _AssignClusterSlots(RxPipeline *pipeline, RwScopeTrace **scopes) {
    RwUInt32 numSlots = 0;
    RwScopeTrace *scope = *scopes;

    while (scope != NULL) {
        RwScopeTrace *merged;
        RwUInt32 slotsUsed = 0;
        RwUInt32 slot;

        merged = scope;
        do {
            RwReqEntry *entry = merged->head;

            while (entry != NULL) {
                slotsUsed |= entry->req->slotsUsed;
                entry = entry->next;
            }
            merged = merged->continuation;
        } while (merged != NULL);

        slot = 0;
        while (slotsUsed & 1) {
            slotsUsed >>= 1;
            slot++;
        }
        if (slot >= numSlots) {
            numSlots = slot + 1;
        }

        merged = scope;
        do {
            RwReqEntry *entry = merged->head;

            while (entry != NULL) {
                entry->assignedslot = slot;
                entry->req->slotsUsed |= 1 << slot;
                entry = entry->next;
            }
            merged = merged->continuation;
        } while (merged != NULL);

        scope = scope->next;
    }
    pipeline->packetNumClusterSlots = numSlots;
    return 0;
}

/* Adds a pipeline cluster for a cluster definition in the scratch space; data points to the
 * first pipeline cluster, set by the first call */
static void _MyEnumPipelineClustersCallBack(RxClusterDefinition *clusterDef, RwUInt32 clusterIndex,
                                            void *data) {
    RxPipelineCluster **first = data;
    RxPipelineCluster *cluster = StalacMiteAlloc(sizeof(RxPipelineCluster));

    if (*first == NULL) {
        *first = cluster;
    }
    cluster->clusterRef = clusterDef;
    cluster->creationAttributes = clusterDef->defaultAttributes;
}

/* Calls callBack, when there is one, once for each distinct cluster definition of the scopes.
 * Returns how many there are (name inferred) */
static inline RwUInt32 EnumPipelineClusters(RwScopeTrace *scopes, rxEnumClustersCallBack callBack,
                                            void *data) {
    RwUInt32 numClusters = 0;
    RwScopeTrace *scope;

    for (scope = scopes; scope != NULL; scope = scope->next) {
        RwScopeTrace *earlier;

        /* look for an earlier scope with the same cluster definition */
        for (earlier = scopes; earlier != scope; earlier = earlier->next) {
            if (earlier->head->clusterDef == scope->head->clusterDef) {
                break;
            }
        }
        if (earlier == scope) {
            if (callBack != NULL) {
                callBack(scope->head->clusterDef, numClusters, data);
            }
            numClusters++;
        }
    }
    return numClusters;
}

/* Counts the requirements of the first node that are required or optional (name inferred) */
static inline RwUInt32 CountHeadNodeRequirements(RxPipeline *pipeline) {
    RxPipelineNode *node = &pipeline->nodes[0];
    RwUInt32 i;
    RwUInt32 count = 0;

    for (i = 0; i < node->topSortData->req->numReqs; i++) {
        RwReqEntry *entry = ReqGetEntry(node->topSortData->req, i);

        if (entry->required == rxCLREQ_REQUIRED || entry->required == rxCLREQ_OPTIONAL) {
            count++;
        }
    }
    return count;
}

/* Writes the required and optional requirements of the first node as the pipeline's input
 * requirements, sorted by cluster definition (name inferred) */
static inline void WriteHeadNodeRequirements(RxPipeline *pipeline) {
    RxPipelineNode *node = &pipeline->nodes[0];
    RwUInt32 i;
    RwUInt32 count = 0;

    for (i = 0; i < node->topSortData->req->numReqs; i++) {
        RwReqEntry *entry = ReqGetEntry(node->topSortData->req, i);

        if (entry->required == rxCLREQ_REQUIRED || entry->required == rxCLREQ_OPTIONAL) {
            RxPipelineRequiresCluster *requirement = &pipeline->inputRequirements[count++];

            requirement->clusterDef = entry->clusterDef;
            requirement->rqdOrOpt = entry->required;
            requirement->slotIndex = entry->assignedslot;
        }
    }
    pipeline->numInputRequirements = count;
    _rx_rxRadixExchangeSort(pipeline->inputRequirements, pipeline->numInputRequirements,
                            sizeof(RxPipelineRequiresCluster), 0, 0, (RwUInt32)-1);
}

/* Lays out the packet tables in the scratch space: the embedded packet, the pipeline clusters,
 * each node's slot cluster table, slot continuity masks, cluster of interest slots and private
 * data, and the pipeline's input requirements sorted by cluster definition. Returns 0. */
static RwUInt32 _ForAllNodesWriteClusterAllocations(RxPipeline *pipeline, RwScopeTrace *scopes) {
    RwUInt32 numInputRequirements;
    RwUInt32 numClusters;
    RxPipelineCluster *clusters;
    RxPipelineNode *node;
    RwUInt8 *top;
    RwUInt8 *bottom;
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 k;
    RwUInt32 continuity;

    numInputRequirements = CountHeadNodeRequirements(pipeline);
    numClusters = EnumPipelineClusters(scopes, NULL, NULL);

    /* clear what is left of the scratch space */
    top = StalacTiteAlloc(0);
    bottom = StalacMiteAlloc(0);
    memset(bottom, 0, top - bottom);

    pipeline->embeddedPacket = StalacMiteAlloc(
        sizeof(RxPacket) + (pipeline->packetNumClusterSlots - 1) * sizeof(RxCluster));
    pipeline->embeddedPacket->numClusters = pipeline->packetNumClusterSlots;
    pipeline->embeddedPacket->pipeline = pipeline;
    pipeline->embeddedPacketState = rxPKST_PACKETLESS;

    clusters = NULL;
    EnumPipelineClusters(scopes, _MyEnumPipelineClustersCallBack, &clusters);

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
        continuity = (RwUInt32)-1;
        for (j = 0; j < node->topSortData->req->numReqs; j++) {
            RxPipelineCluster *cluster = NULL;
            RwReqEntry *entry = ReqGetEntry(node->topSortData->req, j);

            for (k = 0; k < numClusters; k++) {
                if (clusters[k].clusterRef == entry->clusterDef) {
                    cluster = &clusters[k];
                    break;
                }
            }
            node->slotClusterRefs[entry->assignedslot] = cluster;
            node->slotsContinue[entry->assignedslot + 1] = entry->outbf;
            continuity &= entry->outbf;
        }
        node->slotsContinue[0] = continuity;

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

    if (numInputRequirements != 0) {
        pipeline->inputRequirements =
            StalacMiteAlloc(numInputRequirements * sizeof(RxPipelineRequiresCluster));
    }
    WriteHeadNodeRequirements(pipeline);
    return 0;
}

RwUInt32 _rxChaseDependencies(RxPipeline *pipeline) {
    RwScopeTrace *scopes = NULL;
    RwUInt32 result;

    result = _PropagateDependenciesAndKillDeadPaths(pipeline);
    if (result == 0) {
        result = _ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields(pipeline);
        if (result == 0) {
            result = _TraceClusterScopes(pipeline, &scopes);
            if (result == 0) {
                result = _AssignClusterSlots(pipeline, &scopes);
                if (result == 0) {
                    result = _ForAllNodesWriteClusterAllocations(pipeline, scopes);
                }
            }
        }
    }
    return result;
}
