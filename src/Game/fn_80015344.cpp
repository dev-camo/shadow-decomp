/* Clump frame-hierarchy motion binding and world bounding-sphere updates (behaviour inferred). */
#include "Game/fn_80015A7C.h"

#include "Game/fn_80015B60.h"
#include "Game/fn_804157E8_motion_control.h"
#include "rw/rphanim.h"
#include "rw/rpskin.h"
#include "rw/rwcore.h"

extern "C" {
static RpAtomic *fn_80015354(RpAtomic *atomic, void *data);
static RwFrame *fn_80015470(RwFrame *frame, void *data);
static RwFrame *fn_80015570(RwFrame *frame, void *data);
static RpAtomic *fn_80015698(RpAtomic *atomic, void *data);
static RwFrame *fn_800156E4(RwFrame *frame, void *data);
static void fn_80015740(Unk80015A7C *self);
}

struct Unk80015A7CNode {
    /* 0x00 */ RwFrame *frame;
    /* 0x04 */ MotionTransform *transform;
    /* 0x08 */ RwMatrix *parentMatrix;
    /* 0x0C */ RwInt32 nodeId;
    /* 0x10 */ Unk80015A7CNode *next;
};
CHECK_SIZEOF(Unk80015A7CNode, 0x14);

static bool s_unk_805EE000;

static inline RpHAnimHierarchy *GetClumpHierarchy(RpClump *clump) {
    RpHAnimHierarchy *hierarchy = 0;
    RwFrameForAllChildren(static_cast<RwFrame *>(clump->object.parent), fn_800156E4, &hierarchy);
    return hierarchy;
}

Unk80015A7C::Unk80015A7C(RpClump *clump, _stMtnPlayWork *control) {
    field_0x0 = clump;
    field_0x4 = control;
    field_0x8 = 0;
    field_0xC = 0;
    if (field_0x0 == 0 || field_0x4 == 0) {
        delete this;
        return;
    }
    RpHAnimHierarchy *hierarchy = GetClumpHierarchy(field_0x0);
    if (hierarchy != 0) {
        RpClumpForAllAtomics(field_0x0, fn_80015698, hierarchy);
        hierarchy->flags |= rpHANIMHIERARCHYNOMATRICES;
        RpHAnimHierarchyAttach(hierarchy);
    }
    RwFrame *root = RwFrameGetRoot(static_cast<RwFrame *>(field_0x0->object.parent));
    fn_80015570(root, this);
    field_0x10 = 0;
    fn_80015470(root, this);
}

Unk80015A7C::~Unk80015A7C() {
    while (field_0x8 != 0) {
        field_0xC = field_0x8->next;
        delete field_0x8;
        field_0x8 = field_0xC;
    }
    RpHAnimHierarchy *hierarchy = GetClumpHierarchy(field_0x0);
    if (hierarchy != 0) {
        hierarchy->flags &= ~rpHANIMHIERARCHYNOMATRICES;
    }
}

void Unk80015A7C::fn_800159AC() {
    field_0x14 = 0;
    field_0x18 = 0;
    fn_800158C4();
}

void Unk80015A7C::fn_80015980(const Vector3 *offset) {
    field_0x14 = offset;
    field_0x18 = 0;
    fn_800158C4();
}

void Unk80015A7C::fn_80015954(const Matrix34 *transform) {
    field_0x14 = 0;
    field_0x18 = transform;
    fn_800158C4();
}

void Unk80015A7C::fn_800158C4() {
    if (field_0x8 != 0) {
        field_0xC = field_0x8;
        while (field_0xC != 0) {
            fn_80015740(this);
            field_0xC = field_0xC->next;
        }
    }
    RpHAnimHierarchy *hierarchy = GetClumpHierarchy(field_0x0);
    RpClumpForAllAtomics(field_0x0, fn_80015354, hierarchy);
}

static inline RwMatrix ToRwMatrix(const Matrix34 &src) {
    RwMatrix m;
    m.right.x = src.values[0][0];
    m.right.y = src.values[1][0];
    m.right.z = src.values[2][0];
    m.up.x = src.values[0][1];
    m.up.y = src.values[1][1];
    m.up.z = src.values[2][1];
    m.at.x = src.values[0][2];
    m.at.y = src.values[1][2];
    m.at.z = src.values[2][2];
    m.pos.x = src.values[0][3];
    m.pos.y = src.values[1][3];
    m.pos.z = src.values[2][3];
    m.pad3 = 0;
    m.pad2 = 0;
    m.pad1 = 0;
    m.flags = 0;
    return m;
}

static void fn_80015740(Unk80015A7C *self) {
    RwMatrix *ltm = RwFrameGetLTM(self->field_0xC->frame);
    if (self->field_0xC->transform != 0) {
        fn_80016390(ltm, &self->field_0xC->transform->matrix);
    } else if (self->field_0xC->parentMatrix != 0) {
        RwMatrixMultiply(ltm, &self->field_0xC->frame->modelling, self->field_0xC->parentMatrix);
    }
    if (self->field_0x18 != 0) {
        RwMatrix rhs = ToRwMatrix(*self->field_0x18);
        RwMatrix lhs = *ltm;
        RwMatrixMultiply(ltm, &lhs, &rhs);
    }
    if (self->field_0x14 != 0) {
        ltm->pos.x += self->field_0x14->x;
        ltm->pos.y += self->field_0x14->y;
        ltm->pos.z += self->field_0x14->z;
    }
}

static RwFrame *fn_800156E4(RwFrame *frame, void *data) {
    RpHAnimHierarchy *hierarchy = RpHAnimFrameGetHierarchy(frame);
    if (hierarchy == 0) {
        RwFrameForAllChildren(frame, fn_800156E4, data);
        return frame;
    }
    *static_cast<RpHAnimHierarchy **>(data) = hierarchy;
    return 0;
}

