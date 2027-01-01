/* On the Mac: jsx IN OUT, or with no words its own checks */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "../src/app.h"
void *mem(void *p, unsigned long n) { if (!n) { free(p); return 0; } return realloc(p, n); }
static char *flat(const char *s)        /* without #line, and without spaces outside of strings */
{
	static char two[2][20000]; static int k; char *b = two[k++ & 1]; int n = 0, in = 0;
	while (*s) {
		if (!in && *s == '\n' && !strncmp(s, "\n#line", 6)) { s = strchr(s + 1, '\n'); continue; }
		if (in && *s == '\\') { b[n++] = *s++; b[n++] = *s++; continue; }
		if (*s == '"') in = !in;
		if (in || (*s != ' ' && *s != '\n' && *s != '\t')) b[n++] = *s;
		s++;
	}
	b[n] = 0; return b;
}
static void want(const char *in, const char *out)
{
	char a[9000], e[300], *r; snprintf(a, sizeof a, "//react98.h\n%s", in); r = jsx(a, (int)strlen(a), e);
	if (!r || strcmp(flat(r) + 11, flat(out))) { printf("IN   %s\nGOT  %s\nWANT %s\n%s\n", in, r ? flat(r) + 11 : "(none)", out, e); exit(1); } free(r);
}
static void plain(const char *in) { char a[9000], e[300], *r; snprintf(a, sizeof a, "//react98.h\n%s", in); r = jsx(a, (int)strlen(a), e); if (r || e[0]) { printf("PLAIN %s\n%s\n%s\n", in, r ? r : "", e); exit(1); } }
static void bad(const char *in, const char *part) { char a[9000], e[300], *r; snprintf(a, sizeof a, "//react98.h\n%s", in); r = jsx(a, (int)strlen(a), e); if (r || !strstr(e, part)) { printf("BAD %s\n%s\n%s\n", in, r ? r : "", e); exit(1); } }
int main(int n, char **v)
{
	if (n > 2) { static char b[300000]; char e[300], *r; FILE *f = fopen(v[1], "rb"); int k = (int)fread(b, 1, sizeof b - 1, f); fclose(f); r = jsx(b, k, e); if (!r) { puts(e[0] ? e : "no JSX"); return 1; } f = fopen(v[2], "wb"); fputs(r, f); fclose(f); return 0; }
	want("<Text>Hi, {name}!  You are {age} now</Text>", "{ Text(\"Hi, %s! You are %s now\", r98_str(name), r98_str(age)); }");
	want("<Text>\n  one\n  two {x}\n</Text>", "{ Text(\"one two %s\", r98_str(x)); }");
	want("<Text>100% \"ok\" a\\b &lt;b&gt; it's</Text>", "{ Text(\"100%% \\\"ok\\\" a\\\\b <b> it's\"); }");
	want("<Button onClick={() => (*n)++}>More</Button>", "{ if (Button(\"More\")) { (*n)++;} }");
	want("<Button onClick={reset}>X</Button>", "{ if (Button(\"X\")) {reset();} }");
	want("<Button onClick={() => { a = \"}\"; b(); }} disabled={!x}>X</Button>", "{ Disabled(!x); if (Button(\"X\")) { { a = \"}\"; b(); };} }");
	want("<Column><Row gap={2}><Space/></Row></Column>", "{ Column { { Gap(2); Row { { Space(); }} }} }");
	want("return (\n <Row>\n  hello\n </Row>\n);", "{ { Row { Text(\"hello\");} } return; }");
	want("if (!x) return <Text>It's</Text>; y();", "if (!x) { { Text(\"It's\"); } return; } y();");
	want("<Row>{n > 5 && <Text>It's big: {n}</Text>}</Row>", "{ Row { if (n > 5) { { Text(\"It's big: %s\", r98_str(n)); }}} }");
	want("<Row>{a && b && (<Text>x</Text>)}</Row>", "{ Row { if (a && b) { { Text(\"x\"); }}} }");
	want("<Row>{a ? <Text>a: b?</Text> : <Line/>}</Row>", "{ Row { if (a) { { Text(\"a: b?\"); }} else { { Line(); }}} }");
	want("<Row>{a ? <Line/> : null}</Row>", "{ Row { if (a) { { Line(); }} else {}} }");
	want("<Row>{a ? \"yes\" : \"no\"}</Row>", "{ Row { Text(\"%s\", r98_str(a ? \"yes\" : \"no\"));} }");
	want("<Row>{for (i = 0; i < n; i++) <Item key={t[i].id} task={&t[i]} />}</Row>", "{ Row { { for (i = 0; i < n; i++) { Each(t[i].id) { Item(&t[i]); } } }} }");
	want("<Row>{/* no */}</Row>", "{ Row {} }");
	want("struct CardProps{int a;}; <Card name=\"x\" wide />", "struct CardProps{int a;}; { Card((CardProps){ .name = \"x\", .wide = 1 }); }");
	want("<Input bind={buf} onEnter={add(buf)} />", "{ int r98_e = Input((buf), sizeof (buf)); if (r98_e == ENTER) { add(buf);} if (r98_e == CHANGED) {} }");
	want("<Checkbox bind={t->done}>{t->text}</Checkbox>", "{ if (Checkbox(fmt(\"%s\", r98_str(t->text)), &(t->done))) {} }");
	want("<Radio bind={*show} value={1}>All</Radio>", "{ if (Radio(fmt(\"All\"), &(*show), (1))) {} }");
	want("<Group title=\"A (b)\"><><Line/></></Group>", "{ Group(fmt(\"%s\", r98_str(\"A (b)\"))) { { { { Line(); }} }} }");
	want("<Select items={names} bind={k}/>", "{ if (Select((names), sizeof (names) / sizeof(char *), &(k))) {} }");
	want("<Canvas width={10} height={20} draw={d} />", "{ Width(10); Height(20); if (Canvas(0, 0, (d), 0)) {} }");
	want("x = a < b; <Text bold>q</Text>", "x = a < b; { if (1) Bold(); Text(\"q\"); }");
	want("// the row\n<Row/>", "// the row { Row {} }");
	want("return ( /* a */ // b\n <Line/> );", "{ { Line(); } return; }");
	want("<Row justify=\"space-between\" align={x ? \"end\" : \"start\"} wrap gap={4}/>", "{ Gap(4); Justify(\"space-between\"); Align(x ? \"end\" : \"start\"); Wrap(1); Row { } }");
	want("<Input bind={b} shrink={0}/>", "{ Shrink(0); int r98_e = Input((b), sizeof (b)); if (r98_e == ENTER) {} if (r98_e == CHANGED) {} }");
	bad("<Row justify=\"middle\"/>", "between"); bad("<Row align/>", "stretch"); bad("<Row align=\"between\"/>", "stretch"); bad("<Button wrap>a</Button>", "wrap"); bad("<Row justify=\"\"/>", "center");
	want("<Row>Name <Input bind={b}/></Row>", "{ Row { Text(\"Name\"); { int r98_e = Input((b), sizeof (b)); if (r98_e == ENTER) {} if (r98_e == CHANGED) {} } } }");
	want("<Text>{\"50% off\"}</Text>", "{ Text(\"50%% off\"); }");
	want("<Text>{\"a\\\"b\"} {n}</Text>", "{ Text(\"a\\\"b %s\", r98_str(n)); }");
	plain("if (a <B && c> d) x = (y) <MAX; for (i = 0; i <N; i++) ;"); plain("char *s = \"<Row>\"; // <Row>\n/* <Row/> */"); plain("#include <Windows.h>");
	bad("<Row><Text>a</Row>", "prog.c:2: error"); bad("\n\n<Row>", "prog.c:4:"); bad("<Row colour={1}/>", "colour"); bad("<Row><b>x</b></Row>", "с большой"); bad("<Button onClick=5>x</Button>", "скобках"); bad("<Text>a<Line/></Text>", "только слова"); bad("<Checkbox>a</Checkbox>", "bind");
	{       /* any piece cut out of a real program must not hang or crash */
		FILE *f = fopen("examples/todo.c", "rb"); static char b[20000], e[300]; int k = (int)fread(b, 1, sizeof b, f), i, j; fclose(f);
		for (i = 0; i < k; i += 7) { char *c = malloc(k + 1), *r; memcpy(c, b, i); c[i] = 0; r = jsx(c, i, e); free(r); free(c); }
		for (i = 0; i < k; i += 3) for (j = 0; j < 4; j++) { char *c = malloc(k), *r; memcpy(c, b, k); c[i] = "<}\"{"[j]; r = jsx(c, k, e); free(r); free(c); }
	}
	puts("jsx: all tests passed");
	return 0;
}
