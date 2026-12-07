#ifndef GAME_FN_8033F0F8_H
#define GAME_FN_8033F0F8_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"

class CharCommand;
class GadgetModelInfo;

/* Creates a 0x3C-byte VacuumBomb::Bomb from command, model and arg2 and wraps it in a
 * shared_ptr<VacuumObject>. Although the parameter is typed CharCommand *, the body downcasts it
 * to VacuumCommand * and VacuumObject's constructor reads VacuumCommand fields, so command must
 * point to a live VacuumCommand. position and rotation must be non-null (passed directly to
 * fn_802382E0 and fn_80238268), and the bomb allocation must succeed (the returned pointer is
 * immediately dereferenced through object and bomb without a null check).
 *
 * The factory sets position and rotation before calling ChooseAxes() to select the axis frame used
 * by Update(), sets effect id 0x252 via fn_802380C4, and creates a VacuumObjectTask that retains
 * the shared_ptr<VacuumObject> (which in turn retains model).
 *
 * Callers: the BAMine gadget's command handler, Bomb::OnCommand and HealingUnit::OnCommand pass
 * arg2 0, 0 and 1 and release their own model pointer right after the call.
 *
 * Behaviour inferred from the body; the original name is unknown. The signature is inferred too:
 * the function forwards command, the model's address and arg2 to the constructor unchanged
 * (0x8033F12C-0x8033F138) and position and rotation to the virtual calls, so the bytes do not
 * determine the parameter types, pointer or reference spellings or const qualifiers. */
extern "C" void fn_8033F0F8(CharCommand *command, const boost::shared_ptr<GadgetModelInfo> &model,
                            int arg2, const Fn8040Vector3 *position, const UnkRotation3 *rotation);

#endif
