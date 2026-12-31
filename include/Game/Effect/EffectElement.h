#ifndef GAME_EFFECT_EFFECTELEMENT_H
#define GAME_EFFECT_EFFECTELEMENT_H

#include "Game/Math/Geometry.h"
#include "Game/Effect/EffectSystem.h"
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
    ELEMENT_STOP_REQUESTED = 0x10 /* set by RequestStop or SetStopRequested */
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

    /* Inline flag and state accessors present in the North American Xbox release: IsActive
     * (0x4A0E0), Deactivate (0x4AB90; PS2 SLUS-21261 0x3CD4A0), IsPaused (0x4A260), Pause
     * (0x317A40), Resume (0x52660), IsHidden (0x314D40), Hide (0x69000), Show (0x69010),
     * IsStopRequested (0x3132A0), RequestStop (0x52670; PS2 SLUS-21261 0x3CD6E0), GetTimeScale
     * (0x317500), SetTimeScale (0x52680) and SetMatrixSource (0xBF7C0); names are inferred.
     * SetStopRequested (sets ELEMENT_STOP_REQUESTED without clearing the transform sources) and the
     * three remaining source setters below are inferred from callers: no standalone copy of
     * SetStopRequested is known (expanded in North American Xbox callers such as 0x6907C and
     * 0x1459A1), and the kept boost::shared_ptr<EffectElement>::operator-> calls across 14 sites
     * (including PjsEventActionEffect::StopEffects at USA (GUPE8P) 0x80328400, right between
     * RequestStop and Deactivate) show an inline member function. Calling these through
     * boost::shared_ptr<EffectElement> also keeps shared_ptr::operator-> out of line, as in the
     * GameCube releases. The four flag queries are non-const: with const, GC/2.7 reloads m_flags in
     * Deactivate after IsActive/IsPaused in EffectObjectRW3::Update (0x31E470 in that release).
     * They choose between true and false because the PS2 release converts the masked flag to 0 or 1
     * before it tests it (0x5C689C and 0x5C68AC in the same function). */
    bool IsActive() {
        return (m_flags & ELEMENT_ACTIVE) ? true : false;
    }
    void Deactivate() {
        m_flags &= ~ELEMENT_ACTIVE;
    }
    bool IsPaused() {
        return (m_flags & ELEMENT_PAUSED) ? true : false;
    }
    void Pause() {
        m_flags |= ELEMENT_PAUSED;
    }
    void Resume() {
        m_flags &= ~ELEMENT_PAUSED;
    }
    bool IsHidden() {
        return (m_flags & ELEMENT_HIDDEN) ? true : false;
    }
    void Hide() {
        m_flags |= ELEMENT_HIDDEN;
    }
    void Show() {
        m_flags &= ~ELEMENT_HIDDEN;
    }
    bool IsStopRequested() {
        return (m_flags & ELEMENT_STOP_REQUESTED) ? true : false;
    }
    void SetStopRequested() {
        m_flags |= ELEMENT_STOP_REQUESTED;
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
    float SetTimeScale(float scale) {
        float previous = m_timeScale;
        m_timeScale = scale;
        return previous;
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

    /* Nesting depth of active COMMAND_LOOP_START blocks. A plain char: unsigned in the GameCube
     * releases and signed in the PS2 release (lb at 0x5D9A04). */
    /* 0x04 */ char m_loopDepth;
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
