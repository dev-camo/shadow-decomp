#ifndef GAME_ENEMY_ENEMYVACUUMOBJECT_H
#define GAME_ENEMY_ENEMYVACUUMOBJECT_H

#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"

class EnemyRender;
class VacuumCommand;

/* Creates a CEnemyVacuumObject from command, model and absorbOnly (using VacuumObject::KIND_ABSORB
 * when absorbOnly is true, or SelectHoldableVacuumKind(command) otherwise), sets position, rotation
 * and COMMON_EFFECT_ENE_BULLET_A, and starts a VacuumObjectTask for it (forwards to
 * StartEnemyVacuumObject in EnemyVacuumObject.cpp; name and parameter spellings inferred). */
void CreateEnemyVacuumObject(VacuumCommand *command, const boost::shared_ptr<EnemyRender> &model,
                             const Vector3 *position, const Angle3 *rotation, bool absorbOnly);

/* Returns s_turnRateX (-18.0f), the x-axis spin rate per second that EnemyVacuumBullet.cpp
 * multiplies by dt for a thrown enemy model (wrapped by NormalizeAngle; name inferred). */
float GetEnemyVacuumTurnRateX();

#endif