static RpAtomic *fn_80015698(RpAtomic *atomic, void *data) {
    if (RpSkinGeometryGetSkin(atomic->geometry) != 0) {
        RpSkinAtomicSetHAnimHierarchy(atomic, static_cast<RpHAnimHierarchy *>(data));
    }
    return atomic;
}

/* Matching workaround: file-local static inline helper for the hierarchy-node loop in fn_80015570
 * so MWCC keeps the loop index in a temporary register and initializes the strength-reduced node
 * offset via mr r27, r30 instead of li r27, 0. Revisit if an inline method on Unk80015A7C or a
 * shared hierarchy helper is recovered. */
static inline void BindHierarchyNodes(Unk80015A7C *self, RpHAnimHierarchy *hierarchy) {
    for (int i = 0; i < hierarchy->numNodes; i++) {
        if (hierarchy->pNodeInfo[i].pFrame != 0) {
            MotionTransform *transform =
                fn_80415E70(self->field_0x4, hierarchy->pNodeInfo[i].nodeID);
            if (transform != 0) {
                if (self->field_0x8 == 0) {
                    self->field_0x8 = self->field_0xC = new Unk80015A7CNode;
                } else {
                    self->field_0xC->next = new Unk80015A7CNode;
                    self->field_0xC = self->field_0xC->next;
                }
                if (self->field_0xC != 0) {
                    self->field_0xC->frame = hierarchy->pNodeInfo[i].pFrame;
                    self->field_0xC->nodeId = hierarchy->pNodeInfo[i].nodeID;
                    self->field_0xC->transform = transform;
                    self->field_0xC->parentMatrix = 0;
                    self->field_0xC->next = 0;
                }
            }
        }
    }
}

static RwFrame *fn_80015570(RwFrame *frame, void *data) {
    if (static_cast<Unk80015A7C *>(data)->field_0x4 != 0) {
        RpHAnimHierarchy *hierarchy = RpHAnimFrameGetHierarchy(frame);
        if (hierarchy != 0) {
            BindHierarchyNodes(static_cast<Unk80015A7C *>(data), hierarchy);
        }
    }
    RwFrameForAllChildren(frame, fn_80015570, data);
    return frame;
}

static RwFrame *fn_80015470(RwFrame *frame, void *data) {
    if (static_cast<Unk80015A7C *>(data)->field_0x4 != 0) {
        Unk80015A7CNode *node;
        Unk80015A7CNode *head = static_cast<Unk80015A7C *>(data)->field_0x8;
        if (head != 0) {
            node = head;
            while (node != 0) {
                if (frame == node->frame) {
                    goto recurse;
                }
                node = node->next;
            }
        }
        if (head == 0) {
            static_cast<Unk80015A7C *>(data)->field_0x8 =
                static_cast<Unk80015A7C *>(data)->field_0xC = new Unk80015A7CNode;
        } else {
            static_cast<Unk80015A7C *>(data)->field_0xC->next = new Unk80015A7CNode;
            static_cast<Unk80015A7C *>(data)->field_0xC =
                static_cast<Unk80015A7C *>(data)->field_0xC->next;
        }
        if (static_cast<Unk80015A7C *>(data)->field_0xC != 0) {
            static_cast<Unk80015A7C *>(data)->field_0xC->frame = frame;
            static_cast<Unk80015A7C *>(data)->field_0xC->nodeId = -1;
            static_cast<Unk80015A7C *>(data)->field_0xC->transform = 0;
            static_cast<Unk80015A7C *>(data)->field_0xC->parentMatrix =
                static_cast<Unk80015A7C *>(data)->field_0x10;
            static_cast<Unk80015A7C *>(data)->field_0xC->next = 0;
        }
    }
recurse:
    RwMatrix *prevParent = static_cast<Unk80015A7C *>(data)->field_0x10;
    static_cast<Unk80015A7C *>(data)->field_0x10 = &frame->ltm;
    RwFrameForAllChildren(frame, fn_80015470, data);
    static_cast<Unk80015A7C *>(data)->field_0x10 = prevParent;
    return frame;
}

#define MAX_SCALE_SQ(a, b) ((a) >= (b) ? (a) : (b))

static RpAtomic *fn_80015354(RpAtomic *atomic, void *data) {
    (void)data;
    RwMatrix *ltm = RwFrameGetLTM(static_cast<RwFrame *>(atomic->object.parent));
    RwV3dTransformPoint(&atomic->worldBoundingSphere.center, &atomic->boundingSphere.center, ltm);

    RwReal rightLenSq =
        ltm->right.z * ltm->right.z + (ltm->right.x * ltm->right.x + ltm->right.y * ltm->right.y);
    RwReal upLenSq = ltm->up.z * ltm->up.z + (ltm->up.x * ltm->up.x + ltm->up.y * ltm->up.y);
    RwReal atLenSq = ltm->at.z * ltm->at.z + (ltm->at.x * ltm->at.x + ltm->at.y * ltm->at.y);
    RwReal maxLenSq = MAX_SCALE_SQ(rightLenSq, MAX_SCALE_SQ(upLenSq, atLenSq));

    RwReal scale = _rwSqrt(maxLenSq);
    if (s_unk_805EE000) {
        scale *= 100.0f;
    } else {
        scale *= 1.4f;
    }
    atomic->worldBoundingSphere.radius = atomic->boundingSphere.radius * scale;
    return atomic;
}

extern "C" bool fn_80015344(bool flag) {
    bool prev = s_unk_805EE000;
    s_unk_805EE000 = flag;
    return prev;
}
