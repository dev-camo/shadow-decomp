#ifndef GAME_ENEMYRENDER_H
#define GAME_ENEMYRENDER_H

#include "Game/EnemyMotionEventArg.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class Unk801A35AC;
class Unk801A4430;
struct _stMtnPlayWork;
struct Unk801A35ACDescriptor;

/* The model of an enemy (class name EnemyRender from RTTI; Game/EnemyRender.cpp). The factories
 * fn_802CD8E4 and fn_802CDB08 (see EnemyDispFunc.h) allocate the 8-byte wrapper and own it
 * through a boost::shared_ptr, whose deleter needs the public destructor; copying is private and
 * not defined. The constructor allocates the 0x3C-byte EnemyRender::Impl (the model at 0x0, the
 * motion at 0x8) and makes the wrapper's only member a shared pointer that owns it.
 *
 * Member names are placeholders. Descriptions cite the function's body or, where they say so,
 * the callers' use; the reference spellings are inferred. */
class EnemyRender {
  public:
    /* The 0x3C-byte implementation (class name from RTTI). */
    class Impl;

    EnemyRender();
    ~EnemyRender();

  private:
    EnemyRender(const EnemyRender &);
    EnemyRender &operator=(const EnemyRender &);

  public:
    /* Stores value as the float at 0x38 of the object that field_0x0 points to (behaviour from its
     * body). */
    void fn_802CD21C(float value);
    /* Installs the callback of the model's motion events. */
    void fn_802CD270(const boost::function1<void, EnemyMotionEventArg &> &callback);
    /* The motion control that the boss passes to fn_800C7F7C for its probe. */
    _stMtnPlayWork *fn_802CD420();
    /* The position that the boss copies to its own after the model update. */
    Fn8040Vector3 fn_802CD450();
    /* The position of the frame with the given id, taken from the matrix that fn_802CD560 returns
     * for it; when that returns null, a copy of the zero vector lbl_805E07A0 (USA (GUPE8P)
     * 0x802CD528-0x802CD548). */
    Fn8040Vector3 fn_802CD508(int frameId);
    /* The matrix of the frame with the given id. */
    Fn8040Matrix34 *fn_802CD560(int frameId);
    /* Passes the address 0x28 bytes into the object at 0x0 to fn_802CD250 (behaviour from its
     * body). */
    void fn_802CD228();
    Unk801A4430 *fn_802CD588();
    Unk801A35AC *fn_802CD5AC();
    /* Calls fn_801A3AFC of the object's Unk801A35AC (behaviour from its body). */
    void fn_802CD5F0();
    /* Calls fn_801A3AA0 of the object's Unk801A35AC (behaviour from its body); BkChaos's chibis
     * call it when they join the owner and fn_802CD5F0 when they leave it. */
    void fn_802CD5CC();
    /* Passes motionId, 0 and blendFrames to fn_801A4898 of the object's Unk801A4430 (behaviour
     * from its body). */
    void fn_802CD68C(unsigned short motionId, float blendFrames);
    /* Returns the float at 0x34 of the object that fn_802CD448 returns (behaviour from its body).
     * EggPierrot's ball passes it to its own model's fn_801A39E0 each update. */
    float fn_802CD614();
    void fn_802CD638(float arg0);
    /* Passes matrix to fn_801A4604 of the model's Unk801A4430 (behaviour from its body; the
     * reference is fn_801A4604's parameter type). */
    void fn_802CD6F0(const Fn8040Matrix34 &matrix);
    /* Places the model at position, turned by rotation. */
    void fn_802CD728(const Fn8040Vector3 &position, const UnkRotation3 &rotation);
    /* Passes position and rotation to fn_801A367C of the model's fn_802CD448 object (behaviour
     * from its body). */
    void fn_802CD768(const Fn8040Vector3 &position, const UnkRotation3 &rotation);
    void fn_802CD7E8();
    /* The model update, with the update time. */
    void fn_802CD824(float dt);
    /* Sets up the model's parts (see fn_802CD8E4). */
    void fn_802CD848(int key, const Unk801A35ACDescriptor &parts);
    /* Sets up the motion from resourceId and firstMotionId when resourceId is not 0, then the
     * model's parts with the motion's control (behaviour from its body). */
    void fn_802CD870(int key, const Unk801A35ACDescriptor &parts, unsigned int resourceId,
                     unsigned int firstMotionId);
    /* See Impl::fn_802CDE7C. */
    void fn_802CD668(const Fn8040Vector3 *target);
    void fn_802CD6B8(const UnkRotation3 &rotation);
    /* Draws the model with field_0x34 at transform. */
    void fn_802CD7A4(const Fn8040Matrix34 *transform);
    /* The motion's rotation (counterpart of fn_802CD450). */
    Fn8040Vector3 fn_802CD4AC();

  private:
    /* Returns the implementation (an out-of-line member, USA 0x802CD448). */
    Impl *fn_802CD448();

  public:
    /* The implementation the constructor allocates (fn_802CD448 returns its get()). */
    /* 0x00 */ boost::shared_ptr<Impl> field_0x0;
};
CHECK_SIZEOF(EnemyRender, 0x8);

#endif
