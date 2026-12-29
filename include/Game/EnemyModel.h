#ifndef GAME_ENEMYMODEL_H
#define GAME_ENEMYMODEL_H

#include "Game/Geometry.h"
#include "Game/MotionBinding.h"
#include "Game/MaterialParam.h"
#include "Game/ClumpUtility.h"
#include "Game/WorldIndex.h"
#include "boost/scoped_array.hpp"
#include "rw/rwcore.h"
#include "layout_check.h"

struct RpClump;
struct _stMtnPlayWork;

/* Each part owns its cloned clump and any motion binding. The array stride is 0x44.
 * The class and member names are inferred.
 *
 * Matching workaround: ten of the inline methods account for thirteen calls to the array's
 * operator[] in EnemyModel (USA (GUPE8P) 0x801A364C to 0x801A3DE4, callee 0x801A366C).
 * The subscript stays a call when the inline call is a whole statement or a returned value.
 * It expands inside a larger expression, as in both uses of FindFrame. The PS2 release
 * (SLUS-21261) also has thirteen calls. Revisit if a build retains these methods. */
class EnemyModelPart {
  public:
    EnemyModelPart();
    ~EnemyModelPart();

    RpClump *GetClump() const {
        return m_clump;
    }

    RwFrame *GetFrame() const {
        return m_frame;
    }

    /* Search the descendants of this part, excluding its own frame. This helper is inferred
     * from the same null check and search in EnemyModel::Create and EnemyModel::FindFrame.
     * Both sites also match with a local frame pointer and the check written out. */
    RwFrame *FindFrame(int id) const {
        return m_frame != 0 ? nRenderWare::SearchFrameFromFrameID(m_frame, id) : 0;
    }

    MaterialParam *GetMaterialParam() {
        return &m_materialParam;
    }

    /* Makes the part's frame a child of parent (either may be null). */
    void AttachTo(RwFrame *parent) {
        if (parent != 0 && m_frame != 0) {
            RwFrameAddChildNoUpdate(parent, m_frame);
        }
    }

    /* Takes the part's frame from its parent, if it has one. */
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

    /* Only MotionBinding uses the transform. */
    void UpdateFrames(const Matrix34 *transform) {
        if (m_frame != 0) {
            if (m_motionBinding != 0) {
                m_motionBinding->Update(transform);
            } else {
                RwFrameUpdateObjects(m_frame);
            }
        }
    }

    /* BindMotion also checks the pointer before calling ReleaseMotion. The two checks
     * account for consecutive branches in USA at 0x801A3F40 and 0x801A3F44. */
    void ReleaseMotion() {
        if (m_motionBinding != 0) {
            delete m_motionBinding;
            m_motionBinding = 0;
        }
    }

    void BindMotion(_stMtnPlayWork *control);

    /* SetColor writes the material alone. With a clump, SetAlpha also records m_alpha and
     * switches WORLD_OL to WORLD_AL below 1. At 1 or above it restores the default index. */
    void SetColor(float red, float green, float blue, float alpha);
    void SetAlpha(float alpha);
    void Release();
    void Create(int resourceKey, int clumpIndex);
    void SetMaterialParam(const MaterialParam &parameters);
    void SetMatrix(const Matrix34 &matrix);

    /* 0x00 */ RpClump *m_clump;
    /* 0x04 */ RwFrame *m_frame;
    /* 0x08 */ MotionBinding *m_motionBinding;
    /* 0x0C */ float m_alpha;
    /* 0x10 */ WorldIndex m_defaultWorldIndex;
    /* 0x14 */ WorldIndex m_worldIndex;
    /* 0x18 */ MaterialParam m_materialParam;
};
CHECK_SIZEOF(EnemyModelPart, 0x44);

/* Resource index and parent frame ID for one part (names inferred). For parts after the
 * first, a nonnegative ID selects a descendant of the first part's frame. A negative ID
 * requests a separate binding to the same motion control, if supplied. */
struct EnemyModelPartDesc {
    /* 0x00 */ short m_clumpIndex;
    /* 0x02 */ short m_parentFrameId;
};
CHECK_SIZEOF(EnemyModelPartDesc, 0x4);

/* GunRobot::CreateRender (USA 0x80195BC0) calls this constructor twice with three parts
 * each to fill the two descriptors at 0x80580DD8. It passes one to EnemyRender::Create at
 * 0x80195C94. The constructor is at USA 0x80195CE8, Japan (GUPJ8P) 0x80196060 and PAL
 * (GUPP8P) 0x8019609C. The type name is inferred.
 *
 * Matching workaround: build a temporary in the call. In EggPawnBase::CreateShield (USA
 * 0x8017D22C) and the EggLastMech::SlotSwitch constructor (0x8032F704), MWCC places the
 * temporary below the named locals. A named descriptor goes above them. The model and
 * shield creators take a const reference (inferred), which can bind to the temporary.
 * Revisit when the original declaration is known. */
struct EnemyModelDesc {
    EnemyModelDesc(const EnemyModelPartDesc *parts, int count) : m_parts(parts), m_count(count) {}

    /* 0x00 */ const EnemyModelPartDesc *m_parts;
    /* 0x04 */ int m_count;
};
CHECK_SIZEOF(EnemyModelDesc, 0x8);

/* EnemyRender, EnemyShield, BkLarva, PierrotBall and ThrowBombImpl each own a model.
 * Part zero supplies the root frame and the clump returned by GetClump. The class and
 * method names are inferred. */
class EnemyModel {
  public:
    EnemyModel();
    ~EnemyModel();
    void AttachTo(RwFrame *parent);
    void UpdateFrames(const Matrix34 *transform);
    void UpdateFrames();
    void SetColor(float red, float green, float blue, float alpha);
    void SetAlpha(float alpha);
    void HideSecondaryParts();
    void Hide();
    void Show();
    void Release();
    void Create(int resourceKey, short clumpIndex, _stMtnPlayWork *control);
    void Create(int resourceKey, const EnemyModelDesc &descriptor, _stMtnPlayWork *control);

    /* Indices start at zero. SetMaterialParam also accepts -1 for all parts. */
    void SetMaterialParam(const MaterialParam &parameters, int index);
    MaterialParam *GetMaterialParam(int index);
    void SetPose(const Vector3 &position, const Angle3 &rotation);
    RwFrame *FindFrame(int id);
    RwFrame *GetFrame();
    RpClump *GetClump();
    void Detach();

    /* 0x00 */ boost::scoped_array<EnemyModelPart> m_parts;
    /* 0x04 */ int m_count;
};
CHECK_SIZEOF(EnemyModel, 0x8);

extern "C" Matrix34 fn_802C8068(RwFrame *frame);

#endif
