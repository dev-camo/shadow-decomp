/* Runtime allocation operators. Zero-size allocations request four bytes. */
#include <new>
#include <alloc.h>

/* Allocation-failure callback (inferred name). */
void (*g_newHandler)();

void *operator new(unsigned long size) {
    void *ptr;
    if (size == 0) {
        size = 4;
    }
    for (;;) {
        ptr = malloc(size);
        if (ptr != 0) {
            break;
        }
        if (g_newHandler != 0) {
            g_newHandler();
        } else {
            throw std::bad_alloc();
        }
    }
    return ptr;
}

void operator delete(void *ptr) throw() {
    if (ptr != 0) {
        free(ptr);
    }
}

void *operator new[](unsigned long size) {
    return operator new(size);
}

void operator delete[](void *ptr) throw() {
    operator delete(ptr);
}
