#ifndef _MSL_COMMON_EXTRAS_H
#define _MSL_COMMON_EXTRAS_H

#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif

int strnicmp(const char *str1, const char *str2, int n);
int stricmp(const char *str1, const char *str2);
size_t wcslen(const wchar_t *s);
/* Converts string to upper case in place and returns it (original name unknown). */
char *fn_803B1F68(char *string);

#ifdef __cplusplus
}
#endif

#endif /* _MSL_COMMON_EXTRAS_H */
