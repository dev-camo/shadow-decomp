#ifndef _MSL_COMMON_ALLOC_H
#define _MSL_COMMON_ALLOC_H

#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif

void free(void *ptr);
void *malloc(size_t size);
void *calloc(size_t count, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* _MSL_COMMON_ALLOC_H */
