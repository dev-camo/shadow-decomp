#ifndef GAME_FN_801A35AC_H
#define GAME_FN_801A35AC_H

#include "Game/fn_8040_vector_types.h"
#include "Game/MotionBinding.h"
#include "Game/MaterialParam.h"
#include "Game/ClumpUtility.h"
#include "Game/WorldIndex.h"
#include "boost/scoped_array.hpp"
#include "rw/rwcore.h"
#include "layout_check.h"

struct RpClump;
struct _stMtnPlayWork;

/* Original type name unknown; the array constructor uses a 0x44 stride.
 * Matching workaround: the ten members defined in the class are inferred inline members (names
 * inferred), of which no copies are known: the PS2 release (SLUS-21261) and the North American Xbox
 * release have them expanded. Unk801A35AC takes the item that it uses each of them on from a call
 * of the array's operator[] (the copy at USA (GUPE8P) 0x801A366C, thirteen calls from 0x801A364C to
 * 0x801A3DE4), while it expands that operator for the member functions that have an address of
 * their own. The compiler leaves such a call in place only in the object expression or an argument
 * of an inline function's call that is a whole statement or a returned value. Revisit when a
 * release with copies turns up. */
class Unk801A35ACItem {
  public:
    Unk801A35ACItem();
    ~Unk801A35ACItem();

    RpClump *GetClump() const {
        return m_clump;
    }

    RwFrame *GetFrame() const {
        return m_frame;
    }

    MaterialParam *GetParameters() {
        return &m_materialParam;
    }

    /* Makes the item's frame a child of parent (either may be null). */
    void AttachTo(RwFrame *parent) {
        if (parent != 0 && m_frame != 0) {
            RwFrameAddChildNoUpdate(parent, m_frame);
        }
    }

    /* Takes the item's frame from its parent, if it has one. */
    void Detach() {
        if (m_frame != 0 && m_frame->object.parent != 0) {
            RwFrameRemoveChild(m_frame);
        }
    }

    /* Set (Show) or clear (Hide) the render flag of the clump's atomics. */
    void Show() {
        if (m_clump != 0) {
            objRpClumpForAllAtomicsToRender(m_clump);
        }
    }

    void Hide() {
        if (m_clump != 0) {
            objRpClumpForAllAtomicsToHide(m_clump);
        }
    }

    /* Updates the frames, through m_motionBinding when it is set. */
    void UpdateFrames() {
        if (m_frame != 0) {
            if (m_motionBinding != 0) {
                m_motionBinding->Update();
            } else {
                RwFrameUpdateObjects(m_frame);
            }
        }
    }

    /* The same with a transform for MotionBinding::Update; without m_motionBinding the transform is
     * not used. */
    void UpdateFrames(const Matrix34 *transform) {
        if (m_frame != 0) {
            if (m_motionBinding != 0) {
                m_motionBinding->Update(transform);
            } else {
                RwFrameUpdateObjects(m_frame);
            }
        }
    }

    /* Deletes m_motionBinding. fn_801A3F0C calls it although it has just tested that member, so the
     * original tests it twice there (0x801A3F40 and 0x801A3F44). */
    void ReleaseMotion() {
        if (m_motionBinding != 0) {
            delete m_motionBinding;
            m_motionBinding = 0;
        }
    }

    void fn_801A3F0C(_stMtnPlayWork *control);
    void fn_801A3F90(float red, float green, float blue, float alpha);
    void fn_801A3FB0(float value);
    void fn_801A4144();
    void fn_801A4298(int resourceKey, int index);
    void fn_801A3EAC(const MaterialParam &parameters);
    void fn_801A41D8(const Matrix34 &matrix);

    /* 0x00 */ RpClump *m_clump;
    /* 0x04 */ RwFrame *m_frame;
    /* 0x08 */ MotionBinding *m_motionBinding;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ WorldIndex field_0x10;
    /* 0x14 */ WorldIndex field_0x14;
    /* 0x18 */ MaterialParam m_materialParam;
};
CHECK_SIZEOF(Unk801A35ACItem, 0x44);

struct Unk801A35ACEntry {
    /* 0x00 */ short m_index;
    /* 0x02 */ short m_parentFrameId;
};
CHECK_SIZEOF(Unk801A35ACEntry, 0x4);

/* The constructor is kept out of line at USA (GUPE8P) 0x80195CE8, Japan (GUPJ8P) 0x80196060 and
 * PAL (GUPP8P) 0x8019609C: fn_80195BC0 calls it twice with a count of 3 to fill a static table of
 * two descriptors (USA 0x80580DD8) and passes one of them to the model creator (0x80195C94).
 * Matching workaround: the converted source sites build the descriptor inside the call. In
 * EggPawnBase::fn_8017D22C (USA 0x8017D22C) and the constructor at 0x8032F704 it then takes the
 * frame slot below the named locals, where the compiler puts temporaries; a named descriptor
 * gets a slot above them. The model and shield creators take it by const reference (inferred),
 * so portable C++ can bind the temporary. Revisit when the type's original declaration is
 * known. */
struct Unk801A35ACDescriptor {
    Unk801A35ACDescriptor(const Unk801A35ACEntry *entries, int count)
        : m_entries(entries), m_count(count) {}

    /* 0x00 */ const Unk801A35ACEntry *m_entries;
    /* 0x04 */ int m_count;
};
CHECK_SIZEOF(Unk801A35ACDescriptor, 0x8);

/* Original type name unknown; member names are inferred. */
class Unk801A35AC {
  public:
    Unk801A35AC();
    ~Unk801A35AC();
    void fn_801A3814(RwFrame *parent);
    void fn_801A386C(const Matrix34 *transform);
    void fn_801A38E8();
    void fn_801A395C(float red, float green, float blue, float alpha);
    void fn_801A39E0(float value);
    void fn_801A3A44();
    void fn_801A3AA0();
    void fn_801A3AFC();
    void fn_801A3B58();
    void fn_801A3CA4(int resourceKey, short index, _stMtnPlayWork *control);
    void fn_801A3CE4(int resourceKey, const Unk801A35ACDescriptor &descriptor,
                     _stMtnPlayWork *control);
    void fn_801A35AC(const MaterialParam &parameters, int index);
    MaterialParam *fn_801A3634(int index);
    void fn_801A367C(const Vector3 &position, const UnkRotation3 &rotation);
    RwFrame *fn_801A3704(int id);
    RwFrame *fn_801A3750();
    RpClump *fn_801A378C();
    void fn_801A37C8();

    /* 0x00 */ boost::scoped_array<Unk801A35ACItem> m_items;
    /* 0x04 */ int m_count;
};
CHECK_SIZEOF(Unk801A35AC, 0x8);

extern "C" Matrix34 fn_802C8068(RwFrame *frame);

#endif
