#ifndef GAME_SYSTEM_RELOCATABLEFILE_H
#define GAME_SYSTEM_RELOCATABLEFILE_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A loaded file whose data contains pointers. In the file they are offsets from the start of the
 * data; the constructor turns them into addresses, so that the data can be used where it was
 * loaded. The names of the class, its members and its file are inferred.
 *
 * The USA (GUPE8P) disc has 1862 files of this format: the .BIN files of the sound effects, the
 * scores and the hints and, in the .one archives, all .BIN, .CCL, .PTP and .PTB files. After a
 * header they contain the data, the list of its pointers (the relocations), a list of names for
 * parts of the data and the strings of these names. Each of the files has one name, which stands
 * for the start of the data; in the .BIN files it is "SCENE". */
class RelocatableFile {
  public:
    /* An entry of the list of names. Both offsets have the byte order of the file. */
    struct Name {
        unsigned int dataOffset; /* of the part that has the name, from m_data */
        unsigned int nameOffset; /* of the name, from m_strings */
    };

    /* data is the whole file, complete and valid. The object borrows it: it must be writable,
     * aligned to a word and outlive the object and every pointer into the data. Its pointers are
     * converted in place, so a file must be passed only once, and the addresses must fit in 32
     * bits. */
    RelocatableFile(void *data);
    ~RelocatableFile();

    /* Returns the part of the data with this name, or null when there is none (name and behaviour
     * inferred; a member function in the North American Xbox release, at 0x30EB10). */
    void *Find(const char *name) const;

    /* The destructor deletes the five arrays below. The constructor clears it, because the arrays
     * are parts of the file; nothing sets it. */
    /* 0x00 */ bool m_ownsArrays;
    /* 0x01 */ bool m_nativeOrder; /* the file has the byte order of the machine */
    /* 0x04 */ unsigned int m_dataSize;
    /* 0x08 */ unsigned int m_relocationSize;
    /* 0x0C */ unsigned int m_nameCount;
    /* 0x10 */ unsigned int field_0x10; /* the number of entries at field_0x20, 0 in every file */
    /* 0x14 */ void *m_data;            /* its type depends on the file */
    /* 0x18 */ unsigned char *m_relocations;
    /* 0x1C */ Name *m_names;
    /* 0x20 */ unsigned char *field_0x20; /* a second list, eight bytes per entry; use unknown */
    /* 0x24 */ char *m_strings;

  private:
    /* Copying has not been recovered, and a member-wise copy of an object that owns its arrays
     * would delete them twice (declared only, as in C++03). */
    RelocatableFile(const RelocatableFile &);
    RelocatableFile &operator=(const RelocatableFile &);
};
CHECK_SIZEOF(RelocatableFile::Name, 0x8);
CHECK_SIZEOF(RelocatableFile, 0x28);
CHECK_OFFSETOF(RelocatableFile, m_ownsArrays, 0x0);
CHECK_OFFSETOF(RelocatableFile, m_data, 0x14);
CHECK_OFFSETOF(RelocatableFile, m_relocations, 0x18);
CHECK_OFFSETOF(RelocatableFile, m_names, 0x1C);
CHECK_OFFSETOF(RelocatableFile, field_0x20, 0x20);
CHECK_OFFSETOF(RelocatableFile, m_strings, 0x24);

#endif
