#ifndef GAME_MATH_ROTATEORDER_H
#define GAME_MATH_ROTATEORDER_H

/* The order in which three angles turn a vector about the axes: ROTATE_ORDER_YXZ turns it about y,
 * then x, then z. The rotations that a matrix is multiplied by stand the other way round
 * (RotateMatrix).
 *
 * "Rotate order" is the developers' word: the North American Xbox release checks the order of a
 * collision setting with "illegal rotate order" (0x17D540). The names of the type and of its values
 * are inferred. The letters are those of GetRotXYZ, GetRotYXZ and GetRotZXY, which take the angles
 * for these three orders out of a matrix and have their names from an unstripped PS2 binary of
 * Sonic Heroes. In the PS2 release (SLUS-21261) the value takes one byte (0x40 in CharInfo), as an
 * enumeration does there. */
enum RotateOrder { ROTATE_ORDER_XYZ, ROTATE_ORDER_YXZ, ROTATE_ORDER_ZXY };

/* Returns order (placeholder name). Four functions hand the order of a character info on through
 * it: SetAngleCommand's Execute, behind which its copy stands (0x801DBD00, USA (GUPE8P)),
 * ChaosSpear's UpdateMatrix, Katana's RequestBullet and LamborghiniImpl::UpdatePoints. The PS2
 * release calls it in the same four (0x2C7380); what it was meant to convert is not known. */
inline RotateOrder fn_801DBD00(RotateOrder order) {
    return order;
}

#endif
