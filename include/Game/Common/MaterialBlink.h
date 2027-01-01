#ifndef GAME_COMMON_MATERIALBLINK_H
#define GAME_COMMON_MATERIALBLINK_H

class Task;
struct MaterialParam;

/* Creates a MaterialBlinkTask under parent that blinks parameters' colour in (red, green, blue)
 * for time seconds and returns it, or null when the allocation fails (behaviour from its body;
 * name inferred; confirmed cdecl, free or static member function, in the North American Xbox
 * release at 0x58640). parameters must stay alive until the task is destroyed: its destructor
 * resets the colour. BossCtrlUnit_DamageEff passes m_param->m_render and m_param->m_materialParam,
 * Diablon::Parts::Body passes m_diablon->m_controller and &m_diablon->m_materialParam, and
 * EggLastMech passes m_task and its model's part 0 material parameters, all with (1, 0, 0) for 1
 * second. */
Task *CreateMaterialBlink(Task *parent, MaterialParam *parameters, float red, float green,
                          float blue, float time);

#endif
