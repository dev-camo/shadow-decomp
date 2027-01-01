/* GiMissionTarget (class name from RTTI): the mission target marker, with its implementation class
 * GiMissionTargetImpl (name from the RTTI name of its draw callback's binder). File name inferred
 * from the class. Function, member, static and local names are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/GameInfo/GiMissionTarget.h"
/* ToRwV3d.h comes first: its zero templates start the original .rodata, before the axes of
 * FrameRotationAxes.h (USA (GUPE8P) 0x804FDD78 and 0x804FDD94).
 * Matching workaround: FrameRotationAxes.h is included only for its axes; nothing here calls its
 * functions. Revisit when the header from which the original has them is found. */
#include "Game/Camera/CameraUtility.h"
#include "Game/Math/ToRwV3d.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/System/Render.h"
#include "Game/System/Task.h"
#include "Game/System/RsFramework.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/System/MaterialParam.h"
#include "Game/System/ClumpUtility.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraScreenManager;
using SonicteamUSA::System::Camera::Transform3DTo2D;

/* The shared models of the dark and the hero mission, which every target copies; LoadModel loads
 * them and UnloadModels releases them. */
static RpClump *s_models[2] = {0, 0};

/* The marker itself: a copy of its mission's shared model, drawn facing the camera through a draw
 * layer. */
class GiMissionTargetImpl {
  public:
    GiMissionTargetImpl(Mission::Type::Id missionType, GiMissionTarget::Orientation orientation);
    ~GiMissionTargetImpl();

    /* The draw layer's callback. Does nothing unless g_gameState.displayFlags.isShown[0] is set,
     * the target is visible, its mission is selected (MissionManager::m_selected) and it has a
     * model. It moves the model to the position and, when the projected depth is between the near
     * and far distances, turns it to face the camera (with its up axis downwards for
     * ORIENTATION_UPSIDE_DOWN), scales it up beyond 200 units of depth so that it keeps its size on
     * the screen and renders it. */
    void OnDraw(RednerDrawArgs &args);

    /* Out-of-line copy at USA (GUPE8P) 0x802B44EC (name inferred, matching GiHPGaugeEnemyImpl):
     * MWCC leaves this inline member out of line because its body calls inline Vector3::operator=.
     */
    void SetPosition(const Vector3 &position) {
        m_position = position;
    }

    /* 0x00 */ RpClump *m_model;
    /* 0x04 */ RwFrame *m_frame;
    /* 0x08 */ boost::shared_ptr<Render> m_layer;
    /* 0x10 */ GiMissionTarget::Orientation m_orientation;
    /* 0x14 */ bool m_visible;
    /* 0x18 */ Mission::Type::Id m_missionType;
    /* 0x1C */ float m_nearDistance; /* the target is not drawn below this depth */
    /* 0x20 */ float m_farDistance;  /* nor above this one */
    /* 0x24 */ Vector3 m_position;
    /* 0x30 */ MaterialParam *m_materialParam;
};
CHECK_SIZEOF_GC(GiMissionTargetImpl, 0x34);
CHECK_SIZEOF_PS2(GiMissionTargetImpl, 0x40);

GiMissionTargetImpl::GiMissionTargetImpl(Mission::Type::Id missionType,
                                         GiMissionTarget::Orientation orientation) {
    m_orientation = orientation;
    m_missionType = missionType;
    m_visible = false;
    m_nearDistance = 40.0f;
    m_farDistance = 200.0f;
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite3D));
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&GiMissionTargetImpl::OnDraw, this, _1));
    m_model = 0;
    m_frame = 0;
    m_materialParam = 0;

    /* Only the dark and the hero mission have a model, and GiMissionTarget::Create creates targets
     * only for them. */
    //! @bug For any other mission the original tests source without setting it (USA (GUPE8P)
    //! 0x802B4DF8 compares r31, the caller's value, with zero). Portable builds set it to null.
    RpClump *source;
#ifndef SHADOW_MATCHING
    source = 0;
#endif
    switch (missionType) {
    case Mission::Type::Hero:
        source = s_models[1];
        break;
    case Mission::Type::Dark:
        source = s_models[0];
        break;
    }

    if (source) {
        m_model = RpClumpClone(source);
        if (m_model) {
            m_frame = static_cast<RwFrame *>(m_model->object.parent);
            objRpClumpForAllGeometrysToIgnoreLights(m_model);
            m_materialParam = new MaterialParam;
            if (m_materialParam) {
                m_materialParam->SetAlpha(0.8f);
                m_materialParam->ResetFactors();
                SetClumpMaterialParam(m_model, m_materialParam);
            }
        }
    }
}

