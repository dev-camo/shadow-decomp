/* Clears an element of the array constructed by Pad2Keyboard::Implementor's constructor
 * (USA 0x8040E274; inferred purpose). */

#include "Game/fn_8040E310.h"

void fn_8040E38C(Fn8040E310Object *object) {
    object->field_0x4 = 0;
    object->field_0x0 = 0;
    object->mode = 0;
}
