/* A string that grows.  MIT, see LICENSE. */
#include "app.h"

void str_add(Str *s, const char *d, int n)
{
	if (s->n + n + 1 > s->cap) { s->cap = (s->n + n + 1) * 3 / 2 + 256; s->p = mem(s->p, s->cap); }
	memcpy(s->p + s->n, d, n);
	s->n += n;
	s->p[s->n] = 0;
}
void str_adds(Str *s, const char *d) { str_add(s, d, (int)strlen(d)); }
void str_free(Str *s) { if (s->p) mem(s->p, 0); s->p = 0; s->n = s->cap = 0; }
void str_num(Str *s, int v)
{
	char b[12];
	int i = 12, m = v < 0;
	if (m) v = -v;
	do b[--i] = (char)('0' + v % 10); while (v /= 10);
	if (m) b[--i] = '-';
	str_add(s, b + i, 12 - i);
}
