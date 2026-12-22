/* Weapon::LockonMark and Weapon::LockonMarkImpl (class names from RTTI and the draw callback
 * binder RTTI). USA (GUPE8P) 0x80061D04..0x8006310C; Japan (GUPJ8P) +0xEC; PAL (GUPP8P) +0x128.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). Method, member and local names are inferred unless noted. */
#include "Game/WeaponLockonMark.h"
#include "Game/CharInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/Target.h"
#include "Game/Render.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
#include <cstdint>

extern "C" {

int fn_80063018(const UnkRect_80272E94 *rect) {
    return rect->pos.x + rect->size.w;
}

int fn_80063008(const UnkRect_80272E94 *rect) {
    return rect->pos.y + rect->size.h;
}

} // extern "C"

namespace Weapon {

/* Implementation of Weapon::LockonMark (name from the draw callback binder RTTI).
 * Contracts (unchecked in the original):
 * - LockonMarkImpl constructor requires UnkResourceManager_800122D4::Instance(),
 *   UnkLayerManager_80046178::Instance(), and the layer returned by
 *   fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(12)) to be non-null; it leaves
 *   m_position and m_scale uninitialized until the first UpdateFadeIn() call.
 * - OnDraw requires m_texture0, m_texture1, UnkSingleton_8000DCC0::Instance(), and fn_80272E94(...)
 *   to be non-null.
 * - AnnounceStart, AnnounceEnd, and GetTargetPosition assume a non-expired Target weak_ptr locks
 *   to a non-null Target. */
class LockonMarkImpl {
  public:
    LockonMarkImpl(const boost::weak_ptr<Target> &target);
    ~LockonMarkImpl();

    bool Update(float dt);
    void AnnounceStart();
    void AnnounceEnd();
    bool UpdateFadeIn(float dt);
    bool UpdateHold();
    bool UpdateFadeOut(float dt);
    void BuildQuad(RwIm2DVertex *vertices, const Fn8040Vector3 &pos, float halfSize, float alpha);
    void OnDraw(RednerDrawArgs &args);
    Fn8040Vector3 GetTargetPosition(const boost::weak_ptr<Target> &target);

    /* 0x00 */ boost::weak_ptr<Target> m_target;
    /* 0x08 */ Fn8040Vector3 m_offset;
    /* 0x14 */ Fn8040Vector3 m_position;
    /* 0x20 */ float m_alpha;
    /* 0x24 */ float m_scale;
    /* 0x28 */ RwTexture *m_texture0;
    /* 0x2C */ RwTexture *m_texture1;
    /* 0x30 */ int m_state;
    /* 0x34 */ boost::shared_ptr<Render> m_layer;
};
CHECK_SIZEOF(Weapon::LockonMarkImpl, 0x3C);

LockonMarkImpl::LockonMarkImpl(const boost::weak_ptr<Target> &target)
    : m_target(target), m_texture0(NULL), m_texture1(NULL) {
    m_alpha = 0.0f;
    m_state = 0;
    m_offset = lbl_805E07A0;
    RwTexDictionary *dict = static_cast<RwTexDictionary *>(
        UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_WEAPON, 0x56));
    if (dict != NULL) {
        m_texture0 = fn_8048CFFC(dict, "am_tgt0");
        m_texture1 = fn_8048CFFC(dict, "am_tgt1");
    }
    AnnounceStart();
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(12));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&LockonMarkImpl::OnDraw, this, _1));
}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition (same as GiHPGaugeEnemy.cpp). Revisit if
 * a destructor called from checked_delete turns out to be inlined in the original. */
#pragma auto_inline on
LockonMarkImpl::~LockonMarkImpl() {
    AnnounceEnd();
}
#pragma auto_inline reset

bool LockonMarkImpl::Update(float dt) {
    bool active = true;
    switch (m_state) {
    case 0:
        active = UpdateFadeIn(dt);
        break;
    case 1:
        active = UpdateHold();
        break;
    case 2:
        active = UpdateFadeOut(dt);
        break;
    }
    return active;
}

void LockonMarkImpl::AnnounceStart() {
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> info = m_target.lock()->m_info.lock();
        if (info.get() != NULL) {
            info->fn_801DC980(new AnnounceAttackCommand(boost::weak_ptr<CharInfo>(), 1, 4));
        }
    }
}

void LockonMarkImpl::AnnounceEnd() {
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> info = m_target.lock()->m_info.lock();
        if (info.get() != NULL) {
            info->fn_801DC980(new AnnounceAttackCommand(boost::weak_ptr<CharInfo>(), 2, 4));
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
        m_state = 1;
    }
    m_position = GetTargetPosition(m_target);
    return true;
}

