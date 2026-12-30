/* String functions outside the C standard */
#include <extras.h>
#include <cctype>

/* Converts string to upper case in place and returns it. The name is inferred: the North American
 * Xbox release calls this function of its C library (0x398F67) at the same five places. */
char *strupr(char *string) {
    char *cursor = string;

    while (*cursor) {
        *cursor = toupper(*cursor);
        ++cursor;
    }
    return string;
}
