/* A RenderWare file path test. */
#include "rw/rwcore.h"

/* Whether a path is absolute: it starts with a drive letter and a colon, or with a backslash */
RwBool _rwpathisabsolute(const RwChar *path) {
    if (path[1] == ':' &&
        ((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z'))) {
        return TRUE;
    }
    return path[0] == '\\';
}
