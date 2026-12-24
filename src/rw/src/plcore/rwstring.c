/* RenderWare strings: the engine's string functions and string stream chunks. */
#include "rw/rwcore.h"
#include <stdio.h>
#include <string.h>

/* The bytes a string chunk is read in at a time */
#define rwSTRINGREADCHUNK 64
#define rwUNICODESTRINGREADCHUNK 128

/* The string a NULL string is written as */
static const RwChar nullString[] = "";

/* Compares strings ignoring the case of letters */
static RwInt32 StrICmp(const RwChar *string1, const RwChar *string2) {
    if (string1 != NULL && string2 != NULL) {
        RwChar c1;
        RwChar c2;

        do {
            c1 = *string1;
            c2 = *string2;
            if (c1 >= 'A' && c1 <= 'Z') {
                c1 += 'a' - 'A';
            }
            if (c2 >= 'A' && c2 <= 'Z') {
                c2 += 'a' - 'A';
            }
            if (c1 != c2) {
                return c1 - c2;
            }
            string1++;
            string2++;
        } while (c1 != '\0' && c2 != '\0');

        if (c1 != c2) {
            return c1 - c2;
        }
    }
    return 0;
}

/* Converts a string's letters to upper case */
static RwChar *StrUpr(RwChar *string) {
    if (string != NULL) {
        RwChar ch;
        RwChar *c = string;

        while ((ch = *c) != '\0') {
            if (ch >= 'a' && ch <= 'z') {
                *c = ch - ('a' - 'A');
            }
            c++;
        }
    }
    return string;
}

/* Converts a string's letters to lower case */
static RwChar *StrLwr(RwChar *string) {
    if (string != NULL) {
        RwChar ch;
        RwChar *c = string;

        while ((ch = *c) != '\0') {
            if (ch >= 'A' && ch <= 'Z') {
                *c = ch + ('a' - 'A');
            }
            c++;
        }
    }
    return string;
}

/* The first occurrence of a character in a string, or NULL */
static RwChar *StrChr(const RwChar *string, RwInt32 findThis) {
    const RwChar *found = NULL;
    RwChar c = (RwChar)findThis;
    RwChar ch;

    do {
        ch = *string;
        if (ch == c) {
            found = string;
            break;
        }
        string++;
    } while (ch != '\0');
    return (RwChar *)found;
}

/* The last occurrence of a character in a string, or NULL */
static RwChar *StrRChr(const RwChar *string, RwInt32 findThis) {
    const RwChar *found = NULL;
    RwChar c = (RwChar)findThis;
    RwChar ch;

    do {
        ch = *string;
        if (ch == c) {
            found = string;
        }
        string++;
    } while (ch != '\0');
    return (RwChar *)found;
}

/* Sets the engine's string functions: the C library's, with the engine's own case-insensitive
 * comparison, case conversion and character searches */
RwBool _rwStringOpen(void) {
    RwEngineInstance->stringFuncs.vecSprintf = sprintf;
    RwEngineInstance->stringFuncs.vecVsprintf = vsprintf;
    RwEngineInstance->stringFuncs.vecStrcpy = strcpy;
    RwEngineInstance->stringFuncs.vecStrncpy = strncpy;
    RwEngineInstance->stringFuncs.vecStrcat = strcat;
    RwEngineInstance->stringFuncs.vecStrncat = strncat;
    RwEngineInstance->stringFuncs.vecStrrchr = StrRChr;
    RwEngineInstance->stringFuncs.vecStrchr = StrChr;
    RwEngineInstance->stringFuncs.vecStrstr = strstr;
    RwEngineInstance->stringFuncs.vecStrcmp = strcmp;
    RwEngineInstance->stringFuncs.vecStrncmp = strncmp;
    RwEngineInstance->stringFuncs.vecStricmp = StrICmp;
    RwEngineInstance->stringFuncs.vecStrlen = strlen;
    RwEngineInstance->stringFuncs.vecStrupr = StrUpr;
    RwEngineInstance->stringFuncs.vecStrlwr = StrLwr;
    RwEngineInstance->stringFuncs.vecStrtok = strtok;
    RwEngineInstance->stringFuncs.vecSscanf = sscanf;
    return TRUE;
}

