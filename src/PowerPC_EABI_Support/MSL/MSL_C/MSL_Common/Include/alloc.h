#ifndef _MSL_COMMON_ALLOC_H
#define _MSL_COMMON_ALLOC_H

#ifdef __cplusplus
extern "C" {
#endif

void free(void *ptr);
void *malloc(unsigned long size);
void *calloc(unsigned long count, unsigned long size);

#ifdef __cplusplus
}
#endif

#endif /* _MSL_COMMON_ALLOC_H */
