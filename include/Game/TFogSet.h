#ifndef GAME_TFOGSET_H
#define GAME_TFOGSET_H

#include "Game/Singleton.h"
#include "Game/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

static const int kFogRecordCount = 24;

/* One of the 24 0x28-byte records of a stage's fog file (placeholder name). The loader reverses
 * the byte order of every word except the four bytes at 0x24. */
struct UnkFogRecord_8016A108 {
    /* Bits that TFogSet::fn_8016A3A4 tests against the indices for which fn_8003AA30 is true. */
    /* 0x00 */ u32 field_0x0[4];
    /* TFogSet averages these two into the camera's near and far planes. */
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* When it is 1, TFogSet also averages field_0x1C into the fog distance and the three bytes at
     * 0x24 into the fog colour. */
    /* 0x18 */ s32 field_0x18;
    /* 0x1C */ float field_0x1C;
    /* The loader replaces it with field_0x14 when it is below 1.0f; nothing here reads it. */
    /* 0x20 */ float field_0x20;
    /* Three colour bytes that TFogSet adds to the red, green and blue of an RwRGBA fog colour
     * (member names inferred from that use; see the note at the render state call in
     * Game/TFogSet.cpp). */
    /* 0x24 */ u8 red;
    /* 0x25 */ u8 green;
    /* 0x26 */ u8 blue;
    /* 0x27 */ u8 field_0x27;
};
CHECK_SIZEOF(UnkFogRecord_8016A108, 0x28);

/* The stage's fog file, loaded on request (placeholder name). Its one instance is the
 * function-local static of Sonicteam::System::CreateStatic<UnkFogData_8016A4C8>::Create, which
 * fn_8016A4C8 calls on first use; that this template is used is inferred from the code of the
 * creating function, which is the template's (Game/Singleton.h). Method and member names are
 * inferred. */
class UnkFogData_8016A4C8 {
  public:
    /* Returns false while a load is in progress (m_state 1). Otherwise clears field_0x8, releases
     * the data when there is some, formats the path and requests the file with fn_8016A108 as the
     * callback; m_state becomes 1 when the file manager's LoadAsync accepts the request and 0
     * otherwise, and the result is whether it is 1 (0x8016A288). */
    bool Load();
    /* Sets m_state to 0 and releases the data when there is some (0x8016A240). */
    void Unload();
    /* Formats "stg%04d/stg%04d.fog" with the word at 0xA8 of lbl_8057D6A0 into m_path
     * (0x8016A200). */
    void FormatPath();

    /* 0 without data, 1 while loading, 2 once fn_8016A108 has stored the data. */
    /* 0x00 */ s32 m_state;
    /* 0x04 */ UnkFogRecord_8016A108 *m_data;
    /* Load and the code at 0x801740C4 clear it, the code at 0x80174174 sets it, and TFogSet's
     * Update does nothing while it is set (meaning unknown). */
    /* 0x08 */ u8 field_0x8;
    /* The length is unknown: the formatted path takes 20 bytes, and the object with its alignment
     * takes 0x30 bytes of .bss. */
    /* 0x09 */ char m_path[0x30 - 0x9];

  private:
    /* The cached pointer belongs to the loader file. Its form as a class static is inferred. */
    static UnkFogData_8016A4C8 *s_instance;
    friend UnkFogData_8016A4C8 *fn_8016A4C8();

    /* Sets m_state to 0 and nothing else (0x8016A350): Load and Unload rely on the zeroed storage
     * of the one static instance for m_data, so only CreateStatic::Create constructs it. */
    UnkFogData_8016A4C8();
    friend class Sonicteam::System::CreateStatic<UnkFogData_8016A4C8>;

    /* Reconstruction safeguard: the object releases m_data with fn_80049B34 in Load and Unload, so
     * a copy would release the same data twice. */
    UnkFogData_8016A4C8(const UnkFogData_8016A4C8 &);
    UnkFogData_8016A4C8 &operator=(const UnkFogData_8016A4C8 &);
};
CHECK_SIZEOF(UnkFogData_8016A4C8, 0x30);

/* Returns the fog data, which CreateStatic::Create constructs at the first call (0x8016A4C8). Code
 * outside this file calls it too (USA (GUPE8P) 0x801740C0, 0x80174170, 0x801E5A14 and
 * 0x801E5B50). */
UnkFogData_8016A4C8 *fn_8016A4C8();

/* TFogSet (class name from RTTI, with Task as its only base): blends the camera's near, far and
 * fog distances and the fog colour towards the averages of the fog records that apply. The
 * names of fn_8016A35C and fn_8016A3A4 are placeholders. */
class TFogSet : public Task {
  public:
    /* Requests the fog file, stores index, sets the camera's near and far planes to 1 and 30000
     * and clears field_0x1809 of fn_8003A840's object (0x8016A958). The one call (0x801783F8, in
     * 0x80178020) passes the word at 0x8 of fn_80046178's manager as parent and 0 as index. */
    TFogSet(Task *parent, int index);
    /* Unloads the fog file and calls fn_8016A35C (0x8016A8EC). */
    virtual ~TFogSet();
    /* Does nothing until the fog file is loaded (m_state 2) or while its field_0x8 is set.
     * Otherwise, over the records that fn_8016A3A4 marks, averages the camera's near and far planes
     * with the records' field_0x10 and field_0x14 and moves the planes 2% of the way towards the
     * averages (a near plane below 1 becomes 1); when some of them are of type 1, also moves the
     * camera's fog distance and the fog colour 2% of the way towards their averages with those
     * records' field_0x1C and colours, sets the fog type to linear, sets field_0x1809 of
     * fn_8003A840's object and stores the colour at the start of lbl_8057D6A0, and otherwise clears
     * field_0x1809 (0x8016A520). The planes are left alone when no record is marked. dt is not
     * used. */
    virtual void Update(float dt);

    /* Sets active[i] to 1 for each fog record i whose field_0x0 has a bit set for an index for
     * which fn_8003AA30 is true with mode 1 for lbl_8051CE88[field_0x28], and to 0 for the
     * others. Only indices below 0x80 can mark a record. With a null block manager the
     * original leaves active unset (USA (GUPE8P) 0x8016A3D0). Portable builds clear it.
     * active must point to 24 writable bytes (USA function start 0x8016A3A4). */
    void fn_8016A3A4(u8 *active);
    /* Clears field_0x1809 of fn_8003A840's object and stores 0 in the blue, green and red of the
     * fog colour at the start of lbl_8057D6A0 (0x8016A35C). */
    void fn_8016A35C();

    static const char *s_name;

    /* Selects which of the four entries of lbl_8051CE88 fn_8016A3A4 queries. */
    /* 0x28 */ int field_0x28;
    /* The constructor sets it; the next Update that gets past its two early returns clears it
     * and starts from a near plane and a fog distance of 1 and a far plane of 30000 instead of
     * the camera's (meaning otherwise unknown). */
    /* 0x2C */ bool field_0x2C;

  private:
    /* Reconstruction safeguard: Task's constructor makes a task without a parent its own m_prev
     * and appends any other task to its parent's children; a member-wise copy would keep the
     * original's links. */
    TFogSet(const TFogSet &);
    TFogSet &operator=(const TFogSet &);
};
CHECK_SIZEOF(TFogSet, 0x30);

#endif
