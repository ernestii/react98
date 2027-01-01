/* jsx98 IN.c OUT.c: JSX in, plain C out.  A file without JSX goes through as it is.
   Exit code: 0 done, 1 an error in the JSX (IN.c:LINE: error: ...), 2 a file could not be read or written.
   MIT, see LICENSE. */
#include <stdio.h>
#include <stdlib.h>
#include "app.h"

void *mem(void *p, unsigned long size)
{
	if (!size) { free(p); return 0; }
	if (!(p = realloc(p, size))) { fputs("jsx98: out of memory\n", stderr); exit(2); }
	return p;
}

static int trouble(const char *what, const char *file) { fprintf(stderr, "jsx98: cannot %s %s\n", what, file); return 2; }

int main(int argc, char **argv)
{
	static const char line[] = "\n#line ", name[] = " \"prog.c\"\n";
	char error[300], part[4096], *c, *from, *p, *q;
	Str in = { 0, 0, 0 }, out = { 0, 0, 0 };
	FILE *f;
	int n;

	if (argc != 3) { fputs("usage: jsx98 IN.c OUT.c\n", stderr); return 2; }
	if (!(f = fopen(argv[1], "rb"))) return trouble("read", argv[1]);
	str_adds(&in, "");
	while ((n = (int)fread(part, 1, sizeof part, f)) > 0) str_add(&in, part, n);
	n = ferror(f); fclose(f);
	if (n) return trouble("read", argv[1]);

	c = jsx(in.p, in.n, error);
	if (!c && error[0]) {                           /* it says prog.c, the only file Code 98 has */
		fprintf(stderr, "%s%s\n", argv[1], strncmp(error, "prog.c", 6) ? error : error + 6);
		return 1;
	}
	if (!c) out = in;
	else for (from = c; ; from = q + sizeof name - 1) {
		for (p = from; (p = strstr(p, line)); p = q) {  /* #line 12 "prog.c" */
			for (q = p + sizeof line - 1; *q >= '0' && *q <= '9'; q++) ;
			if (!strncmp(q, name, sizeof name - 1)) break;
		}
		if (!p) { str_adds(&out, from); break; }
		str_add(&out, from, (int)(q - from));
		str_adds(&out, " \"");
		for (p = argv[1]; *p; p++) str_add(&out, *p == '\\' ? "/" : p, 1);
		str_adds(&out, "\"\n");
	}

	if (!(f = fopen(argv[2], "wb"))) return trouble("write", argv[2]);
	n = fwrite(out.p, 1, out.n, f) != (size_t)out.n;
	if (fclose(f) || n) return trouble("write", argv[2]);
	return 0;
}