bool LockonMarkImpl::UpdateHold() {
    if (m_target.expired()) {
        m_state = 2;
        return true;
    }
    m_position = GetTargetPosition(m_target);
    return true;
}

/* Matching workaround: auto_inline around UpdateFadeOut. The original emits its 2.0f literal in
 * .sdata2 between BuildQuad (1.0f) and UpdateFadeIn (10.0f) while inlining the body into Update
 * (and discarding the out-of-line copy). */
#pragma auto_inline on
bool LockonMarkImpl::UpdateFadeOut(float dt) {
    m_alpha -= 2.0f * dt;
    if (m_alpha <= 0.0f) {
        m_alpha = 0.0f;
        return false;
    }
    return true;
}
#pragma auto_inline reset

void LockonMarkImpl::BuildQuad(RwIm2DVertex *vertices, const Fn8040Vector3 &pos, float halfSize,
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
    float maxColor = 255.0f;
    int c = static_cast<int>(maxColor);
    vertices[0].emissiveColor.red = c;
    vertices[0].emissiveColor.green = c;
    vertices[0].emissiveColor.blue = c;
    int a = static_cast<int>(maxColor * alpha);
    vertices[0].emissiveColor.alpha = a;
    vertices[1].emissiveColor.red = c;
    vertices[1].emissiveColor.green = c;
    vertices[1].emissiveColor.blue = c;
    vertices[1].emissiveColor.alpha = a;
    vertices[2].emissiveColor.red = c;
    vertices[2].emissiveColor.green = c;
    vertices[2].emissiveColor.blue = c;
    vertices[2].emissiveColor.alpha = a;
    vertices[3].emissiveColor.red = c;
    vertices[3].emissiveColor.green = c;
    vertices[3].emissiveColor.blue = c;
    vertices[3].emissiveColor.alpha = a;
    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;
    vertices[1].u = 0.0f;
    vertices[1].v = 1.0f;
    vertices[2].u = 1.0f;
    vertices[2].v = 0.0f;
    vertices[3].u = 1.0f;
    vertices[3].v = 1.0f;
}

} // namespace Weapon

int UnkSingleton_8000DCC0::fn_800623A8() {
    return lbl_805F0170;
}

int UnkSingleton_8000DCC0::fn_800623A0() {
    return lbl_805F0174;
}

namespace Weapon {

void LockonMarkImpl::OnDraw(RednerDrawArgs &) {
    float nearZ = RwIm2DGetNearScreenZ();
    int index = UnkSingleton_8000DCC0::Instance()->fn_800623A8();
    Fn8040Vector3 projected = fn_8000F654(m_position, index);
    Fn8040Vector3 screenPos;
    screenPos.x = projected.x;
    screenPos.y = projected.y;
    screenPos.z = nearZ;
    UnkRect_80272E94 *rect = fn_80272E94(UnkSingleton_8000DCC0::Instance()->fn_800623A0());
    screenPos.x -= static_cast<float>(fn_8000F850(rect));
    screenPos.y -= static_cast<float>(fn_8000F858(rect));
    float halfSize = 32.0f;
    float minBound = -halfSize;
    float maxY = halfSize + static_cast<float>(fn_80063008(rect) - fn_8000F858(rect));
    float maxX = halfSize + static_cast<float>(fn_80063018(rect) - fn_8000F850(rect));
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

    RwIm2DVertex vertices[4];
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

Fn8040Vector3 LockonMarkImpl::GetTargetPosition(const boost::weak_ptr<Target> &target) {
    if (target.expired()) {
        return Fn8040Vector3(0.0f, 0.0f, 0.0f);
    }
    boost::shared_ptr<Target> locked = target.lock();
    return locked->fn_801E73EC(&m_offset);
}

LockonMark::LockonMark(LockonMark **ownerSlot, const boost::weak_ptr<Target> &target)
    : Task(UnkTaskManager_8001C4F8::Instance()->GetLayer(15)), m_impl(new LockonMarkImpl(target)),
      m_ownerSlot(ownerSlot) {
    m_name = "LockonMark";
    m_flags |= 0x100;
    if (m_ownerSlot != NULL) {
        *m_ownerSlot = this;
    }
}

LockonMark::~LockonMark() {
    if (m_ownerSlot != NULL) {
        *m_ownerSlot = NULL;
    }
}

void LockonMark::Update(float dt) {
    if (!m_impl->Update(dt)) {
        m_flags |= 1;
    }
}

void LockonMark::fn_80061D10(const Fn8040Vector3 &offset) {
    m_impl->m_offset = offset;
}

void LockonMark::fn_80061D04() {
    m_ownerSlot = NULL;
}

} // namespace Weapon
