/* GiMissionTarget (class name from RTTI): the mission target marker, with its implementation class
 * GiMissionTargetImpl (name from the RTTI name of its draw callback's binder). File name inferred
 * from the class. Function, member, static and local names are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first).
 * Not matching, in all three regions (USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P)), only in
 * OnDraw:
 * - the original .rodata has 0x10 zero bytes, which no kept code reads, between the camera
 *   conversion's zero template and the axes of FrameRotationAxes.h (0x804FDD84, USA).
 *   CircusPole, ElecCoreWall and DebugDisp also have zero bytes before the same axes (0x1C
 *   there); what puts them there is unknown, so they are not reproduced. OnDraw's six loads of
 *   the up and scale templates (from 0x802B47E4, USA) therefore read offsets 0x10 lower than the
 *   original's;
 * - r29 and r30 are swapped: the original keeps this in r29 and the frame's matrix
 *   (&m_frame->modelling) in r30.
 * All other functions match, and the rest of the object has the original's contents. */
#include "Game/GiMissionTarget.h"
/* ToRwV3d.h comes first: its zero template starts the original .rodata, before the axes of
 * FrameRotationAxes.h (USA (GUPE8P) 0x804FDD78 and 0x804FDD94). */
#include "Game/ToRwV3d.h"
#include "Game/FrameRotationAxes.h"
#include "Game/Render.h"
#include "Game/Task.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkFilePath_80051810.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_80027D5C.h"
#include "Game/fn_80037A80.h"
#include "Game/fn_80038198.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

/* The shared models of the dark and the hero mission, which every target copies; fn_802B4194 loads
 * them and fn_802B4124 releases them. */
static RpClump *s_models[2] = {0, 0};

/* The marker itself: a copy of its mission's shared model, drawn facing the camera through a draw
 * layer. */
class GiMissionTargetImpl {
  public:
    GiMissionTargetImpl(int mission, int upsideDown);
    ~GiMissionTargetImpl();

    /* The draw layer's callback. Does nothing unless lbl_8057D6A0's byte at 0x148 is set, the
     * target is visible, its mission is the active one (UnkManager_8006D6A8's field_0x20) and it
     * has a model. It moves the model to the position and, when the projected depth is between the
     * near and far distances, turns it to face the camera (with its up axis downwards when
     * m_upsideDown is set), scales it up beyond 200 units of depth so that it keeps its size on the
     * screen and renders it. */
    void OnDraw(RednerDrawArgs &args);

    void SetPosition(const Fn8040Vector3 &position) {
        m_position = position;
    }

    /* 0x00 */ RpClump *m_model;
    /* 0x04 */ RwFrame *m_frame;
    /* 0x08 */ boost::shared_ptr<Render> m_layer;
    /* 0x10 */ int m_upsideDown;
    /* 0x14 */ u8 m_visible;
    /* 0x18 */ int m_mission;
    /* 0x1C */ float m_nearDistance; /* the target is not drawn below this depth */
    /* 0x20 */ float m_farDistance;  /* nor above this one */
    /* 0x24 */ Fn8040Vector3 m_position;
    /* 0x30 */ Unk801A35ACParameters *m_parameters;
};
CHECK_SIZEOF(GiMissionTargetImpl, 0x34);

GiMissionTargetImpl::GiMissionTargetImpl(int mission, int upsideDown) {
    m_upsideDown = upsideDown;
    m_mission = mission;
    m_visible = 0;
    m_nearDistance = 40.0f;
    m_farDistance = 200.0f;
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(12));
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&GiMissionTargetImpl::OnDraw, this, _1));
    m_model = 0;
    m_frame = 0;
    m_parameters = 0;

    /* Only the dark and the hero mission have a model, and fn_802B4254 creates targets only for
     * them. */
    //! @bug For any other mission the original tests source without setting it (USA (GUPE8P)
    //! 0x802B4DF8 compares r31, the caller's value, with zero). Portable builds set it to null.
    RpClump *source;
#ifndef SHADOW_MATCHING
    source = 0;
#endif
    switch (mission) {
    case MISSION_HERO:
        source = s_models[1];
        break;
    case MISSION_DARK:
        source = s_models[0];
        break;
    }

    if (source != 0) {
        m_model = fn_80457090(source);
        if (m_model != 0) {
            m_frame = static_cast<RwFrame *>(m_model->object.parent);
            fn_80038B18(m_model);
            m_parameters = new Unk801A35ACParameters;
            if (m_parameters != 0) {
                m_parameters->SetAlpha(0.8f);
                m_parameters->ResetFactors();
                fn_80038198(m_model, m_parameters);
            }
        }
    }
}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition; with -inline noauto that needs
 * auto_inline here. Revisit if a destructor called from checked_delete turns out to be inlined in
 * the original. */
#pragma auto_inline on
GiMissionTargetImpl::~GiMissionTargetImpl() {
    if (m_model != 0) {
        RpWorld *world = fn_8046256C(m_model);
        if (world != 0) {
            fn_804623EC(world, m_model);
        }
        fn_80457468(m_model);
        m_frame = 0;
        m_model = 0;
        if (m_parameters != 0) {
            delete m_parameters;
        }
    }
}
#pragma auto_inline reset

