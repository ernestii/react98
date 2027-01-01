/* What jsx.c needs: a string that grows, and its own declaration.
   In Code 98, where jsx.c comes from, app.h has much more in it.  MIT, see LICENSE. */
#ifndef APP_H
#define APP_H
#include <string.h>

typedef struct { char *p; int n, cap; } Str;
void *mem(void *p, unsigned long size);         /* realloc; size 0 frees */
void str_add(Str *s, const char *d, int n);
void str_adds(Str *s, const char *d);
void str_num(Str *s, int v);
void str_free(Str *s);

/* Plain C, to be freed with mem(p, 0).  0: nothing to translate, or an error, then it is in error (room for 300) */
char *jsx(const char *source, int n, char *error);
#endif