void _rwStringClose(void) {}

/* The size of a string's chunk data: the string and its terminator, padded to 4 bytes */
RwUInt32 _rwStringStreamGetSize(const RwChar *string) {
    if (string == NULL) {
        string = nullString;
    }
    return (rwstrlen(string) + 4) & ~3;
}

/* Writes a string chunk */
const RwChar *_rwStringStreamWrite(const RwChar *string, RwStream *stream) {
    RwUInt32 size;

    if (string == NULL) {
        string = nullString;
    }
    size = _rwStringStreamGetSize(string);
    if (!_rwStreamWriteVersionedChunkHeader(stream, rwID_STRING, size, RW_STREAM_VERSION,
                                            RW_STREAM_BUILD)) {
        return NULL;
    }
    if (RwStreamWrite(stream, string, size)) {
        return string;
    }
    return NULL;
}

/* Reads the characters of a string chunk into string, or into a new string when it is NULL */
static inline RwChar *StringStreamRead(RwChar *string, RwStream *stream, RwUInt32 length) {
    RwChar buffer[rwSTRINGREADCHUNK];
    RwChar *dst;

    if (string == NULL) {
        string = RwMalloc(length * sizeof(RwChar), rwMEMHINTDUR_EVENT | rwID_STRING);
        if (string == NULL) {
            RWERRORCORE((E_RW_NOMEM, length * sizeof(RwChar)));
            return NULL;
        }
    }
    dst = string;
    while (length != 0) {
        RwUInt32 chunk = (length > rwSTRINGREADCHUNK) ? rwSTRINGREADCHUNK : length;
        RwUInt32 i;

        if (chunk != RwStreamRead(stream, buffer, chunk)) {
            return NULL;
        }
        length -= chunk;
        for (i = 0; i < chunk; i++) {
            dst[i] = buffer[i];
        }
        dst += chunk;
    }
    return string;
}

/* Reads a Unicode string chunk's characters into string, keeping the low byte of each, or into a
 * new string when it is NULL */
static inline RwChar *UnicodeStringStreamRead(RwChar *string, RwStream *stream, RwUInt32 length) {
    RwUInt16 buffer[rwUNICODESTRINGREADCHUNK / sizeof(RwUInt16)];
    RwChar *dst;
    RwBool allocated = FALSE;

    if (string == NULL) {
        string = RwMalloc(length, rwMEMHINTDUR_EVENT | rwID_STRING);
        if (string == NULL) {
            RWERRORCORE((E_RW_NOMEM, length));
            return NULL;
        }
        allocated = TRUE;
    }
    dst = string;
    while (length != 0) {
        RwUInt32 chunk = (length > rwUNICODESTRINGREADCHUNK) ? rwUNICODESTRINGREADCHUNK : length;
        RwUInt32 i;
        RwUInt32 numChars;

        if (chunk != RwStreamRead(stream, buffer, chunk)) {
            if (allocated) {
                RwFree(string);
            }
            return NULL;
        }
        length -= chunk;
        numChars = chunk / sizeof(RwUInt16);
        for (i = 0; i < numChars; i++) {
            dst[i] = (RwChar)buffer[i];
        }
        dst += numChars;
    }
    return string;
}

/* Finds the next string chunk and reads it into string, or into a new string when it is NULL;
 * other chunks before it are skipped */
RwChar *_rwStringStreamFindAndRead(RwChar *string, RwStream *stream) {
    RwUInt32 type;
    RwUInt32 length;
    RwUInt32 version;

    while (_rwStreamReadChunkHeader(stream, &type, &length, &version, NULL)) {
        const RwBool versionOK = version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION;

        if (!versionOK) {
            RWERRORCORE((E_RW_BADVERSION));
            return NULL;
        }
        if (type == rwID_STRING) {
            return StringStreamRead(string, stream, length);
        }
        if (type == rwID_UNICODESTRING) {
            return UnicodeStringStreamRead(string, stream, length);
        }
        if (!RwStreamSkip(stream, length)) {
            return NULL;
        }
    }
    return NULL;
}
