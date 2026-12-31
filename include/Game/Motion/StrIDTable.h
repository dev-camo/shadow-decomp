#ifndef GAME_MOTION_STRIDTABLE_H
#define GAME_MOTION_STRIDTABLE_H

/* A table of strings with an id for each (StrIDTable.cpp). The motion library, which this file is
 * part of, has one for the names of the bones of all models and one for the names of their nodes.
 * An entry counts how often it was added.
 *
 * All names here are inferred. The words "StrIDTable" and "pair" are the library's own: the North
 * American Xbox release also has tables of a fixed size, with the messages of the functions
 * stAddtoStrIDTable_02 (0x3792A0) and stAddPairtoStrIDTable_02 (0x3794C0). */
struct StrIDTable;

extern "C" {

StrIDTable *StrIDTableCreate();
void StrIDTableDestroy(StrIDTable *table);

/* Adds a string with the first free id, or counts it once more if the table has it. Returns its id,
 * or 0 for a null pointer or without memory. */
unsigned int StrIDTableAdd(StrIDTable *table, const char *string);
/* The same with a given id. A string can have several ids. */
unsigned int StrIDTableAddPair(StrIDTable *table, const char *string, unsigned int id);
/* Takes back one of the two calls above. */
void StrIDTableRemovePair(StrIDTable *table, const char *string, unsigned int id);

/* Returns the first id of a string, or 0. */
unsigned int StrIDTableFindId(StrIDTable *table, const char *string);
}

#endif