void GiMissionTargetImpl::OnDraw(RednerDrawArgs &args) {
    if (lbl_8057D6A0.field_0x148.field_0x0[0] && m_visible &&
        m_mission == UnkManager_8006D6A8::Instance()->m_selected && m_model != 0 && m_frame != 0) {
        RwMatrix *matrix = &m_frame->modelling;
        matrix->pos.x = m_position.x;
        matrix->pos.y = m_position.y;
        matrix->pos.z = m_position.z;

        UnkSingleton_8000DCC0::Instance();
        Fn8040Vector3 projected(fn_8000F654(m_position, lbl_805F0170));
        if (projected.z < m_nearDistance) {
            return;
        }
        if (projected.z > m_farDistance) {
            return;
        }

        const int screen = lbl_805F0170;
        Fn8040Vector3 cameraPosition(*fn_80010244(UnkManager_80009548::Instance(), screen));
        RwV3d camera = ToRwV3d(cameraPosition);
        matrix->at.x = camera.x - matrix->pos.x;
        matrix->at.y = camera.y - matrix->pos.y;
        matrix->at.z = camera.z - matrix->pos.z;
        fn_8048222C(&matrix->at, &matrix->at);

        RwV3d up = {0.0f, m_upsideDown == 0 ? 1.0f : -1.0f, 0.0f};
        matrix->right.x = up.y * matrix->at.z - up.z * matrix->at.y;
        matrix->right.y = up.z * matrix->at.x - up.x * matrix->at.z;
        matrix->right.z = up.x * matrix->at.y - up.y * matrix->at.x;
        fn_8048222C(&matrix->right, &matrix->right);
        matrix->up.x = matrix->at.y * matrix->right.z - matrix->at.z * matrix->right.y;
        matrix->up.y = matrix->at.z * matrix->right.x - matrix->at.x * matrix->right.z;
        matrix->up.z = matrix->at.x * matrix->right.y - matrix->at.y * matrix->right.x;

        RwV3d scale = {6.0f, 6.0f, 6.0f};
        if (projected.z > 200.0f) {
            float factor = projected.z / 200.0f;
            scale.x *= factor;
            scale.y *= factor;
            scale.z *= factor;
        }
        fn_8047F398(matrix, &scale, rwCOMBINEPRECONCAT);
        fn_8048722C(m_frame);
        fn_80456BC4(m_model);
    }
}

GiMissionTarget::GiMissionTarget(int mission, int upsideDown)
    : m_impl(new GiMissionTargetImpl(mission, upsideDown)) {}

/* Matching workaround: auto_inline around this destructor, as for the implementation's: the
 * shared_ptr counter's dispose deletes the target through checked_deleter and
 * checked_delete<GiMissionTarget>, which the original keeps out of line. */
#pragma auto_inline on
GiMissionTarget::~GiMissionTarget() {}
#pragma auto_inline reset

extern "C" u8 fn_802B4548(GiMissionTarget *object) {
    return fn_802B4490(object)->m_visible;
}

extern "C" u8 fn_802B4510(GiMissionTarget *object, u8 visible) {
    GiMissionTargetImpl *impl = fn_802B4490(object);
    u8 previous = impl->m_visible;
    impl->m_visible = visible;
    return previous;
}

extern "C" void fn_802B44C8(GiMissionTarget *object, const Fn8040Vector3 *position) {
    object->m_impl->SetPosition(*position);
}

extern "C" void fn_802B4498(GiMissionTarget *object, float farDistance) {
    fn_802B4490(object)->m_farDistance = farDistance;
}

extern "C" GiMissionTargetImpl *fn_802B4490(GiMissionTarget *object) {
    return object->m_impl.get();
}

extern "C" boost::shared_ptr<GiMissionTarget> fn_802B4254(int mission, int upsideDown) {
    if (mission == MISSION_HERO || mission == MISSION_DARK) {
        boost::shared_ptr<GiMissionTarget> target(new GiMissionTarget(mission, upsideDown));

        return target;
    }

    return boost::shared_ptr<GiMissionTarget>();
}

/* The files of the shared models, in the order of s_models. */
static const char *s_modelFiles[2] = {"common/mtargetr.dff", "common/mtargetb.dff"};

extern "C" void fn_802B4194(int mission) {
    int index;
    if (mission == MISSION_DARK) {
        index = 0;
    } else if (mission == MISSION_HERO) {
        index = 1;
    } else {
        return;
    }

    char *path = fn_80051810(s_modelFiles[index]);
    RwStream *stream = fn_80481368(rwSTREAMFILENAME, rwSTREAMREAD, path);
    fn_80051830(path);

    if (stream != 0) {
        if (fn_8047CF50(stream, rwID_CLUMP, 0, 0)) {
            s_models[index] = fn_80457698(stream);
        }
        fn_8048124C(stream, 0);
    }
}

extern "C" void fn_802B4124(void) {
    for (int i = 0; i < 2; ++i) {
        if (s_models[i] != 0) {
            RpWorld *world = fn_8046256C(s_models[i]);
            if (world != 0) {
                fn_804623EC(world, s_models[i]);
            }
            fn_80457468(s_models[i]);
            s_models[i] = 0;
        }
    }
}
