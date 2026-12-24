/* The parameters of Boss::Diablon and Boss Sonic for the three fights with them (see Diablon.h).
 *
 * The file's name is inferred. The files of this group are linked in alphabetical order, and the
 * records lie between the data of DiablonDesireBase.cpp and DiablonPartsBase.cpp. They belong to
 * neither: the compiler puts a file's own variables in front of its virtual tables, and four bytes
 * of padding separate the records from DiablonPartsBase.cpp's data. */
#include "Game/Diablon.h"

using Boss::Diablon::UnkDiablonParams_80558710;

UnkDiablonParams_80558710 lbl_80558710 = {
    /* The greatest value of Diablon::field_0xCC, the time per charge level, the barrier's delay */
    200, 4.0f, 0.0f,
    /* Idle */
    1.0f, 1.5f, 5.0f, 145.0f, 145.0f,
    /* Move */
    3.2f, 800.0f, 5.0f, 120.0f, 100.0f, 200.0f, 20.0f, 80.0f, 300.0f,
    /* Beam */
    5.5f, 0.2f, 1.0f, 30.0f, 45.0f, 1.0f, 25.0f, 100.0f, 9999.0f, 50.0f,
    /* Bomb */
    4.0f, 250.0f, 0.5f, 0.0f, 250.0f,
    /* Wipe */
    1.0f, 45.0f, 0.0f, 100.0f,
    /* The messages */
    0x10A, 0x10F, 0x10B, 0x110, 0x10C, 0x10D, 0x111, 0x112, 0x113, 0x116, 0x114, 0x115,
    /* Boss Sonic */
    2.0f, 150.0f, 70.0f, 40.0f, 20.0f, 0.001f, 1.5f, 50.0f, 75.0f};

UnkDiablonParams_80558710 lbl_805587F4 = {
    /* The greatest value of Diablon::field_0xCC, the time per charge level, the barrier's delay */
    200, 4.0f, 0.0f,
    /* Idle */
    1.0f, 1.5f, 5.0f, 145.0f, 145.0f,
    /* Move */
    3.2f, 800.0f, 5.0f, 120.0f, 100.0f, 200.0f, 20.0f, 80.0f, 300.0f,
    /* Beam */
    5.5f, 0.2f, 1.0f, 30.0f, 45.0f, 1.0f, 25.0f, 100.0f, 9999.0f, 50.0f,
    /* Bomb */
    4.0f, 250.0f, 0.5f, 0.0f, 250.0f,
    /* Wipe */
    1.0f, 45.0f, 0.0f, 100.0f,
    /* The messages */
    0x133, 0x138, 0x134, 0x139, 0x135, 0x136, 0x13A, 0x13B, 0x13C, 0x13F, 0x13D, 0x13E,
    /* Boss Sonic */
    2.0f, 150.0f, 70.0f, 40.0f, 20.0f, 0.25f, 1.0f, 20.0f, 75.0f};

UnkDiablonParams_80558710 lbl_805588D8 = {
    /* The greatest value of Diablon::field_0xCC, the time per charge level, the barrier's delay */
    200, 4.0f, 0.0f,
    /* Idle */
    1.0f, 1.5f, 5.0f, 145.0f, 145.0f,
    /* Move */
    3.2f, 800.0f, 5.0f, 120.0f, 100.0f, 200.0f, 20.0f, 80.0f, 300.0f,
    /* Beam */
    5.5f, 0.2f, 1.0f, 30.0f, 45.0f, 1.0f, 25.0f, 100.0f, 9999.0f, 50.0f,
    /* Bomb */
    4.0f, 250.0f, 0.5f, 0.0f, 250.0f,
    /* Wipe */
    1.0f, 45.0f, 0.0f, 100.0f,
    /* The messages */
    0x18E, 0x193, 0x18F, 0x194, 0x190, 0x191, 0x195, 0x196, 0x197, 0x19A, 0x198, 0x199,
    /* Boss Sonic */
    1.0f, 150.0f, 70.0f, 40.0f, 20.0f, 0.0f, 0.5f, 30.0f, 95.0f};
