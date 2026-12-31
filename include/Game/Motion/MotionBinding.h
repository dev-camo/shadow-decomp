#ifndef GAME_MOTION_MOTIONBINDING_H
#define GAME_MOTION_MOTIONBINDING_H

#include "Game/Math/Geometry.h"
#include "rw/rpworld.h"
#include "layout_check.h"

struct _stMtnPlayWork;

/* Moves the frames of a clump with a motion. The constructor makes a list of the clump's frames,
 * each with the transform that the motion has for it, if any. Update copies these transforms to the
 * world matrices of the frames, makes the other frames follow their parents and calculates the
 * world bounding spheres of the clump's atomics. No release names the class or its members, so all
 * their names are inferred.
 *
 * The clump and the motion are borrowed and must outlive the object, along with the frames and the
 * transforms. Both arguments of the constructor must be non-null and the clump must have a frame:
 * with a null argument the original runs delete this, and the destructor then reads the clump's
 * frame. The allocations of the nodes must succeed: after a failed one the next node is stored
 * through the null m_node. Every atomic of the clump must have a frame. */
class MotionBinding {
  public:
    struct Node;

    MotionBinding(RpClump *clump, _stMtnPlayWork *playWork);
    ~MotionBinding();

    /* Give the frames the pose of the motion. The first multiplies the world matrix of each frame
     * by *transform as well, and the second moves it by *offset; both pointers may be null. */
    void Update(const Matrix34 *transform);
    void Update(const Vector3 *offset);
    void Update();

    /* Append nodes to the list: one for each frame of the hierarchy at frame that the motion has a
     * transform for, and one for frame itself when it has none yet, with m_parentMatrix as its
     * parent matrix. The frame callbacks of the constructor call them. The PS2 release (SLUS-21261)
     * has both as functions (0x3F5F70 and 0x3F5E90), and so has the North American Xbox release
     * (0x493B0 and 0x49480); on the GameCube they are expanded into the callbacks (USA (GUPE8P)
     * 0x80015588 and 0x80015488). */
    void AddHierarchyNodes(RwFrame *frame);
    void AddFrameNode(RwFrame *frame);

    RpClump *GetClump() {
        return m_clump;
    }

    /* 0x00 */ RpClump *m_clump;
    /* 0x04 */ _stMtnPlayWork *m_playWork;
    /* 0x08 */ Node *m_firstNode;
    /* The last node while the constructor makes the list, and the current one in UpdateFrames. */
    /* 0x0C */ Node *m_node;
    /* The world matrix of the parent of the frame that AddFrameNode gets next. */
    /* 0x10 */ RwMatrix *m_parentMatrix;
    /* The argument of the last Update, or null. */
    /* 0x14 */ const Vector3 *m_offset;
    /* 0x18 */ const Matrix34 *m_transform;

  private:
    void UpdateFrames();
    /* Updates the world matrix of m_node's frame. */
    void UpdateNode();
};
CHECK_SIZEOF(MotionBinding, 0x1C);

/* Makes every MotionBinding multiply the radius of the world bounding spheres by 100 instead of 1.4
 * and returns the previous setting (name inferred). TPjsEventActionManager turns this on during
 * five of the events. */
bool SetLargeBoundingSpheres(bool enabled);

#endif
