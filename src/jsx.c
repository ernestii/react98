/* JSX into C.  <Button onClick={() => (*n)++}>More</Button> becomes if (Button("More")) { (*n)++; }
   See kit/react98.h for what the C means.  #line keeps the numbers of the lines as the person wrote them,
   so errors and crashes point at the JSX.

   MIT license, Copyright (c) 2027 Ernest Iliiasov, https://github.com/ernestii/react98 */
#include "app.h"

static const char *S, *E;       /* the whole source */
static Str o;
static char *err; static int failed, dry;

typedef struct { const char *name, *a, *b; int n, kind; } Attr;         /* kind: 0 no value, 1 "string", 2 {code} */
typedef struct { const char *name; int n; Attr at[24]; int ats; } Tag;

static int upper(int c) { return c >= 'A' && c <= 'Z'; }
static int word(int c) { return upper(c) || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }
static int white(int c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
static const char *skip(const char *p, const char *e) { while (p < e && white(*p)) p++; return p; }
static int is(const char *p, int n, const char *w) { return (int)strlen(w) == n && !memcmp(p, w, n); }
static int line_of(const char *p) { int n = 1; const char *q; for (q = S; q < p; q++) if (*q == '\n') n++; return n; }

static void fail(const char *at, const char *what, const char *name, int n)
{
	Str m = { 0, 0, 0 };
	if (failed) return;
	failed = 1;
	str_adds(&m, "prog.c:"); str_num(&m, line_of(at)); str_adds(&m, ": error: JSX: "); str_adds(&m, what);
	if (name) { str_adds(&m, " "); str_add(&m, name, n); }
	strncpy(err, m.p, 299); err[299] = 0;
	str_free(&m);
}
static void mark(const char *p) { if (dry) return; str_adds(&o, "\n#line "); str_num(&o, line_of(p)); str_adds(&o, " \"prog.c\"\n"); }

/* Past a string, a letter in quotes or a comment that starts here; p itself if none does */
static const char *past(const char *p, const char *e)
{
	if (*p == '"' || *p == '\'') { char q = *p++; while (p < e && *p != q && *p != '\n') p += *p == '\\' ? 2 : 1; return p < e ? p + 1 : e; }
	if (*p == '/' && p + 1 < e && p[1] == '/') { while (p < e && *p != '\n') p++; return p; }
	if (*p == '/' && p + 1 < e && p[1] == '*') { p += 2; while (p + 1 < e && !(p[0] == '*' && p[1] == '/')) p++; return p + 2 < e ? p + 2 : e; }
	return p;
}
static int starts(const char *p, const char *e);
static const char *over(const char *p, const char *e);
/* Past spaces and comments */
static const char *blank(const char *p, const char *e)
{
	for (;;) { p = skip(p, e); if (p + 1 < e && *p == '/' && (p[1] == '/' || p[1] == '*')) p = past(p, e); else return p; }
}

/* The bracket that closes the one at p.  Words inside elements may have quotes and brackets of their own. */
static const char *closing(const char *p, const char *e)
{
	int d = 0;
	while (p < e) {
		const char *q = past(p, e);
		if (q > p) { p = q; continue; }
		if (starts(p, e)) { p = over(p, e); continue; }
		if (*p == '{' || *p == '(' || *p == '[') d++;
		else if ((*p == '}' || *p == ')' || *p == ']') && !--d) return p;
		p++;
	}
	return 0;
}

/* Back over spaces and comments */
static const char *back(const char *q)
{
	for (;;) {
		const char *l, *c;
		int nl = 0;
		while (q > S && white(q[-1])) if (*--q == '\n') nl = 1;
		if (q - S >= 4 && q[-1] == '/' && q[-2] == '*') {
			for (c = q - 3; c > S && !(c[-1] == '/' && *c == '*'); c--) ;
			if (c == S) return q;
			q = c - 1; continue;
		}
		if (!nl) return q;
		for (l = q; l > S && l[-1] != '\n'; l--) ;      /* does that line end in a comment? */
		for (c = l; c < q; ) { const char *k = past(c, q); if (k > c) { if (c[0] == '/' && c[1] == '/') break; c = k; } else c++; }
		if (c >= q) return q;
		q = c;
	}
}

/* Is this < the start of an element and not "less than"? */
static int starts(const char *p, const char *e)
{
	const char *q = p, *t = p + 1;
	if (p >= e || *p != '<' || t >= e || (!upper(*t) && *t != '>')) return 0;
	q = back(q);
	if (q > S && (word(q[-1]) || q[-1] == ']')) { const char *w = q; while (w > S && word(w[-1])) w--; if (!is(w, (int)(q - w), "return") && !is(w, (int)(q - w), "else")) return 0; }
	while (t < e && word(*t)) t++;
	if (t >= e) return 0;
	if (*t == '>' || *t == '/') return 1;
	if (!white(*t)) return 0;
	t = skip(t, e);
	return t < e && (word(*t) || *t == '>' || *t == '/' || *t == '{');
}
static int has_jsx(const char *p, const char *e)
{
	while (p < e) { const char *q = past(p, e); if (q > p) { p = q; continue; } if (starts(p, e)) return 1; p++; }
	return 0;
}

static const char *element(const char *p, const char *e);
static void code(const char *p, const char *e);

static const char *over(const char *p, const char *e)   /* past an element, writing nothing */
{
	Str keep = o;
	o.p = 0; o.n = o.cap = 0;
	dry++; p = element(p, e); dry--;
	str_free(&o); o = keep;
	return p;
}

/* An expression goes on one line, without comments: it may stand inside a macro */
static void expr(const char *p, const char *e)
{
	p = skip(p, e);
	while (e > p && white(e[-1])) e--;
	while (p < e) {
		const char *q = past(p, e);
		if (q > p) { if (*p != '/') str_add(&o, p, (int)(q - p)); else str_adds(&o, " "); p = q; continue; }
		if (starts(p, e)) { fail(p, "здесь нужно значение, а не элемент", 0, 0); return; }
		if (*p == '\n' || *p == '\r') str_adds(&o, " "); else str_add(&o, p, 1);
		p++;
	}
}

/* ---- the opening part: name and attributes ---- */

static const char *tag(const char *p, const char *e, Tag *t, int *alone)
{
	const char *at = p++;
	t->name = p; while (p < e && word(*p)) p++; t->n = (int)(p - t->name); t->ats = 0; *alone = 0;
	for (;;) {
		Attr *a;
		p = skip(p, e);
		if (p < e && *p == '/' && p[1] == '*') { p = past(p, e); continue; }
		if (p >= e) { fail(at, "не закончен элемент", t->name, t->n); return e; }
		if (*p == '>') return p + 1;
		if (*p == '/' && p + 1 < e && p[1] == '>') { *alone = 1; return p + 2; }
		if (!word(*p)) { fail(p, "непонятный знак внутри элемента", t->name, t->n); return e; }
		if (t->ats == 24) { fail(p, "слишком много свойств у", t->name, t->n); return e; }
		a = &t->at[t->ats++];
		a->name = p; while (p < e && word(*p)) p++; a->n = (int)(p - a->name);
		a->kind = 0; a->a = a->b = p;
		p = skip(p, e);
		if (p >= e || *p != '=') continue;
		p = skip(p + 1, e);
		if (p < e && *p == '"') { const char *q = past(p, e); a->kind = 1; a->a = p; a->b = q; p = q; }
		else if (p < e && *p == '{') {
			const char *q = closing(p, e);
			if (!q) { fail(p, "не закрыта скобка { у свойства", a->name, a->n); return e; }
			a->kind = 2; a->a = p + 1; a->b = q; p = q + 1;
		} else { fail(p, "значение свойства пишется в \"кавычках\" или в {скобках}:", a->name, a->n); return e; }
	}
}
static Attr *attr(Tag *t, const char *w) { int i; for (i = 0; i < t->ats; i++) if (is(t->at[i].name, t->at[i].n, w)) { Attr *a = &t->at[i]; return a; } return 0; }
static void value(Attr *a) { if (!a->kind) str_adds(&o, "1"); else expr(a->a, a->b); }
static void want(Tag *t, const char *w, const char *otherwise)  /* the value of this property */
{
	Attr *a = attr(t, w);
	if (a) { str_adds(&o, "("); value(a); str_adds(&o, ")"); }
	else if (otherwise) str_adds(&o, otherwise);
	else { Str m = { 0, 0, 0 }; str_adds(&m, "нужно свойство "); str_adds(&m, w); str_adds(&m, "={...} у"); fail(t->name, m.p, t->name, t->n); str_free(&m); }
}

/* onClick={() => x++}, onClick={{ a(); b(); }}, onClick={doIt} */
static void handler(Tag *t, const char *w)
{
	Attr *a = attr(t, w);
	const char *p, *e, *q;
	str_adds(&o, " {");
	if (a && a->kind == 2) {
		p = skip(a->a, a->b); e = a->b;
		while (e > p && white(e[-1])) e--;
		q = p;                                          /* an arrow in front means nothing here */
		if (q < e && *q == '(') { const char *c = closing(q, e); q = c ? skip(c + 1, e) : e; } else { while (q < e && word(*q)) q++; q = skip(q, e); }
		if (q + 1 < e && q[0] == '=' && q[1] == '>') p = skip(q + 2, e);
		for (q = p; q < e && word(*q); q++) ;
		mark(p);
		if (q == e && p < e) { str_add(&o, p, (int)(e - p)); str_adds(&o, "();"); }
		else { code(p, e); str_adds(&o, ";"); }
	}
	str_adds(&o, "}");
}

/* ---- words between tags: a format and its values ---- */

static void letter(Str *f, int c)
{
	char b = (char)c;
	if (c == '%') str_adds(f, "%%"); else if (c == '"') str_adds(f, "\\\""); else if (c == '\\') str_adds(f, "\\\\"); else str_add(f, &b, 1);
}
/* Reads words and {values} up to the next element.  Writes "format", value, value */
static const char *words(const char *p, const char *e, int mixed)
{
	static const struct { const char *w; char c; } ent[] = { { "&lt;", '<' }, { "&gt;", '>' }, { "&amp;", '&' }, { "&quot;", '"' }, { "&nbsp;", ' ' }, { 0, 0 } };
	Str f = { 0, 0, 0 }, args = { 0, 0, 0 }, keep;
	int gap = 0, any = 0, i;
	str_adds(&f, "\"");
	while (p < e && *p != '<') {
		if (*p == '{') {
			const char *q = closing(p, e), *a;
			if (!q) { fail(p, "не закрыта скобка {", 0, 0); break; }
			a = skip(p + 1, q);
			if (a < q && *a == '/' && skip(past(a, q), q) == q) { p = q + 1; continue; }     /* only a comment */
			if (mixed && has_jsx(a, q)) break;
			if (gap == 1 && any) str_adds(&f, " ");
			gap = 0; any = 1;
			if (*a == '"' && skip(past(a, q), q) == q) {    /* {" "} */
				const char *c, *z = past(a, q) - 1;
				for (c = a + 1; c < z; c++) if (*c == '%') str_adds(&f, "%%"); else str_add(&f, c, 1);
			} else {
				str_adds(&f, "%s"); str_adds(&args, ", r98_str(");
				keep = o; o = args; expr(a, q); args = o; o = keep;
				str_adds(&args, ")");
			}
			p = q + 1; continue;
		}
		if (white(*p)) { if (*p == '\n') gap = 2; else if (!gap) gap = 1; p++; continue; }
		if (any && gap) str_adds(&f, " ");              /* as in React: ends of lines are one space */
		gap = 0; any = 1;
		for (i = 0; ent[i].w; i++) if (e - p >= (int)strlen(ent[i].w) && !memcmp(p, ent[i].w, strlen(ent[i].w))) break;
		if (ent[i].w) { letter(&f, ent[i].c); p += strlen(ent[i].w); } else letter(&f, *p++);
	}
	if (any && gap == 1 && p < e && *p == '{') str_adds(&f, " ");
	str_adds(&f, "\"");
	str_add(&o, f.p, f.n); if (args.n) str_add(&o, args.p, args.n);
	str_free(&f); str_free(&args);
	return p;
}

static const char *end_tag(const char *p, const char *e, Tag *t)
{
	const char *q;
	p = skip(p, e);
	if (p + 1 >= e || p[0] != '<' || p[1] != '/') {
		if (p < e && *p == '<') fail(p, "внутри только слова и {значения}, не другие элементы:", t->name, t->n); else fail(t->name, "не закрыт элемент", t->name, t->n);
		return e;
	}
	for (q = p += 2; q < e && word(*q); q++) ;
	if (q - p != t->n || memcmp(p, t->name, t->n)) { fail(p, "закрывается не тот элемент, открыт был", t->n ? t->name : "<>", t->n ? t->n : 2); return e; }
	q = skip(q, e);
	if (q >= e || *q != '>') { fail(p, "не хватает > в конце элемента", t->name, t->n); return e; }
	return q + 1;
}

/* ---- what stands inside a box ---- */

static void branch(const char *p, const char *e)        /* one side of && or ?: */
{
	p = skip(p, e);
	while (e > p && white(e[-1])) e--;
	if (p < e && *p == '(' && closing(p, e) == e - 1) { branch(p + 1, e - 1); return; }
	str_adds(&o, " {");
	if (starts(p, e)) { p = skip(element(p, e), e); if (p < e) fail(p, "после элемента что-то лишнее", 0, 0); }
	else if (!is(p, (int)(e - p), "0") && !is(p, (int)(e - p), "null") && !is(p, (int)(e - p), "NULL")) { str_adds(&o, "Text(\"%s\", r98_str("); expr(p, e); str_adds(&o, "));"); }
	str_adds(&o, "}");
}

static void inner(const char *p, const char *e)         /* { ... } between the tags */
{
	const char *q, *k, *and = 0, *ask = 0, *other = 0;
	int semi = 0, mine = 0;
	while (p < e && (white(*p) || (*p == '/' && past(p, e) > p))) p = white(*p) ? p + 1 : past(p, e);
	while (e > p && white(e[-1])) e--;
	if (p >= e) return;
	mark(p);
	if (starts(p, e)) { branch(p, e); return; }
	for (q = p; q < e && !and && !failed; q++) {
		k = past(q, e);
		if (k > q) { q = k - 1; continue; }
		if (starts(q, e)) { q = over(q, e) - 1; mine = 1; continue; }
		if (*q == '(' || *q == '[' || *q == '{') {
			if (*q == '{') semi = 1;
			if (!(k = closing(q, e))) break;
			if (*q == '(' && starts(skip(q + 1, k), k)) mine = 1;
			q = k;
		} else if (*q == ';') semi = 1;
		else if (*q == '&' && q + 1 < e && q[1] == '&' && !ask) {
			k = skip(q + 2, e); while (k < e && *k == '(') k = skip(k + 1, e);
			if (starts(k, e)) and = q;
			q++;
		} else if (*q == '?' && !ask) ask = q;
		else if (*q == ':' && ask && !other) other = q;
	}
	if (failed) return;
	if (!mine && other && !has_jsx(other, e)) other = 0;    /* an ordinary ?: between values */
	if (and && !semi) { str_adds(&o, "if ("); expr(p, and); str_adds(&o, ")"); branch(and + 2, e); return; }
	if (ask && other && !semi) { str_adds(&o, "if ("); expr(p, ask); str_adds(&o, ")"); branch(ask + 1, other); str_adds(&o, " else"); branch(other + 1, e); return; }
	for (q = p; q < e && word(*q); q++) ;
	if (semi || has_jsx(p, e) || is(p, (int)(q - p), "for") || is(p, (int)(q - p), "if") || is(p, (int)(q - p), "while")) { str_adds(&o, "{ "); code(p, e); str_adds(&o, " }"); return; }
	str_adds(&o, "Text(\"%s\", r98_str("); expr(p, e); str_adds(&o, "));");
}

static const char *children(const char *p, const char *e, Tag *t)
{
	while (!failed) {
		p = skip(p, e);
		if (p >= e || (*p == '<' && p + 1 < e && p[1] == '/')) return end_tag(p, e, t);
		if (*p == '<' && p + 1 < e && (upper(p[1]) || p[1] == '>')) p = element(p, e);          /* after words too: nothing is compared here */
		else if (*p == '<') fail(p, "имена элементов начинаются с большой буквы: <Row>, <Button>", 0, 0);
		else if (*p == '{') {
			const char *q = closing(p, e);
			if (!q) { fail(p, "не закрыта скобка {", 0, 0); break; }
			inner(p + 1, q); p = q + 1;
		} else { mark(p); str_adds(&o, "Text("); p = words(p, e, 1); str_adds(&o, ");"); }
	}
	return e;
}

/* ---- an element ---- */

static int known(Tag *t, const char *list)      /* only these properties, or those every element has */
{
	static const char all[] = " key width height grow shrink disabled bold size color pad gap ";
	int i;
	for (i = 0; i < t->ats; i++) {
		const char *l;
		int k, ok = 0;
		for (k = 0; k < 2 && !ok; k++) for (l = k ? list : all; *l && !ok; l++) if (*l == ' ' && !strncmp(l + 1, t->at[i].name, t->at[i].n) && l[1 + t->at[i].n] == ' ') ok = 1;
		if (!ok) { fail(t->at[i].name, "нет такого свойства:", t->at[i].name, t->at[i].n); return 0; }
	}
	return 1;
}

static int in_source(const char *name, int n, const char *tail)         /* is there such a word? */
{
	const char *p;
	int k = (int)strlen(tail);
	for (p = S; p + n + k <= E; p++) if (*p == *name && !memcmp(p, name, n) && !memcmp(p + n, tail, k) && (p == S || !word(p[-1])) && !word(p[n + k])) return 1;
	return 0;
}

static void label(const char *p, const char *e, Tag *t, const char **next)      /* fmt("words", values) from what is between the tags */
{
	Attr *a = attr(t, "label");
	if (!a) a = attr(t, "title");
	if (a) { str_adds(&o, "\"%s\", r98_str("); value(a); str_adds(&o, ")"); *next = p ? end_tag(p, e, t) : 0; }
	else if (p) *next = end_tag(words(p, e, 0), e, t);
	else str_adds(&o, "\"\"");
}

/* justify="center": a word of a few, or any expression that gives one */
static void side(Tag *t, const char *w, const char *call, const char *list, const char *say)
{
	Attr *a = attr(t, w);
	const char *l;
	int n;
	if (!a) return;
	if (a->kind != 2) {
		n = (int)(a->b - a->a) - 2;
		for (l = list; a->kind && *l && !(*l == ' ' && !strncmp(l + 1, a->a + 1, n) && l[1 + n] == ' '); l++) ;
		if (!a->kind || n < 1 || !*l) { Str m = { 0, 0, 0 }; str_adds(&m, w); str_adds(&m, " бывает "); str_adds(&m, say); str_adds(&m, ", а здесь"); fail(a->name, m.p, a->kind ? a->a : "ничего", a->kind ? n + 2 : (int)strlen("ничего")); str_free(&m); return; }
	}
	str_adds(&o, call); str_adds(&o, "("); value(a); str_adds(&o, "); ");
}

static const char *element(const char *p, const char *e)
{
	static const struct { const char *attr, *call; } before[] = { { "width", "Width" }, { "height", "Height" }, { "grow", "Grow" }, { "shrink", "Shrink" }, { "disabled", "Disabled" }, { "size", "Size" }, { "color", "Color" }, { "pad", "Pad" }, { "gap", "Gap" } };
	Tag t;
	int alone, i, box, own = 1;
	const char *at = p, *body, *next = 0;
	Attr *a;
	body = tag(p, e, &t, &alone);
	if (failed) return e;
	mark(at);
#define IS(w) is(t.name, t.n, w)
	box = IS("Column") || IS("Row") || IS("Group") || IS("Each") || !t.n;
	if (!box && !(IS("Text") || IS("Button") || IS("Checkbox") || IS("Radio") || IS("Input") || IS("TextArea") || IS("Slider") || IS("List") || IS("Select") || IS("Progress") || IS("Canvas") || IS("Space") || IS("Line"))) own = 0;
	str_adds(&o, "{ ");
	if ((a = attr(&t, "key"))) { str_adds(&o, "Each("); value(a); str_adds(&o, ") { "); }
	if (own) {
		for (i = 0; i < 9; i++) if ((a = attr(&t, before[i].attr))) { str_adds(&o, before[i].call); str_adds(&o, "("); value(a); str_adds(&o, "); "); }
		if ((a = attr(&t, "bold"))) { str_adds(&o, "if ("); value(a); str_adds(&o, ") Bold(); "); }
	}
	if (box) {
		known(&t, " title justify align wrap ");
		side(&t, "justify", "Justify", " start center end between around evenly flex-start flex-end space-between space-around space-evenly ", "start, center, end, between, around, evenly");
		side(&t, "align", "Align", " start center end stretch flex-start flex-end ", "start, center, end, stretch");
		if ((a = attr(&t, "wrap"))) { str_adds(&o, "Wrap("); value(a); str_adds(&o, "); "); }
		if (IS("Group")) { str_adds(&o, "Group(fmt("); next = 0; if ((a = attr(&t, "title"))) { str_adds(&o, "\"%s\", r98_str("); value(a); str_adds(&o, ")"); } else str_adds(&o, "\"\""); str_adds(&o, "))"); }
		else if (IS("Each") || !t.n) ;
		else str_add(&o, t.name, t.n);
		str_adds(&o, " {");
		next = alone ? body : children(body, e, &t);
		str_adds(&o, "}");
	} else if (!own) {
		int props = in_source(t.name, t.n, "Props");
		str_add(&o, t.name, t.n); str_adds(&o, "(");
		if (props) { str_adds(&o, "("); str_add(&o, t.name, t.n); str_adds(&o, "Props){ "); }
		for (i = box = 0; i < t.ats; i++) if (!is(t.at[i].name, t.at[i].n, "key")) {
			if (box++) str_adds(&o, ", ");
			if (props) { str_adds(&o, "."); str_add(&o, t.at[i].name, t.at[i].n); str_adds(&o, " = "); }
			value(&t.at[i]);
		}
		str_adds(&o, props ? box ? " });" : "0 });" : ");");
		if (!alone) { next = skip(body, e); if (next + 1 < e && next[0] == '<' && next[1] == '/') next = end_tag(next, e, &t); else fail(at, "у своих компонентов внутри ничего не бывает, передайте это свойствами:", t.name, t.n); }
	} else if (IS("Text")) { known(&t, " label "); str_adds(&o, "Text("); label(alone ? 0 : body, e, &t, &next); str_adds(&o, ");"); }
	else if (IS("Button")) { known(&t, " label title onClick "); str_adds(&o, "if (Button("); label(alone ? 0 : body, e, &t, &next); str_adds(&o, "))"); handler(&t, "onClick"); }
	else if (IS("Checkbox") || IS("Radio")) {
		known(&t, IS("Radio") ? " label bind value onChange " : " label bind onChange ");
		str_adds(&o, "if ("); str_add(&o, t.name, t.n); str_adds(&o, "(fmt("); label(alone ? 0 : body, e, &t, &next); str_adds(&o, "), &"); want(&t, "bind", 0);
		if (IS("Radio")) { str_adds(&o, ", "); want(&t, "value", 0); }
		str_adds(&o, "))"); handler(&t, "onChange");
	} else {
		if (!alone) next = end_tag(body, e, &t);
		if (IS("Input") || IS("TextArea")) {
			known(&t, " bind max onChange onEnter ");
			str_adds(&o, "int r98_e = "); str_add(&o, t.name, t.n); str_adds(&o, "("); want(&t, "bind", 0); str_adds(&o, ", ");
			if (attr(&t, "max")) want(&t, "max", 0); else { str_adds(&o, "sizeof "); want(&t, "bind", "0"); }
			str_adds(&o, "); if (r98_e == ENTER)"); handler(&t, "onEnter"); str_adds(&o, " if (r98_e == CHANGED)"); handler(&t, "onChange");
		} else if (IS("Slider")) { known(&t, " bind min max onChange "); str_adds(&o, "if (Slider(&"); want(&t, "bind", 0); str_adds(&o, ", "); want(&t, "min", "0"); str_adds(&o, ", "); want(&t, "max", "100"); str_adds(&o, "))"); handler(&t, "onChange"); }
		else if (IS("List") || IS("Select")) {
			known(&t, " bind items count onChange ");
			str_adds(&o, "if ("); str_add(&o, t.name, t.n); str_adds(&o, "("); want(&t, "items", 0); str_adds(&o, ", ");
			if (attr(&t, "count")) want(&t, "count", 0); else { str_adds(&o, "sizeof "); want(&t, "items", "0"); str_adds(&o, " / sizeof(char *)"); }
			str_adds(&o, ", &"); want(&t, "bind", 0); str_adds(&o, "))"); handler(&t, "onChange");
		} else if (IS("Progress")) { known(&t, " value max "); str_adds(&o, "Progress("); want(&t, "value", 0); str_adds(&o, ", "); want(&t, "max", "100"); str_adds(&o, ");"); }
		else if (IS("Canvas")) { known(&t, " draw data onClick "); str_adds(&o, "if (Canvas(0, 0, "); want(&t, "draw", 0); str_adds(&o, ", "); want(&t, "data", "0"); str_adds(&o, "))"); handler(&t, "onClick"); }
		else { known(&t, " "); str_add(&o, t.name, t.n); str_adds(&o, "();"); }
	}
	if (attr(&t, "key")) str_adds(&o, " }");
	str_adds(&o, " }");
	if (alone) next = body;
	return failed || !next ? e : next;
}

/* ---- plain C with elements in it ---- */

static void code(const char *p, const char *e)
{
	while (p < e && !failed) {
		const char *q = past(p, e), *k;
		if (q > p) { str_add(&o, p, (int)(q - p)); p = q; continue; }
		if (*p == 'r' && e - p > 6 && !memcmp(p, "return", 6) && !word(p[6]) && (p == S || !word(p[-1]))) {
			int paren = 0;
			k = blank(p + 6, e);
			while (k < e && *k == '(') { paren++; k = blank(k + 1, e); }
			if (starts(k, e)) {
				str_adds(&o, "{ ");
				k = blank(element(k, e), e);
				while (paren-- && !failed) { if (k < e && *k == ')') k = blank(k + 1, e); else fail(p, "после return ( не закрыта скобка", 0, 0); }
				if (k < e && *k == ';') k++;
				str_adds(&o, " return; }"); mark(k); p = k; continue;
			}
		}
		if (starts(p, e)) {
			p = element(p, e);
			k = skip(p, e);
			if (k < e && *k == ';') p = k + 1;
			mark(p); continue;
		}
		str_add(&o, p, 1); p++;
	}
}

/* 0: nothing to do, the program is plain C (or *bad is filled: an error) */
char *jsx(const char *s, int n, char *bad)
{
	static const char need[] = "react98.h";
	const char *p;
	S = s; E = s + n; err = bad; bad[0] = 0; failed = dry = 0; o.p = 0; o.n = o.cap = 0;
	for (p = S; p + 9 <= E && memcmp(p, need, 9); p++) ;
	if (p + 9 > E || !has_jsx(S, E)) return 0;
	code(S, E);
	if (failed) { str_free(&o); return 0; }
	return o.p;
}
