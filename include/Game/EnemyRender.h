#ifndef GAME_ENEMY_RENDER_H
#define GAME_ENEMY_RENDER_H

#include "Game/EnemyMotionEventArg.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class Unk801A35AC;
struct Unk801A35ACDescriptor;
class Unk801A4430;
struct _stMtnPlayWork;

/* Enemy model and motion wrapper (class name EnemyRender and inner EnemyRender::Impl from RTTI in
 * Game/EnemyRender.cpp). Owners hold it through the boost::shared_ptr returned by fn_802CD8E4 or
 * fn_802CDB08; the constructor and destructor are defined in Game/EnemyRender.cpp, where
 * boost::checked_delete<EnemyRender> is instantiated.
 *
 * Member function names are placeholders unless noted; descriptions come from their bodies and
 * callers (EggLastMech, BkWingLargeAI, EnemyBaseAI). */
class EnemyRender {
  public:
    class Impl;

    EnemyRender();
    ~EnemyRender();

    /* Stores value in Impl::m_speedScale (0x38). */
    void fn_802CD21C(float value);
    /* Clears Impl::m_motion.m_callback. */
    void fn_802CD228();
    /* Installs the callback of the model's motion events. */
    void fn_802CD270(const boost::function1<void, EnemyMotionEventArg &> &callback);
    /* Returns Impl::m_motion.m_control. */
    _stMtnPlayWork *fn_802CD420();
    /* Returns the model's position from Unk801A4430::fn_801A46C0. */
    Fn8040Vector3 fn_802CD450();
    /* Returns the vector from Unk801A4430::fn_801A469C. */
    Fn8040Vector3 fn_802CD4AC();
    /* Returns the translation of frame frameId, or lbl_805E07A0 when fn_802CD560 returns null. */
    Fn8040Vector3 fn_802CD508(int frameId);
    /* Returns the matrix of frame frameId from Unk801A4430::fn_801A46E4. */
    Fn8040Matrix34 *fn_802CD560(int frameId);
    Unk801A4430 *fn_802CD588();
    Unk801A35AC *fn_802CD5AC();
    /* Calls Unk801A35AC::fn_801A3AA0. Declared const from scheduling alone: the original loads the
     * Impl pointer before saving the link register (USA 0x802CD5D4), which MWCC does here only for
     * a const method. */
    void fn_802CD5CC() const;
    /* Calls Unk801A35AC::fn_801A3AFC. Declared const from scheduling alone (USA 0x802CD5F8), as for
     * fn_802CD5CC. */
    void fn_802CD5F0() const;
    /* Returns Impl::m_field34 (0x34). */
    float fn_802CD614();
    /* Stores arg0 in Impl::m_field34 (0x34). */
    void fn_802CD638(float arg0);
    /* Adds offset to the current motion position and applies it via Unk801A4430::fn_801A45E0. */
    void fn_802CD668(const Fn8040Vector3 &offset);
    /* Calls Unk801A4430::fn_801A4898(motionId, 0, blendFrames). */
    void fn_802CD68C(unsigned short motionId, float blendFrames);
    /* Calls Unk801A4430::fn_801A4584(rotation). */
    void fn_802CD6B8(const UnkRotation3 &rotation);
    /* Calls Unk801A4430::fn_801A4604(matrix). */
    void fn_802CD6F0(const Fn8040Matrix34 &matrix);
    /* Places the model via Unk801A4430::fn_801A4640(position, rotation). */
    void fn_802CD728(const Fn8040Vector3 &position, const UnkRotation3 &rotation);
    /* Places the model via Unk801A35AC::fn_801A367C(position, rotation). */
    void fn_802CD768(const Fn8040Vector3 &position, const UnkRotation3 &rotation);
    /* Applies m_field34 and draws with transform via Unk801A35AC::fn_801A386C. */
    void fn_802CD7A4(const Fn8040Matrix34 *transform);
    /* Applies m_field34 and draws via Unk801A35AC::fn_801A38E8. */
    void fn_802CD7E8();
    /* Advances the model's motion (dt is passed to Impl::fn_802CDEDC, which uses
     * lbl_8057D6A0.field_0xC.field_0x18 * m_speedScale). */
    void fn_802CD824(float dt);
    /* Initializes the model without motion control. */
    void fn_802CD848(int key, const Unk801A35ACDescriptor &parts);
    /* Initializes the model and, when resourceId is non-zero, its motion control. */
    void fn_802CD870(int key, const Unk801A35ACDescriptor &parts, unsigned int resourceId,
                     unsigned int firstMotionId);

    /* 0x00 */ boost::shared_ptr<Impl> field_0x0;

  private:
    EnemyRender(const EnemyRender &);
    EnemyRender &operator=(const EnemyRender &);
};
CHECK_SIZEOF(EnemyRender, 0x8);

extern "C" {
boost::shared_ptr<EnemyRender> fn_802CD8E4(int key, const Unk801A35ACDescriptor &parts);
boost::shared_ptr<EnemyRender> fn_802CDB08(int key, const Unk801A35ACDescriptor &parts,
                                           unsigned int resourceId, unsigned int firstMotionId);
}

#endif
