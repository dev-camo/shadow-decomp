#ifndef GAME_EFFECTELEMENT_H
#define GAME_EFFECTELEMENT_H

#include "Game/Geometry.h"
#include "Game/EffectSystem.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Effect {
namespace System {

class EffectManager;
struct EffectLaunchInfo;
struct EffectElementDefinition;

/* The flags of an effect. The names are inferred from the update, draw and stop paths. The effects
 * that an EffectArranger launches take over its paused, hidden and stop flags, also while it is
 * paused. */
enum {
    ELEMENT_ACTIVE = 1,           /* cleared when the effect ends; the manager then removes it */
    ELEMENT_UPDATED = 2,          /* set after the first update; the time runs from the second on */
    ELEMENT_PAUSED = 4,           /* the time of the effect stands still */
    ELEMENT_HIDDEN = 8,           /* Render draws nothing */
    ELEMENT_STOP_REQUESTED = 0x10 /* set by RequestStop */
};

/* Render groups stored in EffectElement::m_renderGroup and passed to EffectManager::Render (names
 * inferred from EffectManagerUSA::DrawOpaq through DrawShimmer and the EffectDraw*Task RTTI
 * classes). In the PS2 release SLUS-21261, m_renderGroup is loaded and stored as a 4-byte word
 * (0x5D2548, 0x5D4AF8), as is m_savedRenderGroup (0x3F2E28..0x3F2E58), while Render's argument
 * arrives in a1, moves to s3 at 0x5D2504, and is compared against m_renderGroup at 0x5D254C;
 * the fields remain int and keeping int for Render's parameter is inferred. */
enum RenderGroup {
    RENDER_GROUP_OPAQ = 0,
    RENDER_GROUP_PUNCH = 1,
    RENDER_GROUP_TRANS = 2,
    RENDER_GROUP_ADD = 3,
    RENDER_GROUP_SUB = 4,
    RENDER_GROUP_GLARE = 5,
    RENDER_GROUP_SHIMMER = 6
};

/* Class name from RTTI. Method and member names are inferred where not placeholders. */
class EffectElement {
  public:
    EffectElement(EffectElementDefinition *definition, EffectLaunchInfo *info,
                  EffectManager *manager);
    virtual ~EffectElement();
    virtual void Update(float deltaTime) = 0;
    virtual void Render() = 0;

    /* Inferred: each new expression in EffectManagerRW3::CreateElement allocates through
     * EffectSystem::GetInstance()->Allocate, and its cleanup uses EffectElement::operator
     * delete. */
    static void *operator new(size_t size) {
        return EffectSystem::GetInstance()->Allocate(size);
    }

    static void operator delete(void *block) {
        EffectSystem::GetInstance()->Free(block);
    }

    /* Matching workaround: inline accessors keep shared_ptr::operator-> out of line, as
     * in the original. Direct field access expands it in place and removes those calls.
     * Accessor names are inferred; revisit when the original interface is identified. */
    bool HasFlags(u32 mask) const {
        return (m_flags & mask) != 0;
    }
    void SetFlags(u32 mask) {
        m_flags |= mask;
    }
    void ClearFlags(u32 mask) {
        m_flags &= ~mask;
    }
    void RequestStop() {
        m_flags |= ELEMENT_STOP_REQUESTED;
        m_matrixSource = 0;
        m_translationSource = 0;
        m_rotationSource = 0;
    }
    float GetTimeScale() const {
        return m_timeScale;
    }
    void SetTimeScale(float scale) {
        m_timeScale = scale;
    }
    void SetMatrixSource(const Matrix34 *matrix) {
        m_matrixSource = matrix;
    }
    void SetTranslationSource(const Vector3 *translation) {
        m_translationSource = translation;
    }
    void SetRotationSource(const Vector3 *rotation) {
        m_rotationSource = rotation;
    }
    void SetTimeScaleSource(const float *source) {
        m_timeScaleSource = source;
    }

    /* Member functions (each takes this in ecx in the North American Xbox release); names inferred.
     * The const reference of SetBaseRotation is inferred from
     * Effect::PJS::Launcher::LaunchAtDirection: the vector it passes (0x80305448, USA (GUPE8P)) is
     * at r1+0x30, below the result of the negation at r1+0x3C. A temporary constructed in the call
     * gets that slot and a named local the slot above it (both measured). A pointer parameter
     * cannot take the temporary, and UpdateTransform passes the stored rotation without a copy,
     * which a by-value parameter would make. The const reference of SetBaseMatrix is inferred from
     * BKTank::SetBKTank's Update, which passes the matrix that GetNodeMatrix returns by value in
     * place: the effect pointer it tests is loaded before that call and reused as the first
     * argument after it (0x8031FBE8-0x8031FC08). A pointer parameter needs a name for that result:
     * a named matrix adds a copy of it at each of Update's six calls (three instructions more), and
     * a named reference to it reloads the effect pointer after the call (three words differ at each
     * call) (both measured). The const reference of SetBasePosition is inferred the same way from
     * DevilDoomCtrlUnit_Bit::Break: the effect pointer stays in r30 across the call at USA (GUPE8P)
     * 0x803259D8 that returns the position by value, and SetBasePosition takes that result in place
     * at 0x803259E4. */
    void UpdateTransform(float deltaTime);
    void SetBasePosition(const Vector3 &position);
    void SetBaseMatrix(const Matrix34 &matrix);
    void SetBaseRotation(const Vector3 &rotation);

    /* Nesting depth of active COMMAND_LOOP_START blocks. */
    /* 0x04 */ unsigned char m_loopDepth;
    /* Nested loops entered after ELEMENT_STOP_REQUESTED; while nonzero, loop ends skip restart. */
    /* 0x05 */ signed char m_stoppedLoopDepth;
    /* 0x08 */ unsigned int m_size;
    /* 0x0C */ float m_elapsed;
    /* 0x10 */ float m_timeScale;
    /* 0x14 */ const float *m_timeScaleSource;
    /* 0x18 */ u32 m_flags;
    /* 0x1C */ EffectManager *m_manager;
    /* 0x20 */ boost::shared_ptr<EffectElement> m_updatePrev;
    /* 0x28 */ boost::shared_ptr<EffectElement> m_updateNext;
    /* Render group (a RenderGroup value) tested by EffectManager::Render(int group). */
    /* 0x30 */ int m_renderGroup;
    /* 0x34 */ boost::shared_ptr<EffectElement> m_renderPrev;
    /* 0x3C */ boost::shared_ptr<EffectElement> m_renderNext;
    /* Not a pointer to const: EffectShimmerRW3::Render reads a byte through it, and GC/2.7 gives
     * the byte another register if the pointer is to const. */
    /* 0x44 */ EffectElementDefinition *m_definition;
    /* 0x48 */ const Matrix34 *m_matrixSource;
    /* 0x4C */ const Vector3 *m_translationSource;
    /* 0x50 */ const Vector3 *m_rotationSource;
    /* 0x54 */ Matrix34 m_transform;
    /* 0x84 */ Matrix34 m_baseTransform;
    /* 0xB4 */ Vector3 m_previousTranslation;
    /* 0xC0 */ Vector3 m_translationVelocity;
    /* 0xCC */ Vector3 m_translation;
    /* 0xD8 */ Vector3 m_rotation;
    /* 0xE4 */ Vector3 m_scale;
    /* 0xF0 */ Vector3 m_velocity;
};
CHECK_SIZEOF(EffectElement, 0xFC);

} // namespace System
} // namespace Effect

#endif
