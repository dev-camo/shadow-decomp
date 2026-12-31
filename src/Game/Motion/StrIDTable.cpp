/* The string tables of the motion library: USA (GUPE8P) links them between MotionLib and
 * MotionByteOrder (0x80420C74), and the PS2 release (SLUS-21261) has them in front of the code of
 * MotionControl (0x17BF00). The original file name is unknown; the names are inferred. */
#include <cstring>

#include "Game/Motion/MotionMemory.h"
#include "Game/Motion/StrIDTable.h"
#include "layout_check.h"

struct StrIDTableEntry {
    /* 0x00 */ unsigned int id;
    /* 0x04 */ char *string;
    /* 0x08 */ unsigned int field_0x08; /* set to 0 */
    /* 0x0C */ int referenceCount;
    /* 0x10 */ StrIDTableEntry *next;
};
CHECK_SIZEOF(StrIDTableEntry, 0x14);

struct StrIDTable {
    /* 0x00 */ StrIDTableEntry *first;
};
CHECK_SIZEOF(StrIDTable, 0x4);

StrIDTable *StrIDTableCreate() {
    StrIDTable *table = static_cast<StrIDTable *>(MotionCalloc(1, sizeof(StrIDTable)));

    if (table) {
        table->first = 0;
    }
    return table;
}

void StrIDTableDestroy(StrIDTable *table) {
    StrIDTableEntry *entry;
    StrIDTableEntry *next;

    if (!table) {
        return;
    }

    entry = table->first;
    while (entry) {
        next = entry->next;
        MotionFree(entry->string);
        MotionFree(entry);
        entry = next;
    }
    MotionFree(table);
}

unsigned int StrIDTableAdd(StrIDTable *table, const char *string) {
    StrIDTableEntry *entry;
    StrIDTableEntry *last = 0;
    unsigned int id;

    if (!table || !string) {
        return 0;
    }

    if (!table->first) {
        entry = table->first =
            static_cast<StrIDTableEntry *>(MotionCalloc(1, sizeof(StrIDTableEntry)));
    } else {
        for (entry = table->first; entry; entry = entry->next) {
            if (std::strcmp(entry->string, string) == 0) {
                entry->referenceCount++;
                return entry->id;
            }
            if (!entry->next) {
                last = entry;
                entry = static_cast<StrIDTableEntry *>(MotionCalloc(1, sizeof(StrIDTableEntry)));
                break;
            }
        }
    }

    if (entry) {
        for (id = 1; id <= 0xFFFFFFFF; id++) {
            StrIDTableEntry *user;

            for (user = table->first; user; user = user->next) {
                if (id == user->id) {
                    break;
                }
            }
            if (!user) {
                break;
            }
        }

        entry->field_0x08 = 0;
        entry->string = static_cast<char *>(MotionCalloc(1, std::strlen(string) + 1));
        entry->next = 0;
        entry->referenceCount = 1;
        std::strcpy(entry->string, string);
        entry->id = id;
        if (last) {
            last->next = entry;
        }
        return entry->id;
    }
    return 0;
}

unsigned int StrIDTableAddPair(StrIDTable *table, const char *string, unsigned int id) {
    StrIDTableEntry *entry;
    StrIDTableEntry *last = 0;

    if (!table || !string) {
        return 0;
    }

    if (!table->first) {
        entry = table->first =
            static_cast<StrIDTableEntry *>(MotionCalloc(1, sizeof(StrIDTableEntry)));
    } else {
        for (entry = table->first; entry; entry = entry->next) {
            if (std::strcmp(entry->string, string) == 0 && entry->id == id) {
                entry->referenceCount++;
                return entry->id;
            }
            if (!entry->next) {
                last = entry;
                entry = static_cast<StrIDTableEntry *>(MotionCalloc(1, sizeof(StrIDTableEntry)));
                break;
            }
        }
    }

    if (entry) {
        entry->field_0x08 = 0;
        entry->string = static_cast<char *>(MotionCalloc(1, std::strlen(string) + 1));
        entry->next = 0;
        std::strcpy(entry->string, string);
        entry->id = id;
        entry->referenceCount = 1;
        if (last) {
            last->next = entry;
        }
        return entry->id;
    }
    return 0;
}

void StrIDTableRemovePair(StrIDTable *table, const char *string, unsigned int id) {
    StrIDTableEntry *entry;
    StrIDTableEntry *previous = 0;

    if (!table || !string) {
        return;
    }

    for (entry = table->first; entry; entry = entry->next) {
        if (std::strcmp(entry->string, string) == 0 && entry->id == id) {
            if (--entry->referenceCount == 0) {
                if (previous) {
                    previous->next = entry->next;
                } else {
                    table->first = entry->next;
                }
                MotionFree(entry->string);
                MotionFree(entry);
            }
            break;
        }
        previous = entry;
    }
}

unsigned int StrIDTableFindId(StrIDTable *table, const char *string) {
    StrIDTableEntry *entry;

    if (!table || !string) {
        return 0;
    }

    for (entry = table->first; entry; entry = entry->next) {
        if (std::strcmp(entry->string, string) == 0) {
            return entry->id;
        }
    }
    return 0;
}