GiMissionTargetImpl::~GiMissionTargetImpl() {
    if (m_model) {
        RpWorld *world = RpClumpGetWorld(m_model);
        if (world) {
            RpWorldRemoveClump(world, m_model);
        }
        RpClumpDestroy(m_model);
        m_frame = 0;
        m_model = 0;
        if (m_materialParam) {
            delete m_materialParam;
        }
    }
}

void GiMissionTargetImpl::OnDraw(RednerDrawArgs &args) {
    if (g_gameState.displayFlags.isShown[0] && m_visible &&
        m_missionType == MissionManager::Instance()->m_selected && m_model && m_frame) {
        RwMatrix *matrix = &m_frame->modelling;
        matrix->pos.x = m_position.x;
        matrix->pos.y = m_position.y;
        matrix->pos.z = m_position.z;

        CameraScreenManager *screenManager = CameraScreenManager::Instance();
        Vector3 projected(Transform3DTo2D(m_position, screenManager->GetCurrentUserID()));
        if (projected.z < m_nearDistance) {
            return;
        }
        if (projected.z > m_farDistance) {
            return;
        }

        Vector3 cameraPosition(
            CameraManager::Instance()->GetEye(screenManager->GetCurrentUserID()));
        RwV3d camera = ToRwV3d(cameraPosition);
        matrix->at.x = camera.x - matrix->pos.x;
        matrix->at.y = camera.y - matrix->pos.y;
        matrix->at.z = camera.z - matrix->pos.z;
        RwV3dNormalize(&matrix->at, &matrix->at);

        RwV3d up = {0.0f, m_orientation == GiMissionTarget::ORIENTATION_UPRIGHT ? 1.0f : -1.0f,
                    0.0f};
        matrix->right.x = up.y * matrix->at.z - up.z * matrix->at.y;
        matrix->right.y = up.z * matrix->at.x - up.x * matrix->at.z;
        matrix->right.z = up.x * matrix->at.y - up.y * matrix->at.x;
        RwV3dNormalize(&matrix->right, &matrix->right);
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
        RwMatrixScale(matrix, &scale, rwCOMBINEPRECONCAT);
        RwFrameUpdateObjects(m_frame);
        RpClumpRender(m_model);
    }
}

GiMissionTarget::GiMissionTarget(Mission::Type::Id missionType, Orientation orientation)
    : m_impl(new GiMissionTargetImpl(missionType, orientation)) {}

GiMissionTarget::~GiMissionTarget() {}

bool GiMissionTarget::IsVisible() const {
    return GetImpl()->m_visible;
}

bool GiMissionTarget::SetVisible(bool visible) {
    GiMissionTargetImpl *impl = GetImpl();
    bool previous = impl->m_visible;
    impl->m_visible = visible;
    return previous;
}

void GiMissionTarget::SetPosition(const Vector3 &position) {
    m_impl->SetPosition(position);
}

void GiMissionTarget::SetFarDistance(float farDistance) {
    GetImpl()->m_farDistance = farDistance;
}

GiMissionTargetImpl *GiMissionTarget::GetImpl() const {
    return m_impl.get();
}

boost::shared_ptr<GiMissionTarget> GiMissionTarget::Create(Mission::Type::Id missionType,
                                                           Orientation orientation) {
    if (missionType == Mission::Type::Hero || missionType == Mission::Type::Dark) {
        boost::shared_ptr<GiMissionTarget> target(new GiMissionTarget(missionType, orientation));

        return target;
    }

    return boost::shared_ptr<GiMissionTarget>();
}

/* The files of the shared models, in the order of s_models. */
static const char *s_modelFiles[2] = {"common/mtargetr.dff", "common/mtargetb.dff"};

void GiMissionTarget::LoadModel(Mission::Type::Id missionType) {
    int index;
    if (missionType == Mission::Type::Dark) {
        index = 0;
    } else if (missionType == Mission::Type::Hero) {
        index = 1;
    } else {
        return;
    }

    char *path = RsPathnameCreate(s_modelFiles[index]);
    RwStream *stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, path);
    RsPathnameDestroy(path);

    if (stream) {
        if (RwStreamFindChunk(stream, rwID_CLUMP, 0, 0)) {
            s_models[index] = RpClumpStreamRead(stream);
        }
        RwStreamClose(stream, 0);
    }
}

void GiMissionTarget::UnloadModels() {
    for (int i = 0; i < 2; ++i) {
        if (s_models[i]) {
            RpWorld *world = RpClumpGetWorld(s_models[i]);
            if (world) {
                RpWorldRemoveClump(world, s_models[i]);
            }
            RpClumpDestroy(s_models[i]);
            s_models[i] = 0;
        }
    }
}
