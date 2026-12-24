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
static RwInt32 StrICmp(const RwChar *s1, const RwChar *s2) {
    if (s1 != NULL && s2 != NULL) {
        RwChar c1;
        RwChar c2;

        do {
            c1 = *s1;
            c2 = *s2;
            if (c1 >= 'A' && c1 <= 'Z') {
                c1 += 'a' - 'A';
            }
            if (c2 >= 'A' && c2 <= 'Z') {
                c2 += 'a' - 'A';
            }
            if (c1 != c2) {
                return c1 - c2;
            }
            s1++;
            s2++;
        } while (c1 != '\0' && c2 != '\0');

        if (c1 != c2) {
            return c1 - c2;
        }
    }
    return 0;
}

/* Converts a string's letters to upper case */
static RwChar *StrUpr(RwChar *s) {
    if (s != NULL) {
        RwChar *p = s;

        while (*p != '\0') {
            RwChar c = *p;

            if (c >= 'a' && c <= 'z') {
                *p = c - ('a' - 'A');
            }
            p++;
        }
    }
    return s;
}

/* Converts a string's letters to lower case */
static RwChar *StrLwr(RwChar *s) {
    if (s != NULL) {
        RwChar *p = s;

        while (*p != '\0') {
            RwChar c = *p;

            if (c >= 'A' && c <= 'Z') {
                *p = c + ('a' - 'A');
            }
            p++;
        }
    }
    return s;
}

/* A pointer to characters that are constant for one user and not for the other */
typedef union RwPtrChar {
    RwChar *ptrChar;
    const RwChar *constptrChar;
} RwPtrChar;

/* The first occurrence of a character in a string, or NULL */
static RwChar *StrChr(const RwChar *s, RwInt32 c) {
    RwPtrChar result;
    RwChar match = (RwChar)c;
    RwChar ch;

    result.constptrChar = NULL;
    do {
        ch = *s;
        if (ch == match) {
            result.constptrChar = s;
            break;
        }
        s++;
    } while (ch != '\0');
    return result.ptrChar;
}

/* The last occurrence of a character in a string, or NULL */
static RwChar *StrRChr(const RwChar *s, RwInt32 c) {
    RwPtrChar result;
    RwChar match = (RwChar)c;
    RwChar ch;

    result.constptrChar = NULL;
    do {
        ch = *s;
        if (ch == match) {
            result.constptrChar = s;
        }
        s++;
    } while (ch != '\0');
    return result.ptrChar;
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
    RwUInt32 stringSize;

    if (string == NULL) {
        string = nullString;
    }
    stringSize = _rwStringStreamGetSize(string);
    if (!_rwStreamWriteVersionedChunkHeader(stream, rwID_STRING, stringSize, RW_STREAM_VERSION,
                                            RW_STREAM_BUILD)) {
        return NULL;
    }
    if (RwStreamWrite(stream, string, stringSize)) {
        return string;
    }
    return NULL;
}

/* Reads the characters of a string chunk into nativeString, or into a new string when it is NULL */
static RwChar *StringStreamRead(RwChar *nativeString, RwStream *stream, RwUInt32 length) {
    RwChar multiByteString[rwSTRINGREADCHUNK];
    RwChar *baseString;

    if (nativeString == NULL) {
        nativeString = RwMalloc(length * sizeof(RwChar), rwMEMHINTDUR_EVENT | rwID_STRING);
        if (nativeString == NULL) {
            RWERRORCORE((E_RW_NOMEM, length * sizeof(RwChar)));
            return NULL;
        }
    }
    baseString = nativeString;
    while (length != 0) {
        RwUInt32 bytesToRead = (length > rwSTRINGREADCHUNK) ? rwSTRINGREADCHUNK : length;
        RwUInt32 i;

        if (bytesToRead != RwStreamRead(stream, multiByteString, bytesToRead)) {
            return NULL;
        }
        length -= bytesToRead;
        for (i = 0; i < bytesToRead; i++) {
            baseString[i] = multiByteString[i];
        }
        baseString += bytesToRead;
    }
    return nativeString;
}

/* Reads a Unicode string chunk's characters into nativeString, keeping the low byte of each, or
 * into a new string when it is NULL */
static RwChar *UnicodeStringStreamRead(RwChar *nativeString, RwStream *stream, RwUInt32 length) {
    RwUInt16 uniCodeString[rwUNICODESTRINGREADCHUNK / sizeof(RwUInt16)];
    RwChar *baseString;
    RwBool mallocced = FALSE;

    if (nativeString == NULL) {
        nativeString = RwMalloc(length, rwMEMHINTDUR_EVENT | rwID_STRING);
        if (nativeString == NULL) {
            RWERRORCORE((E_RW_NOMEM, length));
            return NULL;
        }
        mallocced = TRUE;
    }
    baseString = nativeString;
    while (length != 0) {
        RwUInt32 bytesToRead =
            (length > rwUNICODESTRINGREADCHUNK) ? rwUNICODESTRINGREADCHUNK : length;
        RwUInt32 i;
        RwUInt32 CharCount;

        if (bytesToRead != RwStreamRead(stream, uniCodeString, bytesToRead)) {
            if (mallocced) {
                RwFree(nativeString);
            }
            return NULL;
        }
        length -= bytesToRead;
        CharCount = bytesToRead / sizeof(RwUInt16);
        for (i = 0; i < CharCount; i++) {
            baseString[i] = (RwChar)uniCodeString[i];
        }
        baseString += CharCount;
    }
    return nativeString;
}

/* Finds the next string chunk and reads it into string, or into a new string when it is NULL;
 * other chunks before it are skipped */
RwChar *_rwStringStreamFindAndRead(RwChar *string, RwStream *stream) {
    RwUInt32 type;
    RwUInt32 length;
    RwUInt32 version;
    RwBool valid;

    while (_rwStreamReadChunkHeader(stream, &type, &length, &version, NULL)) {
        valid = version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION;
        if (!valid) {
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
