/* MotionBinding (file name inferred from the class). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/MotionBinding.h"

#include "Game/MotionControl.h"
#include "Game/MotionUtility.h"
#include "Game/ToRwMatrix.h"
#include "rw/rphanim.h"
#include "rw/rpskin.h"
#include "rw/rwcore.h"

static RpAtomic *UpdateBoundingSphereCallBack(RpAtomic *atomic, void *hierarchy);
static RwFrame *AddFrameNodeCallBack(RwFrame *frame, void *binding);
static RwFrame *AddHierarchyNodesCallBack(RwFrame *frame, void *binding);
static RpAtomic *SetHierarchyForSkinAtomic(RpAtomic *atomic, void *hierarchy);
static RwFrame *GetChildFrameHierarchy(RwFrame *frame, void *data);

/* A frame of the clump. */
struct MotionBinding::Node {
    /* 0x00 */ RwFrame *frame;
    /* The motion's transform for the frame, or null; the frame then follows its parent. */
    /* 0x04 */ MotionTransform *transform;
    /* The world matrix of the parent frame when there is no transform, or null for the root. */
    /* 0x08 */ RwMatrix *parentMatrix;
    /* The frame's id in the hierarchy, or -1 (never read). */
    /* 0x0C */ RwInt32 nodeId;
    /* 0x10 */ Node *next;
};
CHECK_SIZEOF(MotionBinding::Node, 0x14);

static bool s_largeBoundingSpheres;

/* Returns the animation hierarchy that a frame below the clump's own has, or null. The name is that
 * of a function in an unstripped PS2 binary of Sonic Heroes, which tries the clump's own frame
 * first. Matching workaround: this inline function is inferred, since no release has a copy of it.
 * Written out in its three callers, with or without a local variable for the clump, the
 * constructor's code differs. Revisit if a copy is found. */
static inline RpHAnimHierarchy *GetHierarchy(RpClump *clump) {
    RpHAnimHierarchy *hierarchy = 0;
    RwFrameForAllChildren(static_cast<RwFrame *>(clump->object.parent), GetChildFrameHierarchy,
                          &hierarchy);
    return hierarchy;
}

MotionBinding::MotionBinding(RpClump *clump, _stMtnPlayWork *playWork) {
    m_clump = clump;
    m_playWork = playWork;
    m_firstNode = 0;
    m_node = 0;
    if (m_clump == 0 || m_playWork == 0) {
        delete this;
        return;
    }
    RpHAnimHierarchy *hierarchy = GetHierarchy(m_clump);
    if (hierarchy != 0) {
        RpClumpForAllAtomics(m_clump, SetHierarchyForSkinAtomic, hierarchy);
        hierarchy->flags |= rpHANIMHIERARCHYNOMATRICES;
        RpHAnimHierarchyAttach(hierarchy);
    }
    RwFrame *root = RwFrameGetRoot(static_cast<RwFrame *>(m_clump->object.parent));
    AddHierarchyNodesCallBack(root, this);
    m_parentMatrix = 0;
    AddFrameNodeCallBack(root, this);
}

MotionBinding::~MotionBinding() {
    while (m_firstNode != 0) {
        m_node = m_firstNode->next;
        delete m_firstNode;
        m_firstNode = m_node;
    }
    RpHAnimHierarchy *hierarchy = GetHierarchy(m_clump);
    if (hierarchy != 0) {
        hierarchy->flags &= ~rpHANIMHIERARCHYNOMATRICES;
    }
}

void MotionBinding::Update() {
    m_offset = 0;
    m_transform = 0;
    UpdateFrames();
}

void MotionBinding::Update(const Vector3 *offset) {
    m_offset = offset;
    m_transform = 0;
    UpdateFrames();
}

void MotionBinding::Update(const Matrix34 *transform) {
    m_offset = 0;
    m_transform = transform;
    UpdateFrames();
}

void MotionBinding::UpdateFrames() {
    if (m_firstNode != 0) {
        m_node = m_firstNode;
        while (m_node != 0) {
            UpdateNode();
            m_node = m_node->next;
        }
    }
    RpHAnimHierarchy *hierarchy = GetHierarchy(m_clump);
    RpClumpForAllAtomics(m_clump, UpdateBoundingSphereCallBack, hierarchy);
}

void MotionBinding::UpdateNode() {
    RwMatrix *ltm = RwFrameGetLTM(m_node->frame);
    if (m_node->transform != 0) {
        MotionMatrixToRwMatrix(ltm, &m_node->transform->matrix);
    } else if (m_node->parentMatrix != 0) {
        RwMatrixMultiply(ltm, &m_node->frame->modelling, m_node->parentMatrix);
    }
    if (m_transform != 0) {
        RwMatrix rhs = ToRwMatrix(*m_transform);
        RwMatrix lhs = *ltm;
        RwMatrixMultiply(ltm, &lhs, &rhs);
    }
    if (m_offset != 0) {
        ltm->pos.x += m_offset->x;
        ltm->pos.y += m_offset->y;
        ltm->pos.z += m_offset->z;
    }
}

