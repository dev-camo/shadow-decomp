#ifndef _STDDEF_H_
#define _STDDEF_H_

#define offsetof(type, member) ((size_t)&(((type *)0)->member))

/* unsigned long, the type of MWCC's sizeof. The code depends on it where a value converted to
 * size_t meets one of sizeof's type: RenderWare's _rwStringStreamFindAndRead converts a string's
 * length once for the size it allocates and for a product with sizeof. */
typedef unsigned long size_t;

#ifndef NULL
#define NULL 0L
#endif

#endif
