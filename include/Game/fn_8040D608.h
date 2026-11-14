#ifndef GAME_FN_8040D608_H
#define GAME_FN_8040D608_H

#include "layout_check.h"
#ifdef __cplusplus
#include "Game/Singleton.h"
#endif

struct Fn8040D594Object;

#ifdef __cplusplus
namespace Sonicteam {
namespace System {
namespace Peripheral {
class IKeyboardManagerImp;
} // namespace Peripheral
} // namespace System
} // namespace Sonicteam
typedef Sonicteam::System::Peripheral::IKeyboardManagerImp Fn8040D594Provider;
#else
typedef struct Fn8040D594Provider Fn8040D594Provider;
#endif

/* Provisional member types for the manager's 0x30-stride records. The manager's
 * constructor (USA (GUPE8P) 0x8040D594) constructs two records with fn_8040D608/fn_8040D558;
 * its destructor (0x8040D4B8) destroys them with fn_8040D558. */
typedef struct Fn8040D608Object {
    /* 0x00 */ unsigned char field_0x0;
    /* 0x01 */ unsigned char field_0x1; /* Record index (0 or 1). */
    /* 0x02 */ unsigned short field_0x2;
    /* 0x04 */ unsigned short field_0x4;
    /* 0x08 */ unsigned int field_0x8;
    /* 0x0C */ unsigned int field_0xC;
    /* 0x10 */ unsigned int field_0x10;
    /* 0x14 */ unsigned int field_0x14;
    /* 0x18 */ unsigned int field_0x18;
    /* Unrecovered storage; the original member composition is unknown. */
    /* 0x1C */ unsigned char field_0x1C[0x10];
    /* 0x2C */ struct Fn8040D594Object *field_0x2C; /* Containing manager. */
} Fn8040D608Object;
CHECK_SIZEOF(Fn8040D608Object, 0x30);

/* Provisional manager layout through its owned interface pointer. */
typedef struct Fn8040D594Object {
#ifdef __cplusplus
    /* 0x8040D594: constructs the two records, clears field_0x60 and stores in each record its
     * index (0x1) and the manager's address (0x2C). */
    Fn8040D594Object();
    /* 0x8040D4B8: deletes the object at field_0x60 through its vtable when it is not null and
     * destroys the records. The C++ parts of this struct are declared only for C++ includers. */
    ~Fn8040D594Object();
#endif

    /* 0x00 */ Fn8040D608Object field_0x0[2];
    /* 0x60 */ Fn8040D594Provider *field_0x60;

#ifdef __cplusplus
  private:
    // Reconstruction safeguard: the constructor stores the manager's address in each record
    // (USA 0x8040D5E8) and the destructor deletes the object at field_0x60 (0x8040D4E0), so a
    // copy would keep back-pointers into the source and share the owned object.
    Fn8040D594Object(const Fn8040D594Object &);
    Fn8040D594Object &operator=(const Fn8040D594Object &);
#endif
} Fn8040D594Object;
CHECK_SIZEOF(Fn8040D594Object, 0x64);
CHECK_OFFSETOF(Fn8040D594Object, field_0x0, 0x00);
CHECK_OFFSETOF(Fn8040D594Object, field_0x60, 0x60);

#ifdef __cplusplus
extern "C" {
#endif

// fn_8040D498.c
void *fn_8040D498(void **slot);
Fn8040D608Object *fn_8040D4AC(Fn8040D594Object *manager, unsigned int index);

// fn_8040D608.c
void fn_8040D608(Fn8040D608Object *object);

#ifdef __cplusplus
}

/* Returns the one manager, which CreateStatic::Create (Game/Singleton.h) constructs at its first
 * call. The name is a placeholder after the out-of-line copy (USA (GUPE8P) 0x80177D1C) that the
 * callers call; that copy expands Create, calls the constructor (0x80177D48) and registers the
 * destructor (0x80177D5C). Defined inline (inferred from the place of its static pointer, see
 * Game/CameraModeMtnViewer.cpp); the name of the pointer is inferred. */
extern "C" inline Fn8040D594Object *fn_80177D1C(void) {
    static Fn8040D594Object *s_instance;

    if (s_instance == 0) {
        s_instance = Sonicteam::System::CreateStatic<Fn8040D594Object>::Create();
    }

    return s_instance;
}
#endif

#endif
