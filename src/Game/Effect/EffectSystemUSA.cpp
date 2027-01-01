/* SonicteamUSA::System::Effect::EffectSystemUSA (class name from RTTI). File name inferred from the
 * class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Effect/EffectSystemUSA.h"
#include "Game/System/Heap.h"
/* Matching workaround: nothing in this file uses the next header. The first copy of its class's
 * instance pointer (USA (GUPE8P) 0x805EE090) stands behind the .sbss of CollisionResult.cpp
 * (0x805EE088) and in front of that of EffectVolumeShadowUSA.cpp (0x805EE098), so a file between
 * the two includes the header: one of two collision files (0x800266D4-0x800273E4) or, more likely,
 * one of the seven effect files (0x800273E4-0x800288D8). That it is this one is inferred. Revisit
 * if something shows which file it is. */
#include "Game/System/Light.h"
#include "Game/Math/Random.h"
#include "Game/Camera/CameraScreenManager.h"
#include <cstring>

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Creates the heap over buffer (size bytes) that Allocate and Free use. A failed allocation of
 * the heap object leaves m_heap null, which Allocate and Free do not check. */
void EffectSystemUSA::Init(void *buffer, unsigned int size) {
    m_buffer = buffer;
    m_heap = new Sonicteam::System::Heap(buffer, size);
    m_pool = 0;
}

/* Deletes the heap and returns the buffer that Init received, which the caller owns again. */
void *EffectSystemUSA::Finish() {
    void *buffer = m_buffer;
    delete m_heap;
    m_heap = 0;
    m_buffer = 0;
    return buffer;
}

/* Allocates size bytes, 16-byte aligned, from the heap; returns 0 when the heap has no room. */
void *EffectSystemUSA::Allocate(unsigned int size) throw() {
    return m_heap->AllocAligned(16, size);
}

void EffectSystemUSA::Free(void *block) {
    m_heap->Free(block);
}

void EffectSystemUSA::Fill(void *destination, signed char value, unsigned int size) {
    std::memset(destination, value, size);
}

void EffectSystemUSA::Copy(void *destination, const void *source, unsigned int size) {
    std::memcpy(destination, source, size);
}

float EffectSystemUSA::Random() {
    return RandomFloat();
}

/* Returns the RenderWare camera of CameraScreenManager. */
RwCamera *EffectSystemUSA::GetCamera() {
    return Camera::CameraScreenManager::Instance()->m_camera;
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