void MotionBinding::AddHierarchyNodes(RwFrame *frame) {
    if (m_playWork == 0) {
        return;
    }
    RpHAnimHierarchy *hierarchy = RpHAnimFrameGetHierarchy(frame);
    if (hierarchy == 0) {
        return;
    }
    for (int i = 0; i < hierarchy->numNodes; i++) {
        if (hierarchy->pNodeInfo[i].pFrame == 0) {
            continue;
        }
        MotionTransform *transform =
            stMtnGetNodeTransform(m_playWork, hierarchy->pNodeInfo[i].nodeID);
        if (transform == 0) {
            continue;
        }
        if (m_firstNode == 0) {
            m_firstNode = m_node = new Node;
        } else {
            m_node->next = new Node;
            m_node = m_node->next;
        }
        if (m_node != 0) {
            m_node->frame = hierarchy->pNodeInfo[i].pFrame;
            m_node->nodeId = hierarchy->pNodeInfo[i].nodeID;
            m_node->transform = transform;
            m_node->parentMatrix = 0;
            m_node->next = 0;
        }
    }
}

void MotionBinding::AddFrameNode(RwFrame *frame) {
    if (m_playWork == 0) {
        return;
    }
    if (m_firstNode != 0) {
        Node *node = m_firstNode;
        while (node != 0) {
            if (frame == node->frame) {
                return;
            }
            node = node->next;
        }
    }
    if (m_firstNode == 0) {
        m_firstNode = m_node = new Node;
    } else {
        m_node->next = new Node;
        m_node = m_node->next;
    }
    if (m_node != 0) {
        m_node->frame = frame;
        m_node->nodeId = -1;
        m_node->transform = 0;
        m_node->parentMatrix = m_parentMatrix;
        m_node->next = 0;
    }
}

/* The callback of GetHierarchy, which stores the hierarchy in *data. The name is that of the same
 * function in the Sonic Heroes binary. */
static RwFrame *GetChildFrameHierarchy(RwFrame *frame, void *data) {
    RpHAnimHierarchy *hierarchy = RpHAnimFrameGetHierarchy(frame);
    if (hierarchy == 0) {
        RwFrameForAllChildren(frame, GetChildFrameHierarchy, data);
        return frame;
    }
    *static_cast<RpHAnimHierarchy **>(data) = hierarchy;
    return 0;
}

/* The name is that of the same function in the Sonic Heroes binary. */
static RpAtomic *SetHierarchyForSkinAtomic(RpAtomic *atomic, void *hierarchy) {
    if (RpSkinGeometryGetSkin(atomic->geometry) != 0) {
        RpSkinAtomicSetHAnimHierarchy(atomic, static_cast<RpHAnimHierarchy *>(hierarchy));
    }
    return atomic;
}

/* These two call AddHierarchyNodes and AddFrameNode for frame and all frames below it (names
 * inferred). */
static RwFrame *AddHierarchyNodesCallBack(RwFrame *frame, void *binding) {
    static_cast<MotionBinding *>(binding)->AddHierarchyNodes(frame);
    RwFrameForAllChildren(frame, AddHierarchyNodesCallBack, binding);
    return frame;
}

static RwFrame *AddFrameNodeCallBack(RwFrame *frame, void *binding) {
    static_cast<MotionBinding *>(binding)->AddFrameNode(frame);
    RwMatrix *prevParent = static_cast<MotionBinding *>(binding)->m_parentMatrix;
    static_cast<MotionBinding *>(binding)->m_parentMatrix = &frame->ltm;
    RwFrameForAllChildren(frame, AddFrameNodeCallBack, binding);
    static_cast<MotionBinding *>(binding)->m_parentMatrix = prevParent;
    return frame;
}

#define MAX_SCALE_SQ(a, b) ((a) >= (b) ? (a) : (b))

/* Sets the world bounding sphere of the atomic from the world matrix of its frame, with a larger
 * radius. The hierarchy is not used here. The name is that of a function in the Sonic Heroes
 * binary, which gives the atomic a sphere of a fixed size. */
static RpAtomic *UpdateBoundingSphereCallBack(RpAtomic *atomic, void *hierarchy) {
    (void)hierarchy;
    RwMatrix *ltm = RwFrameGetLTM(RpAtomicGetFrame(atomic));
    RwV3dTransformPoint(&atomic->worldBoundingSphere.center, &atomic->boundingSphere.center, ltm);

    RwReal rightLenSq =
        ltm->right.z * ltm->right.z + (ltm->right.x * ltm->right.x + ltm->right.y * ltm->right.y);
    RwReal upLenSq = ltm->up.z * ltm->up.z + (ltm->up.x * ltm->up.x + ltm->up.y * ltm->up.y);
    RwReal atLenSq = ltm->at.z * ltm->at.z + (ltm->at.x * ltm->at.x + ltm->at.y * ltm->at.y);
    RwReal maxLenSq = MAX_SCALE_SQ(rightLenSq, MAX_SCALE_SQ(upLenSq, atLenSq));

    RwReal scale = _rwSqrt(maxLenSq);
    if (s_largeBoundingSpheres) {
        scale *= 100.0f;
    } else {
        scale *= 1.4f;
    }
    atomic->worldBoundingSphere.radius = atomic->boundingSphere.radius * scale;
    return atomic;
}

bool SetLargeBoundingSpheres(bool enabled) {
    bool prev = s_largeBoundingSpheres;
    s_largeBoundingSpheres = enabled;
    return prev;
}
