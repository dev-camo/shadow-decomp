/* The tables of strings with ids (the original file name is unknown; the names are inferred). */
#include <cstring>

#include "Game/fn_804110EC_allocator_hooks.h"
#include "Game/StrIDTable.h"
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

    if (table != 0) {
        table->first = 0;
    }
    return table;
}

void StrIDTableDestroy(StrIDTable *table) {
    StrIDTableEntry *entry;
    StrIDTableEntry *next;

    if (table == 0) {
        return;
    }

    entry = table->first;
    while (entry != 0) {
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

    if (table == 0 || string == 0) {
        return 0;
    }

    if (table->first == 0) {
        entry = table->first =
            static_cast<StrIDTableEntry *>(MotionCalloc(1, sizeof(StrIDTableEntry)));
    } else {
        for (entry = table->first; entry != 0; entry = entry->next) {
            if (std::strcmp(entry->string, string) == 0) {
                entry->referenceCount++;
                return entry->id;
            }
            if (entry->next == 0) {
                last = entry;
                entry = static_cast<StrIDTableEntry *>(MotionCalloc(1, sizeof(StrIDTableEntry)));
                break;
            }
        }
    }

    if (entry != 0) {
        for (id = 1; id <= 0xFFFFFFFF; id++) {
            StrIDTableEntry *user;

            for (user = table->first; user != 0; user = user->next) {
                if (id == user->id) {
                    break;
                }
            }
            if (user == 0) {
                break;
            }
        }

        entry->field_0x08 = 0;
        entry->string = static_cast<char *>(MotionCalloc(1, std::strlen(string) + 1));
        entry->next = 0;
        entry->referenceCount = 1;
        std::strcpy(entry->string, string);
        entry->id = id;
        if (last != 0) {
            last->next = entry;
        }
        return entry->id;
    }
    return 0;
}

unsigned int StrIDTableAddPair(StrIDTable *table, const char *string, unsigned int id) {
    StrIDTableEntry *entry;
    StrIDTableEntry *last = 0;

    if (table == 0 || string == 0) {
        return 0;
    }

    if (table->first == 0) {
        entry = table->first =
            static_cast<StrIDTableEntry *>(MotionCalloc(1, sizeof(StrIDTableEntry)));
    } else {
        for (entry = table->first; entry != 0; entry = entry->next) {
            if (std::strcmp(entry->string, string) == 0 && entry->id == id) {
                entry->referenceCount++;
                return entry->id;
            }
            if (entry->next == 0) {
                last = entry;
                entry = static_cast<StrIDTableEntry *>(MotionCalloc(1, sizeof(StrIDTableEntry)));
                break;
            }
        }
    }

    if (entry != 0) {
        entry->field_0x08 = 0;
        entry->string = static_cast<char *>(MotionCalloc(1, std::strlen(string) + 1));
        entry->next = 0;
        std::strcpy(entry->string, string);
        entry->id = id;
        entry->referenceCount = 1;
        if (last != 0) {
            last->next = entry;
        }
        return entry->id;
    }
    return 0;
}

void StrIDTableRemovePair(StrIDTable *table, const char *string, unsigned int id) {
    StrIDTableEntry *entry;
    StrIDTableEntry *previous = 0;

    if (table == 0 || string == 0) {
        return;
    }

    for (entry = table->first; entry != 0; entry = entry->next) {
        if (std::strcmp(entry->string, string) == 0 && entry->id == id) {
            if (--entry->referenceCount == 0) {
                if (previous != 0) {
                    previous->next = entry->next;
                } else {
                    table->first = entry->next;
                }
                MotionFree(entry->string);
                MotionFree(entry);
            }
            return;
        }
        previous = entry;
    }
}

unsigned int StrIDTableFindId(StrIDTable *table, const char *string) {
    StrIDTableEntry *entry;

    if (table == 0 || string == 0) {
        return 0;
    }

    for (entry = table->first; entry != 0; entry = entry->next) {
        if (std::strcmp(entry->string, string) == 0) {
            return entry->id;
        }
    }
    return 0;
}
