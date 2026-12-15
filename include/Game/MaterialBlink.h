#ifndef GAME_MATERIALBLINK_H
#define GAME_MATERIALBLINK_H

class Task;
struct Unk801A35ACParameters;

extern "C" {
/* Creates a MaterialBlinkTask under parent that blinks parameters' colour in (red, green, blue)
 * for time seconds and returns it, or null when the allocation fails (behaviour from its body;
 * placeholder name). parameters must stay alive until the task is destroyed: its destructor
 * resets the colour. The EggLastMech boss passes the parameters of its model's part 0 and
 * DiablonPartsBody its Diablon's field_0x98, both with (1, 0, 0) for 1 second. */
Task *fn_80336888(Task *parent, Unk801A35ACParameters *parameters, float red, float green,
                  float blue, float time);
}

#endif
