#ifndef GAME_FN_80015A7C_H
#define GAME_FN_80015A7C_H

#include "Game/fn_8040_vector_types.h"
#include "rw/rpworld.h"
#include "layout_check.h"

struct _stMtnPlayWork;
struct Unk80015A7CNode;

/* Original name unknown; the clump and motion control are borrowed and must outlive the object,
 * along with all cached RwFrame, parent RwMatrix, and MotionTransform storage referenced by the
 * binding list. Both constructor arguments must be non-null and clump->object.parent must be a
 * valid RwFrame (on null arguments the original constructor runs delete this, which calls
 * ~Unk80015A7C() and dereferences field_0x0->object.parent). Construction requires successful
 * Unk80015A7CNode allocations (a failed append leaves field_0x8 non-null and field_0xC null, so a
 * subsequent append dereferences the null tail), and every atomic attached to clump must have a
 * valid parent RwFrame for bounding-sphere updates. */
class Unk80015A7C {
  public:
    Unk80015A7C(RpClump *clump, _stMtnPlayWork *control);
    ~Unk80015A7C();
    /* Updates bound frame matrices and atomic world bounding spheres, optionally post-multiplying
     * each frame LTM by *transform (when non-null) or translating by *offset (when non-null). */
    void fn_80015954(const Matrix34 *transform);
    void fn_80015980(const Vector3 *offset);
    void fn_800159AC();
    /* Append nodes to the binding list: one for each frame in the hierarchy at frame that the
     * motion control has a transform for, and one for frame itself when it has none yet, with
     * field_0x10 as its parent matrix. The frame callbacks of the constructor call them. Their
     * names are inferred. The PS2 release (SLUS-21261) has both as functions (0x3F5F70 and
     * 0x3F5E90), and so has the North American Xbox release (0x493B0 and 0x49480); on the GameCube
     * they are expanded into the callbacks (USA (GUPE8P) 0x80015588 and 0x80015488). */
    void AddHierarchyNodes(RwFrame *frame);
    void AddFrameNode(RwFrame *frame);
    /* Returns the clump (inline; an out-of-line copy is at USA (GUPE8P) 0x8027E4D8, name
     * inferred). */
    RpClump *fn_8027E4D8() {
        return field_0x0;
    }

    /* 0x00 */ RpClump *field_0x0;
    /* 0x04 */ _stMtnPlayWork *field_0x4;
    /* 0x08 */ Unk80015A7CNode *field_0x8;
    /* 0x0C */ Unk80015A7CNode *field_0xC;
    /* 0x10 */ RwMatrix *field_0x10;
    /* 0x14 */ const Vector3 *field_0x14;
    /* 0x18 */ const Matrix34 *field_0x18;

  private:
    void fn_800158C4();
    /* Updates the world matrix of the frame that field_0xC, the current node, is bound to
     * (behaviour from its body). */
    void fn_80015740();
};
CHECK_SIZEOF(Unk80015A7C, 0x1C);

/* Toggles the bounding-sphere radius scale factor used by Unk80015A7C updates (100.0f when true,
 * 1.4f when false) and returns the previous value. */
extern "C" bool fn_80015344(bool flag);

#endif
