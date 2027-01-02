/* Weapon::LockonMark and Weapon::LockonMarkImpl (class names from RTTI and the draw callback
 * binder RTTI). USA (GUPE8P) 0x80061D04..0x8006310C; Japan (GUPJ8P) +0xEC; PAL (GUPP8P) +0x128.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). Method, member and local names are inferred unless noted. */
#include "Game/Weapon/WeaponLockonMark.h"
#include "Game/Camera/CameraUtility.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/Target.h"
#include "Game/System/Render.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Camera/CameraScreen.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Weapon/WeaponFile.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
#include <cstdint>

using SonicteamUSA::System::Camera::CameraScreenManager;
using SonicteamUSA::System::Camera::GetScreenRectangle;
using SonicteamUSA::System::Camera::Transform3DTo2D;

namespace Weapon {

/* Implementation of Weapon::LockonMark (name from the RTTI of the draw callback's binder). The
 * constructor leaves m_position and m_scale unset; the first UpdateFadeIn sets them. OnDraw uses
 * both textures without a test, so WeaponFile::WEAPONRESOURCE_TXD must be loaded. */
class LockonMarkImpl {
  public:
    /* The values of m_state. */
    enum State {
        STATE_FADE_IN,
        STATE_HOLD,
        STATE_FADE_OUT /* the target is gone */
    };

    LockonMarkImpl(const boost::weak_ptr<Target> &target);
    ~LockonMarkImpl();

    bool Update(float dt);
    void AnnounceStart();
    void AnnounceEnd();
    bool UpdateFadeIn(float dt);
    /* dt is not read; the North American Xbox release passes it all the same (0x269900). */
    bool UpdateHold(float dt);
    bool UpdateFadeOut(float dt);
    void BuildQuad(RwIm2DVertex *vertices, const Vector3 &pos, float halfSize, float alpha);
    void OnDraw(RednerDrawArgs &args);
    Vector3 GetTargetPosition(const boost::weak_ptr<Target> &target);

    /* 0x00 */ boost::weak_ptr<Target> m_target;
    /* 0x08 */ Vector3 m_referencePos;
    /* 0x14 */ Vector3 m_position;
    /* 0x20 */ float m_alpha;
    /* 0x24 */ float m_scale;
    /* 0x28 */ RwTexture *m_texture0;
    /* 0x2C */ RwTexture *m_texture1;
    /* 0x30 */ State m_state;
    /* 0x34 */ boost::shared_ptr<Render> m_layer;
};
CHECK_SIZEOF_GC(Weapon::LockonMarkImpl, 0x3C);
CHECK_SIZEOF_PS2(Weapon::LockonMarkImpl, 0x50);

LockonMarkImpl::LockonMarkImpl(const boost::weak_ptr<Target> &target)
    : m_target(target), m_texture0(NULL), m_texture1(NULL) {
    m_alpha = 0.0f;
    m_state = STATE_FADE_IN;
    m_referencePos = g_zeroVector;
    RwTexDictionary *dict = static_cast<RwTexDictionary *>(
        ResourceManager::Instance()->GetData(RESOURCE_WEAPON, WeaponFile::WEAPONRESOURCE_TXD));
    if (dict) {
        m_texture0 = RwTexDictionaryFindNamedTexture(dict, "am_tgt0");
        m_texture1 = RwTexDictionaryFindNamedTexture(dict, "am_tgt1");
    }
    AnnounceStart();
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite3D));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&LockonMarkImpl::OnDraw, this, _1));
}

LockonMarkImpl::~LockonMarkImpl() {
    AnnounceEnd();
}

bool LockonMarkImpl::Update(float dt) {
    bool active = true;
    switch (m_state) {
    case STATE_FADE_IN:
        active = UpdateFadeIn(dt);
        break;
    case STATE_HOLD:
        active = UpdateHold(dt);
        break;
    case STATE_FADE_OUT:
        active = UpdateFadeOut(dt);
        break;
    }
    return active;
}

void LockonMarkImpl::AnnounceStart() {
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> info = m_target.lock()->GetInfo().lock();
        if (info) {
            info->ReceiveCommand(new AnnounceAttackCommand(
                boost::weak_ptr<CharInfo>(), AnnounceAttackCommand::KIND_LOCKON_START, 4));
        }
    }
}

void LockonMarkImpl::AnnounceEnd() {
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> info = m_target.lock()->GetInfo().lock();
        if (info) {
            info->ReceiveCommand(new AnnounceAttackCommand(
                boost::weak_ptr<CharInfo>(), AnnounceAttackCommand::KIND_LOCKON_END, 4));
        }
    }
}

bool LockonMarkImpl::UpdateFadeIn(float dt) {
    if (m_target.expired()) {
        return false;
    }
    m_alpha += 10.0f * dt;
    m_scale = 1.0f - 0.25f * m_alpha;
    if (m_alpha >= 1.0f) {
        m_alpha = 1.0f;
        m_scale = 0.75f;
        m_state = STATE_HOLD;
    }
    m_position = GetTargetPosition(m_target);
    return true;
}

