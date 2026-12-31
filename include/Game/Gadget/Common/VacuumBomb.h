#ifndef GAME_GADGET_COMMON_VACUUMBOMB_H
#define GAME_GADGET_COMMON_VACUUMBOMB_H

#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"

class CharCommand;
class GadgetModelInfo;

/* Creates a 0x3C-byte VacuumBomb::Bomb from command, model and kind (0 = Bomb::BombBlast on hit
 * when thrown, 1 = HealingUnit::HealingBlast) and wraps it in a shared_ptr<VacuumObject>. Although
 * the parameter is typed CharCommand *, the body downcasts it to VacuumCommand * and
 * VacuumObject's constructor reads VacuumCommand fields, so command must point to a live
 * VacuumCommand. position and rotation must be non-null (passed directly to SetPosition and
 * SetRotation), and the bomb allocation must succeed (the returned pointer is immediately
 * dereferenced through object and bomb without a null check).
 *
 * The factory sets position and rotation before calling ChooseAxes() to select the axis frame used
 * by Update(), sets COMMON_EFFECT_ENE_BULLET_A with SetEffect, and creates a VacuumObjectTask that
 * retains the shared_ptr<VacuumObject> (which in turn retains model).
 *
 * Callers: the BAMine gadget's command handler, Bomb::OnCommand and HealingUnit::OnCommand pass
 * kind 0, 0 and 1 and release their own model pointer right after the call.
 *
 * Behaviour, header name and function name are inferred from the body (confirmed cdecl, free or
 * static member function, in the North American Xbox release at 0x1BECD0). The signature is
 * inferred too: the function forwards command, the model's address and kind to the constructor
 * unchanged (0x8033F12C-0x8033F138) and position and rotation to the virtual calls, so the bytes
 * do not determine the parameter types, pointer or reference spellings or const qualifiers. */
void CreateVacuumBomb(CharCommand *command, const boost::shared_ptr<GadgetModelInfo> &model,
                      int kind, const Vector3 *position, const Angle3 *rotation);

#endif