bool LockonMarkImpl::UpdateHold(float) {
    if (m_target.expired()) {
        m_state = STATE_FADE_OUT;
        return true;
    }
    m_position = GetTargetPosition(m_target);
    return true;
}

bool LockonMarkImpl::UpdateFadeOut(float dt) {
    m_alpha -= 2.0f * dt;
    if (m_alpha <= 0.0f) {
        m_alpha = 0.0f;
        return false;
    }
    return true;
}

void LockonMarkImpl::BuildQuad(RwIm2DVertex *vertices, const Vector3 &pos, float halfSize,
                               float alpha) {
    vertices[0].x = pos.x - halfSize;
    vertices[0].y = pos.y - halfSize;
    vertices[1].x = pos.x - halfSize;
    vertices[1].y = pos.y + halfSize;
    vertices[2].x = pos.x + halfSize;
    vertices[2].y = pos.y - halfSize;
    vertices[3].x = pos.x + halfSize;
    vertices[3].y = pos.y + halfSize;
    vertices[0].z = pos.z;
    vertices[1].z = pos.z;
    vertices[2].z = pos.z;
    vertices[3].z = pos.z;
    RwIm2DVertexSetRealRGBA(&vertices[0], 255.0f, 255.0f, 255.0f, 255.0f * alpha);
    RwIm2DVertexSetRealRGBA(&vertices[1], 255.0f, 255.0f, 255.0f, 255.0f * alpha);
    RwIm2DVertexSetRealRGBA(&vertices[2], 255.0f, 255.0f, 255.0f, 255.0f * alpha);
    RwIm2DVertexSetRealRGBA(&vertices[3], 255.0f, 255.0f, 255.0f, 255.0f * alpha);
    RwIm2DVertexSetRecipCameraZ(&vertices[0], 1.0f);
    RwIm2DVertexSetRecipCameraZ(&vertices[1], 1.0f);
    RwIm2DVertexSetRecipCameraZ(&vertices[2], 1.0f);
    RwIm2DVertexSetRecipCameraZ(&vertices[3], 1.0f);
    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;
    vertices[1].u = 0.0f;
    vertices[1].v = 1.0f;
    vertices[2].u = 1.0f;
    vertices[2].v = 0.0f;
    vertices[3].u = 1.0f;
    vertices[3].v = 1.0f;
}

void LockonMarkImpl::OnDraw(RednerDrawArgs &) {
    RwIm2DVertex vertices[4];
    float nearZ = RwIm2DGetNearScreenZ();
    int userId = CameraScreenManager::Instance()->GetCurrentUserID();
    Vector3 projected = Transform3DTo2D(m_position, userId);
    Vector3 screenPos(projected.x, projected.y, nearZ);
    Rect<int> *rect = GetScreenRectangle(CameraScreenManager::Instance()->GetCurrentScreenType());
    screenPos.x -= static_cast<float>(rect->GetX());
    screenPos.y -= static_cast<float>(rect->GetY());
    float halfSize = 32.0f;
    float minBound = -halfSize;
    float maxY = halfSize + static_cast<float>(rect->GetBottom() - rect->GetY());
    float maxX = halfSize + static_cast<float>(rect->GetRight() - rect->GetX());
    if (projected.z < 0.0f || screenPos.x > maxX || screenPos.x < minBound || screenPos.y > maxY ||
        screenPos.y < minBound) {
        return;
    }

    RwBool zTest;
    RwBool zWrite;
    RwBool fog;
    RwInt32 srcBlend;
    RwInt32 dstBlend;
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                     reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(TRUE)));
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                     reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_texture0->raster);
    BuildQuad(vertices, screenPos, halfSize, m_alpha);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_texture1->raster);
    BuildQuad(vertices, screenPos, halfSize * m_scale, m_alpha);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(zTest)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(zWrite)));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(fog)));
    RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(std::uintptr_t(srcBlend)));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(std::uintptr_t(dstBlend)));
}

Vector3 LockonMarkImpl::GetTargetPosition(const boost::weak_ptr<Target> &target) {
    if (target.expired()) {
        return Vector3(0.0f, 0.0f, 0.0f);
    }
    boost::shared_ptr<Target> locked = target.lock();
    return locked->GetClosestPoint(&m_referencePos);
}

LockonMark::LockonMark(LockonMark **ownerSlot, const boost::weak_ptr<Target> &target)
    : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::PostManager)),
      m_impl(new LockonMarkImpl(target)), m_ownerSlot(ownerSlot) {
    m_name = "LockonMark";
    SetUpdateWhilePaused();
    if (m_ownerSlot) {
        *m_ownerSlot = this;
    }
}

LockonMark::~LockonMark() {
    if (m_ownerSlot) {
        *m_ownerSlot = NULL;
    }
}

void LockonMark::Update(float dt) {
    if (!m_impl->Update(dt)) {
        Finish();
    }
}

void LockonMark::SetReferencePosition(const Vector3 &referencePos) {
    m_impl->m_referencePos = referencePos;
}

void LockonMark::DetachOwner() {
    m_ownerSlot = NULL;
}

} // namespace Weapon
