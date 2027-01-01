/* react98.h: windows as functions of state, for Windows 98 and TinyCC.

   You write App(): what the window should look like now.  After every click, key or tick App() runs again,
   react98 compares the new picture with the old one and touches only the real controls that changed.

     #include <react98.h>

     void Counter(const char *name)              // a component is a function
     {
         int *n = useState(int, 0);              // each place on the screen has its own
         Row {
             Text("%s: %d", name, *n);
             if (Button("More")) (*n)++;         // true once, when it was pressed
             Disabled(*n == 0);                  // about the next element
             if (Button("Clear")) *n = 0;
         }
     }
     void App(void)
     {
         Column { Counter("Apples"); Counter("Pears"); }
     }
     RUN("Fruit", 0, 0)                          // title, width, height; 0: as big as it needs

   Boxes:     Column { }   Row { }   Group("title") { }   Each(key) { } for the items of a list that can move or go.
              Never leave a box with return, break or goto.
   Elements:  Text(format, ...)   Line()   Space()   Progress(value, max)
              Button(format, ...)            1 when pressed
              Input(buffer, size)            CHANGED while typing, ENTER on Enter
              TextArea(buffer, size)         CHANGED
              Checkbox(label, &var)  Radio(label, &var, value)  Slider(&var, min, max)
              List(items, count, &var)  Select(items, count, &var)          CHANGED; var is the index, -1: nothing
              Canvas(w, h, draw, data)       void draw(HDC d, int w, int h, void *data); 1 when clicked, at mouse_x, mouse_y
   Before an element or a box:  Width(n) Height(n) Grow(1) Shrink(0) Disabled(yes) Bold() Size(pixels) Color(RGB(...)) Pad(n) Gap(n)
   Before a box, as in CSS:  Justify("start" "center" "end" "between" "around" "evenly")   along the way it goes
                             Align("start" "center" "end" "stretch")                       across
                             Wrap(1)          a Row that is too long goes on in the next line
              What is left is shared out by Grow.  What does not fit is taken from everything that can be smaller:
              fields, lists and texts, but not buttons and not what has a Width or Height; Shrink(1) lets those too, Shrink(0) forbids.
   Hooks:     useState(type, first)   useBuffer(bytes)   useInterval(ms): 1 at every tick   useEffect(number): 1 at first and when it changes
   Call hooks always in the same order, not inside an if.  Say(text) shows a message.  redraw() asks for one more look.

   MIT license, Copyright (c) 2027 Ernest Iliiasov, https://github.com/ernestii/react98 */
#ifndef REACT98_H
#define REACT98_H
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define CHANGED 1
#define ENTER   2
typedef void (*R98Draw)(HDC d, int w, int h, void *data);
enum { R_COLUMN, R_ROW, R_GROUP, R_TEXT, R_LINE, R_SPACE, R_PROGRESS, R_BUTTON, R_INPUT, R_AREA, R_CHECK, R_RADIO, R_SLIDER, R_LIST, R_SELECT, R_CANVAS };
enum { E_NONE, E_CLICK, E_CHANGE, E_ENTER, E_TICK };

typedef struct { int w, h, grow, shrink, justify, align, wrap, off, bold, size, pad, gap, colored; COLORREF color; } R98Style;
typedef struct { void *p; int bytes, id, ms; } R98Slot;
typedef struct R98 {
	int type, key, id, seen, x, y, w, h;
	int wn, hn, wm, hm, line;                               /* what it would like, the least it can do with, its line in a Row that wraps */
	int inked, tw, th, tm, hw, hh;                          /* its words: width, height, the longest word, height hh at the width hw */
	struct R98 *up, *kids, *next;
	HWND hwnd;
	char *text;
	R98Style s, was;
	R98Slot *slot; int slots, nth;
	int value, lo, hi, extra;
	R98Draw draw; void *data;
	RECT box;
} R98;

void App(void);
int mouse_x, mouse_y;
int react98_touched;                                            /* how many real controls the last look changed */
static HWND r98_win;
static R98 *r98_root, *r98_at;
static R98Style r98_next;
static int r98_ids, r98_event, r98_who, r98_busy, r98_again, r98_moved;
static struct { int kind, id; } r98_queue[32]; static int r98_queued;
static struct { int size, bold; HFONT f; } r98_fonts[16]; static int r98_nfonts;

static HFONT r98_font(int size, int bold)
{
	int i;
	if (!size) size = 11;
	for (i = 0; i < r98_nfonts; i++) if (r98_fonts[i].size == size && r98_fonts[i].bold == bold) return r98_fonts[i].f;
	if (i == 16) return r98_fonts[0].f;
	r98_fonts[i].size = size; r98_fonts[i].bold = bold; r98_nfonts++;
	return r98_fonts[i].f = CreateFont(-size, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, RUSSIAN_CHARSET, 0, 0, 0, 0, size > 13 ? "Arial" : "MS Sans Serif");
}

/* ---- words: fmt("%02d", n) for text on the spot, r98_str for {values} in JSX ---- */

static char *r98_room(void) { static char b[16][256]; static int n; return b[n++ & 15]; }
static char *fmt(const char *f, ...) { char *b = r98_room(); va_list a; va_start(a, f); _vsnprintf(b, 255, f, a); b[255] = 0; va_end(a); return b; }
static const char *r98_s(const char *s) { return s ? s : ""; }
static const char *r98_d(int v) { return fmt("%d", v); }
static const char *r98_u(unsigned v) { return fmt("%u", v); }
static const char *r98_f(double v) { return fmt("%g", v); }
static const char *r98_c(char c) { return fmt("%c", c); }
#define r98_str(x) _Generic((x), char *: r98_s, const char *: r98_s, double: r98_f, float: r98_f, char: r98_c, unsigned: r98_u, unsigned long: r98_u, default: r98_d)(x)

/* ---- the tree ---- */

static void r98_drop(R98 *n)
{
	int i;
	while (n->kids) { R98 *k = n->kids; n->kids = k->next; r98_drop(k); }
	for (i = 0; i < n->slots; i++) { if (n->slot[i].id) KillTimer(r98_win, n->slot[i].id); free(n->slot[i].p); }
	if (n->hwnd) { DestroyWindow(n->hwnd); react98_touched++; }
	if (n->type == R_GROUP) InvalidateRect(r98_win, &n->box, 1);
	free(n->slot); free(n->text); free(n);
	r98_moved = 1;
}

static void r98_plain(void) { memset(&r98_next, 0, sizeof r98_next); r98_next.pad = r98_next.gap = r98_next.shrink = -1; }

/* The element that stood here last time, or a new one */
static R98 *r98_take(int type, int key)
{
	R98 *n, **p, **end = &r98_at->kids;
	while (*end && (*end)->seen) end = &(*end)->next;       /* those of this look come first, in order */
	for (p = end; *p && ((*p)->type != type || (*p)->key != key); p = &(*p)->next) ;
	if ((n = *p)) {
		if (p != end) { *p = n->next; n->next = *end; *end = n; r98_moved = 1; }
	} else {
		n = calloc(1, sizeof *n);
		n->type = type; n->key = key; n->id = ++r98_ids; n->up = r98_at;
		n->next = *end; *end = n; r98_moved = 1;
	}
	n->seen = 1; n->nth = 0; n->s = r98_next;
	r98_plain();
	return n;
}
static void r98_words(R98 *n, const char *s)
{
	if (n->text && !strcmp(n->text, s)) return;
	free(n->text); n->text = strdup(s);
	n->extra |= 1;                                          /* the real control does not know yet */
}
static int r98_got(R98 *n) { return r98_event && r98_who == n->id ? r98_event : 0; }

static int r98_open(int type, int key, const char *title)
{
	R98 *n = r98_take(type, key);
	if (title) r98_words(n, title);
	r98_at = n;
	return 1;
}
static int r98_close(void)
{
	R98 **p = &r98_at->kids, *k;
	while ((k = *p)) if (k->seen) { k->seen = 0; p = &k->next; } else { *p = k->next; r98_drop(k); }
	r98_at = r98_at->up;
	return 0;
}
#define R98_BOX(type, key, title) for (int r98_k = r98_open(type, key, title); r98_k; r98_k = r98_close())
#define Column       R98_BOX(R_COLUMN, 0, 0)
#define Row          R98_BOX(R_ROW, 0, 0)
#define Group(title) R98_BOX(R_GROUP, 0, title)
#define Each(key)    R98_BOX(R_COLUMN, (int)(key) + 1000000, 0)

static void Width(int n) { r98_next.w = n; }
static void Height(int n) { r98_next.h = n; }
static void Grow(int n) { r98_next.grow = n; }
static void Disabled(int yes) { r98_next.off = yes != 0; }
static void Bold(void) { r98_next.bold = 1; }
static void Size(int n) { r98_next.size = n; }
static void Color(COLORREF c) { r98_next.color = c; r98_next.colored = 1; }
static void Pad(int n) { r98_next.pad = n; }
static void Gap(int n) { r98_next.gap = n; }
static void Shrink(int n) { r98_next.shrink = n; }
static void Wrap(int yes) { r98_next.wrap = yes != 0; }
enum { R98_USUAL, R98_START, R98_CENTER, R98_END, R98_STRETCH, R98_BETWEEN, R98_AROUND, R98_EVENLY };
static int r98_side(const char *s)      /* also flex-start, space-between, left, top... */
{
	const char *t;
	if (!s || !*s) return R98_USUAL;
	if ((t = strchr(s, '-'))) s = t + 1;
	switch (*s) {
	case 's': return s[1] && s[2] == 'r' ? R98_STRETCH : R98_START;
	case 'l': case 't': return R98_START;
	case 'c': return R98_CENTER;
	case 'r': return R98_END;
	case 'b': return s[1] == 'o' ? R98_END : R98_BETWEEN;
	case 'a': return R98_AROUND;
	case 'e': return s[1] == 'v' ? R98_EVENLY : R98_END;
	}
	return R98_USUAL;
}
static void Justify(const char *s) { r98_next.justify = r98_side(s); }
static void Align(const char *s) { r98_next.align = r98_side(s); }

static void Text(const char *f, ...) { char b[1024]; va_list a; va_start(a, f); _vsnprintf(b, 1023, f, a); b[1023] = 0; va_end(a); r98_words(r98_take(R_TEXT, 0), b); }
static int Button(const char *f, ...) { char b[256]; va_list a; R98 *n; va_start(a, f); _vsnprintf(b, 255, f, a); b[255] = 0; va_end(a); n = r98_take(R_BUTTON, 0); r98_words(n, b); return r98_got(n) == E_CLICK; }
static void Line(void) { r98_take(R_LINE, 0); }
static void Space(void) { R98 *n = r98_take(R_SPACE, 0); if (!n->s.w && !n->s.h && !n->s.grow) n->s.grow = 1; }
static void Progress(int v, int max) { R98 *n = r98_take(R_PROGRESS, 0); if (n->value != v || n->hi != max) n->extra |= 2; n->value = v; n->hi = max; }

static int r98_edit(int type, char *b, int size)
{
	R98 *n, *k;
	int e, i;
	for (k = r98_at; k && size == sizeof(char *); k = k->up) for (i = 0; i < k->slots; i++) if (k->slot[i].p == b) size = k->slot[i].bytes;    /* sizeof of a pointer: the buffer itself knows better */
	n = r98_take(type, 0);
	e = r98_got(n);
	n->hi = size;
	if (e == E_CHANGE && n->hwnd) { GetWindowText(n->hwnd, b, size); free(n->text); n->text = strdup(b); return CHANGED; }
	if (e == E_ENTER) return ENTER;
	r98_words(n, b);
	return 0;
}
static int Input(char *buffer, int size) { return r98_edit(R_INPUT, buffer, size); }
static int TextArea(char *buffer, int size) { return r98_edit(R_AREA, buffer, size); }

static int r98_number(R98 *n, int *v, int real)         /* a control that holds a number */
{
	int e = r98_got(n);
	if (e && n->hwnd) { *v = real; n->value = real; return CHANGED; }
	if (n->value != *v) { n->value = *v; n->extra |= 2; }
	return 0;
}
static int Checkbox(const char *label, int *v)
{
	R98 *n = r98_take(R_CHECK, 0);
	int e = r98_number(n, v, !*v);
	r98_words(n, label);
	if (e) n->value = !*v;                                  /* the real box has not turned yet */
	return e;
}
static int Radio(const char *label, int *v, int value)
{
	R98 *n = r98_take(R_RADIO, 0);
	int on = *v == value, e = r98_got(n);
	r98_words(n, label);
	if (e) { *v = value; on = 1; }
	if (n->value != on) { n->value = on; n->extra |= 2; }
	return e ? CHANGED : 0;
}
static int Slider(int *v, int min, int max)
{
	R98 *n = r98_take(R_SLIDER, 0);
	if (n->lo != min || n->hi != max) n->extra |= 4;
	n->lo = min; n->hi = max;
	return r98_number(n, v, n->hwnd ? (int)SendMessage(n->hwnd, TBM_GETPOS, 0, 0) : 0);
}
static int r98_items(int type, const char **items, int count, int *v)
{
	R98 *n = r98_take(type, 0);
	char *all; int i, len = 1, e;
	for (i = 0; i < count; i++) len += lstrlen(items[i]) + 1;
	all = malloc(len); all[0] = 0;
	for (i = len = 0; i < count; i++) { strcpy(all + len, items[i]); len += lstrlen(items[i]); all[len++] = '\n'; all[len] = 0; }
	n->hi = count;
	e = r98_number(n, v, n->hwnd ? (int)SendMessage(n->hwnd, type == R_LIST ? LB_GETCURSEL : CB_GETCURSEL, 0, 0) : -1);
	r98_words(n, all);
	free(all);
	return e;
}
static int List(const char **items, int count, int *v) { return r98_items(R_LIST, items, count, v); }
static int Select(const char **items, int count, int *v) { return r98_items(R_SELECT, items, count, v); }
static int Canvas(int w, int h, R98Draw draw, void *data) { R98 *n = r98_take(R_CANVAS, 0); if (!n->s.w) n->s.w = w; if (!n->s.h) n->s.h = h; n->draw = draw; n->data = data; return r98_got(n) == E_CLICK; }

/* ---- hooks: kept by the box they are called in, in the order of the calls ---- */

static R98Slot *r98_slot(int bytes, const void *first)
{
	R98 *n = r98_at;
	R98Slot *s;
	if (n->nth == n->slots) {
		n->slot = realloc(n->slot, (n->slots + 1) * sizeof *n->slot);
		s = &n->slot[n->slots++];
		memset(s, 0, sizeof *s);
		s->p = calloc(1, bytes + 4); s->bytes = bytes;
		if (first) memcpy(s->p, first, bytes);
	}
	return &n->slot[n->nth++];
}
#define useState(type, ...) ((type *)r98_slot(sizeof(type), &(type){ __VA_ARGS__ })->p)
static char *useBuffer(int bytes) { return r98_slot(bytes, 0)->p; }
static int useInterval(int ms)
{
	R98Slot *s = r98_slot(4, 0);
	if (!s->id) s->id = ++r98_ids;
	if (s->ms != ms) { s->ms = ms; if (ms > 0) SetTimer(r98_win, s->id, ms, 0); else KillTimer(r98_win, s->id); }
	return r98_event == E_TICK && r98_who == s->id;
}
static int useEffect(int now)
{
	R98Slot *s = r98_slot(4, 0);
	int *v = s->p, fire = !s->ms || *v != now;
	if (r98_event) return 0;                                /* only when the picture is being made */
	s->ms = 1; *v = now;
	if (fire) r98_again = 1;
	return fire;
}

/* ---- sizes and places: a flexbox ----
   First from the leaves up: how wide everything would like to be (wn) and can be at least (wm).
   Then down: the real widths; and back up: the heights that come out of them, for words go on in the next line.
   Then down once more: places. */

#define R98_IS_BOX(n) ((n)->type <= R_GROUP)
static int r98_pad(R98 *n) { return n->s.pad >= 0 ? n->s.pad : n == r98_root ? 10 : n->type == R_GROUP ? 9 : 0; }
static int r98_gap(R98 *n) { return n->s.gap >= 0 ? n->s.gap : 6; }
static int r98_top(R98 *n) { return n->type == R_GROUP ? 12 : 0; }      /* room for the title */
/* Each(key) with one thing in it is not there as far as places go */
static int r98_thin(R98 *n) { return n->type == R_COLUMN && n->key >= 1000000 && n->kids && !n->kids->next; }
static R98 *r98_core(R98 *n) { while (r98_thin(n)) n = n->kids; return n; }
static int r98_grow(R98 *n) { return n->s.grow ? n->s.grow : r98_core(n)->s.grow; }
static int r98_shrink(R98 *n, int tall) { n = r98_core(n); return n->s.shrink >= 0 ? n->s.shrink : !(tall ? n->s.h : n->s.w); }

static void r98_ink(R98 *n)             /* measures the words, when they are new */
{
	int font = (n->s.size << 1 | n->s.bold) + 1, own = n->type == R_TEXT || n->type == R_BUTTON || n->type == R_CHECK || n->type == R_RADIO || n->type == R_GROUP;
	const char *s = own && n->text && *n->text ? n->text : "X", *e;
	RECT r = { 0, 0, 4000, 0 };
	SIZE z;
	HDC d;
	if (n->inked == font && (!own || !(n->extra & 1))) return;
	n->inked = font; n->hw = -1; n->tm = 0;
	d = GetDC(r98_win); SelectObject(d, r98_font(n->s.size, n->s.bold));
	DrawText(d, s, -1, &r, DT_CALCRECT | DT_NOPREFIX | DT_EXPANDTABS);
	n->tw = r.right; n->th = r.bottom;
	for (; *s; s = e + (*e != 0)) {
		for (e = s; *e && *e != ' ' && *e != '\n' && *e != '\t'; e++) ;
		GetTextExtentPoint32(d, s, e - s, &z);
		if (z.cx > n->tm) n->tm = z.cx;
	}
	SelectObject(d, GetStockObject(SYSTEM_FONT)); ReleaseDC(r98_win, d);
}
static int r98_lines(R98 *n, int w)     /* how tall the words are at this width */
{
	RECT r = { 0, 0, w, 0 };
	HDC d;
	if (w >= n->tw) return n->th;
	if (w == n->hw) return n->hh;
	d = GetDC(r98_win); SelectObject(d, r98_font(n->s.size, n->s.bold));
	DrawText(d, n->text ? n->text : "", -1, &r, DT_CALCRECT | DT_NOPREFIX | DT_EXPANDTABS | DT_WORDBREAK);
	SelectObject(d, GetStockObject(SYSTEM_FONT)); ReleaseDC(r98_win, d);
	n->hw = w;
	return n->hh = r.bottom;
}

static void r98_widths(R98 *n)
{
	R98 *k;
	int w = 0, m = 0, c = 0;
	if (r98_thin(n)) { r98_widths(n->kids); n->wn = n->kids->wn; n->wm = n->kids->wm; return; }
	if (R98_IS_BOX(n)) {
		for (k = n->kids; k; k = k->next, c++) {
			r98_widths(k);
			if (n->type == R_ROW) w += k->wn; else if (k->wn > w) w = k->wn;
			if (n->type == R_ROW && !n->s.wrap) m += k->wm; else if (k->wm > m) m = k->wm;
		}
		if (n->type == R_ROW && c > 1) { w += r98_gap(n) * (c - 1); if (!n->s.wrap) m += r98_gap(n) * (c - 1); }
		w += 2 * r98_pad(n); m += 2 * r98_pad(n);
		if (n->type == R_GROUP) { r98_ink(n); if (w < n->tw + 20) w = n->tw + 20; if (m < n->tw + 20) m = n->tw + 20; }
	} else {
		r98_ink(n);
		switch (n->type) {
		case R_TEXT: w = n->tw; m = n->tm; break;
		case R_BUTTON: w = m = n->tw + 20 < 75 ? 75 : n->tw + 20; break;
		case R_CHECK: case R_RADIO: w = m = n->tw + 22; break;
		case R_INPUT: w = 120; m = 40; break;
		case R_AREA: w = 200; m = 60; break;
		case R_LINE: w = m = 10; break;
		case R_PROGRESS: w = 150; m = 30; break;
		case R_SLIDER: w = 150; m = 50; break;
		case R_LIST: w = 150; m = 50; break;
		case R_SELECT: w = 140; m = 50; break;
		case R_CANVAS: m = 20; break;
		}
	}
	if (n->s.w) { w = n->s.w; if (m > w) m = w; }
	n->wn = w; n->wm = r98_shrink(n, 0) ? m : w;
}

/* Gives the kids from a to e their widths (or heights): what they would like, and more or less of it */
#define R98_HAS(k) (*(tall ? &(k)->h : &(k)->w))
static void r98_share(R98 *a, R98 *e, int left, int tall)
{
	R98 *k;
	int grow = 0;
	for (k = a; k != e; k = k->next) { R98_HAS(k) = tall ? k->hn : k->wn; grow += r98_grow(k); }
	if (left > 0) for (k = a; k != e; k = k->next) { int g = r98_grow(k), more = g ? left * g / grow : 0; left -= more; grow -= g; R98_HAS(k) += more; }
	while (left < 0) {
		int all = 0, cut = 0;
		for (k = a; k != e; k = k->next) if (R98_HAS(k) > (tall ? k->hm : k->wm)) all += r98_shrink(k, tall) * (tall ? k->hn : k->wn);
		if (!all) break;
		for (k = a; k != e && cut < -left; k = k->next) {
			int room = R98_HAS(k) - (tall ? k->hm : k->wm), less;
			if (room <= 0 || !r98_shrink(k, tall)) continue;
			less = MulDiv(-left, r98_shrink(k, tall) * (tall ? k->hn : k->wn), all);
			if (less < 1) less = 1;
			if (less > room) less = room;
			R98_HAS(k) -= less; cut += less;
		}
		left += cut;
	}
}

static int r98_across(R98 *n, R98 *k, int w)    /* the width of what stands in a Column */
{
	R98 *c = r98_core(k);
	int t = c->type, full = t == R_LINE || (n->s.align ? n->s.align == R98_STRETCH : t != R_BUTTON && t != R_CANVAS && t != R_CHECK && t != R_RADIO);
	if (full && !c->s.w) return w;
	return k->wn <= w ? k->wn : k->wm > w ? k->wm : w;
}

static void r98_heights(R98 *n, int w)
{
	R98 *k, *a;
	int h = 0, m = 0, c = 0, lines = 0, gap = r98_gap(n), in = w - 2 * r98_pad(n);
	if (r98_thin(n)) { r98_heights(n->kids, w); n->hn = n->kids->hn; n->hm = n->kids->hm; return; }
	if (n->type == R_ROW) {
		for (a = n->kids; a; a = k, lines++) {
			int sum = 0, lh = 0, lm = 0;
			for (k = a, c = 0; k; k = k->next, c++) {
				if (n->s.wrap && c && sum + gap + k->wn > in) break;
				sum += k->wn + (c ? gap : 0); k->line = lines;
			}
			r98_share(a, k, in - sum, 0);
			for (; a != k; a = a->next) { r98_heights(a, a->w); if (a->hn > lh) lh = a->hn; if (a->hm > lm) lm = a->hm; }
			h += lh + (lines ? gap : 0); m += lm + (lines ? gap : 0);
		}
	} else if (R98_IS_BOX(n)) {
		for (k = n->kids; k; k = k->next, c++) { r98_heights(k, r98_across(n, k, in)); h += k->hn + (c ? gap : 0); m += k->hm + (c ? gap : 0); }
	} else {
		h = n->th;
		switch (n->type) {
		case R_TEXT: h = r98_lines(n, w); break;
		case R_BUTTON: h += 10; break;
		case R_CHECK: case R_RADIO: h += 3; break;
		case R_INPUT: h += 8; break;
		case R_AREA: m = h * 2 + 8; h = h * 5 + 8; break;
		case R_LINE: h = 2; break;
		case R_SPACE: h = 0; break;
		case R_PROGRESS: h = 16; break;
		case R_SLIDER: h = 28; break;
		case R_LIST: h = 110; m = 40; break;
		case R_SELECT: h = 21; break;
		case R_CANVAS: h = 0; m = 20; break;
		}
		if (!m) m = h;
	}
	if (R98_IS_BOX(n)) { h += 2 * r98_pad(n) + r98_top(n); m += 2 * r98_pad(n) + r98_top(n); }
	if (n->s.h) { h = n->s.h; if (m > h) m = h; }
	n->hn = h; n->hm = r98_shrink(n, 1) ? m : h;
}

static void r98_spread(R98 *n, int left, int c, int *first, int *between)       /* justify */
{
	*first = 0; *between = r98_gap(n);
	if (left <= 0 || !c) return;
	switch (n->s.justify) {
	case R98_CENTER: *first = left / 2; break;
	case R98_END: *first = left; break;
	case R98_BETWEEN: if (c > 1) *between += left / (c - 1); break;
	case R98_AROUND: *first = left / c / 2; *between += left / c; break;
	case R98_EVENLY: *first = left / (c + 1); *between += left / (c + 1); break;
	}
}

static void r98_place(R98 *n, int x, int y, int w, int h)
{
	R98 *k, *a, *e;
	int c, left, first, between, gap = r98_gap(n), how = n->s.align;
	n->x = x; n->y = y; n->w = w; n->h = h;
	if (r98_thin(n)) { r98_place(n->kids, x, y, w, h); return; }
	if (!R98_IS_BOX(n)) return;
	x += r98_pad(n); y += r98_pad(n) + r98_top(n); w -= 2 * r98_pad(n); h -= 2 * r98_pad(n) + r98_top(n);
	if (n->type == R_ROW) {
		int lines = 0, over = h + gap, more = 0;        /* what is left under the lines of a Row that wraps */
		for (a = n->kids; n->s.wrap && a; a = e, lines++) { int lh = 0; for (e = a; e && e->line == a->line; e = e->next) if (e->hn > lh) lh = e->hn; over -= lh + gap; }
		if (lines && over > 0) { if (how == R98_CENTER) y += over / 2; if (how == R98_END) y += over; if (how == R98_STRETCH) more = over / lines; }
		for (a = n->kids; a; a = e) {
			int lh = 0, at;
			for (e = a, c = 0, left = w + gap; e && e->line == a->line; e = e->next, c++) { left -= e->w + gap; if (e->hn > lh) lh = e->hn; }
			if (!n->s.wrap) lh = h; else lh += more;
			r98_spread(n, left, c, &first, &between);
			for (k = a, at = x + first; k != e; k = k->next) {
				R98 *q = r98_core(k);
				int tall = k->hn <= lh ? k->hn : k->hm > lh ? k->hm : lh, down;
				if (!q->s.h && (how ? how == R98_STRETCH : R98_IS_BOX(q) || q->type == R_LIST || q->type == R_AREA)) tall = lh > k->hm ? lh : k->hm;
				down = how == R98_START || how == R98_STRETCH ? 0 : how == R98_END ? lh - tall : (lh - tall) / 2;
				r98_place(k, at, y + down, k->w, tall);
				at += k->w + between;
			}
			y += lh + gap;
		}
	} else {
		for (k = n->kids, c = 0, left = h + gap; k; k = k->next, c++) left -= k->hn + gap;
		if (n == r98_root && c == 1 && R98_IS_BOX(n->kids) && !r98_grow(n->kids) && !r98_core(n->kids)->s.h) n->kids->s.grow = 1;          /* the only box fills the window */
		r98_share(n->kids, 0, left, 1);
		for (k = n->kids, left = h + gap; k; k = k->next) left -= k->h + gap;
		r98_spread(n, left, c, &first, &between);
		for (k = n->kids, y += first; k; k = k->next) {
			int wide = r98_across(n, k, w), tall = k->h;
			r98_place(k, x + (how == R98_CENTER ? (w - wide) / 2 : how == R98_END ? w - wide : 0), y, wide, tall);
			y += tall + between;
		}
	}
}

/* ---- the real controls ---- */

static LRESULT CALLBACK r98_canvas(HWND h, UINT m, WPARAM w, LPARAM l)
{
	R98 *n = (R98 *)GetWindowLong(h, GWL_USERDATA);
	PAINTSTRUCT p;
	RECT r;
	if (m == WM_ERASEBKGND) return 1;
	if (m == WM_LBUTTONDOWN && n) { mouse_x = (short)LOWORD(l); mouse_y = (short)HIWORD(l); PostMessage(r98_win, WM_APP, E_CLICK, n->id); return 0; }
	if (m == WM_PAINT && n) {
		HDC d = BeginPaint(h, &p), b = CreateCompatibleDC(d);
		HBITMAP bm; HGDIOBJ o;
		GetClientRect(h, &r);
		bm = CreateCompatibleBitmap(d, r.right, r.bottom); o = SelectObject(b, bm);
		FillRect(b, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
		n->draw(b, r.right, r.bottom, n->data);
		BitBlt(d, 0, 0, r.right, r.bottom, b, 0, 0, SRCCOPY);
		SelectObject(b, o); DeleteObject(bm); DeleteDC(b);
		EndPaint(h, &p);
		return 0;
	}
	return DefWindowProc(h, m, w, l);
}

static void r98_commit(R98 *n, HWND *after)
{
	static const struct { const char *cls; DWORD style, ex; } real[] = {
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { "STATIC", SS_NOPREFIX, 0 }, { "STATIC", SS_ETCHEDHORZ, 0 }, { 0, 0, 0 },
		{ PROGRESS_CLASS, 0, 0 }, { "BUTTON", WS_TABSTOP | BS_PUSHBUTTON, 0 }, { "EDIT", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE },
		{ "EDIT", WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN, WS_EX_CLIENTEDGE }, { "BUTTON", WS_TABSTOP | BS_CHECKBOX, 0 },
		{ "BUTTON", WS_TABSTOP | BS_RADIOBUTTON, 0 }, { TRACKBAR_CLASS, WS_TABSTOP | TBS_NOTICKS, 0 },
		{ "LISTBOX", WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, WS_EX_CLIENTEDGE }, { "COMBOBOX", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, 0 }, { "React98Canvas", 0, 0 } };
	R98 *k;
	int t = n->type, fresh = 0, tall = n->h + (t == R_SELECT ? 200 : 0), touched = 0;
	RECT r;
	if (real[t].cls) {
		if (!n->hwnd) {
			n->hwnd = CreateWindowEx(real[t].ex, real[t].cls, "", WS_CHILD | real[t].style, n->x, n->y, n->w, tall, r98_win, (HMENU)n->id, GetModuleHandle(0), 0);
			SetWindowLong(n->hwnd, GWL_USERDATA, (LONG)n);
			if (t == R_INPUT || t == R_AREA) SendMessage(n->hwnd, EM_LIMITTEXT, n->hi - 1, 0);
			fresh = touched = 1;
		}
		if (fresh || n->s.size != n->was.size || n->s.bold != n->was.bold) { SendMessage(n->hwnd, WM_SETFONT, (WPARAM)r98_font(n->s.size, n->s.bold), 1); touched = 1; }
		if (fresh || (n->extra & 1)) {
			if (t == R_LIST || t == R_SELECT) {
				char *s = strdup(n->text ? n->text : ""), *p = s, *e;
				SendMessage(n->hwnd, WM_SETREDRAW, 0, 0);
				SendMessage(n->hwnd, t == R_LIST ? LB_RESETCONTENT : CB_RESETCONTENT, 0, 0);
				while ((e = strchr(p, '\n'))) { *e = 0; SendMessage(n->hwnd, t == R_LIST ? LB_ADDSTRING : CB_ADDSTRING, 0, (LPARAM)p); p = e + 1; }
				SendMessage(n->hwnd, WM_SETREDRAW, 1, 0); InvalidateRect(n->hwnd, 0, 1);
				free(s); n->extra |= 2;
			} else if (n->text) { SetWindowText(n->hwnd, n->text); if (t == R_INPUT) SendMessage(n->hwnd, EM_SETSEL, 30000, 30000); }
			touched = 1;
		}
		if (t == R_SLIDER && (fresh || (n->extra & 4))) { SendMessage(n->hwnd, TBM_SETRANGE, 1, MAKELONG(n->lo, n->hi)); n->extra |= 2; }
		if (fresh || (n->extra & 2)) {
			if (t == R_CHECK || t == R_RADIO) SendMessage(n->hwnd, BM_SETCHECK, n->value ? 1 : 0, 0);
			if (t == R_SLIDER) SendMessage(n->hwnd, TBM_SETPOS, 1, n->value);
			if (t == R_LIST) SendMessage(n->hwnd, LB_SETCURSEL, n->value, 0);
			if (t == R_SELECT) SendMessage(n->hwnd, CB_SETCURSEL, n->value, 0);
			if (t == R_PROGRESS) { SendMessage(n->hwnd, PBM_SETRANGE, 0, MAKELONG(0, 1000)); SendMessage(n->hwnd, PBM_SETPOS, n->hi > 0 ? MulDiv(n->value, 1000, n->hi) : 0, 0); }
			touched = 1;
		}
		if (n->s.off != n->was.off) { if (n->s.off && GetFocus() == n->hwnd) SetFocus(r98_win); EnableWindow(n->hwnd, !n->s.off); touched = 1; }
		if (n->s.color != n->was.color || n->s.colored != n->was.colored) { InvalidateRect(n->hwnd, 0, 1); touched = 1; }
		GetWindowRect(n->hwnd, &r); MapWindowPoints(0, r98_win, (POINT *)&r, 2);
		if (r.left != n->x || r.top != n->y || r.right - r.left != n->w || (t != R_SELECT && r.bottom - r.top != n->h)) { SetWindowPos(n->hwnd, 0, n->x, n->y, n->w, tall, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS); touched = 1; }
		if (t == R_CANVAS) InvalidateRect(n->hwnd, 0, 0);
		if (r98_moved) { SetWindowPos(n->hwnd, *after, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); *after = n->hwnd; }
		if (fresh) ShowWindow(n->hwnd, SW_SHOWNA);
		n->extra = 0; n->was = n->s;
		react98_touched += touched;
	} else if (t == R_GROUP) {
		SetRect(&r, n->x, n->y, n->x + n->w, n->y + n->h);
		if ((n->extra & 1) || !EqualRect(&r, &n->box)) { InvalidateRect(r98_win, &n->box, 1); InvalidateRect(r98_win, &r, 1); n->box = r; react98_touched++; }
		n->extra = 0;
	}
	for (k = n->kids; k; k = k->next) r98_commit(k, after);
}

static void r98_layout(void)
{
	RECT r;
	GetClientRect(r98_win, &r);
	r98_widths(r98_root); r98_heights(r98_root, r.right);
	r98_place(r98_root, 0, 0, r.right, r.bottom);
}

static void r98_pass(int event, int who)        /* App() once */
{
	r98_event = event; r98_who = who;
	r98_plain();
	r98_at = r98_root; r98_root->nth = 0;
	App();
	r98_at = r98_root; r98_root->up = 0; r98_close();
	r98_event = 0;
}
static void r98_look(int event, int who)        /* something happened: tell App(), then make the picture new */
{
	HWND after = HWND_TOP;
	int i;
	if (r98_busy) { if (r98_queued < 32) { r98_queue[r98_queued].kind = event; r98_queue[r98_queued++].id = who; } return; }
	r98_busy = 1;
	if (event) r98_pass(event, who);
	react98_touched = 0;
	for (i = 0; i < 10; i++) { r98_again = 0; r98_pass(0, 0); if (!r98_again) break; }
	r98_layout();
	r98_commit(r98_root, &after);
	r98_moved = 0; r98_busy = 0;
	if (r98_queued) { int k = r98_queue[0].kind, d = r98_queue[0].id; memmove(r98_queue, r98_queue + 1, --r98_queued * sizeof r98_queue[0]); PostMessage(r98_win, WM_APP, k, d); }
}
static void redraw(void) { PostMessage(r98_win, WM_APP, 0, 0); }
static void Say(const char *text) { char b[200]; GetWindowText(r98_win, b, 200); MessageBox(r98_win, text, b, MB_OK | MB_ICONINFORMATION); }

static void r98_frames(R98 *n, HDC d)   /* the lines around groups */
{
	RECT r;
	R98 *k;
	if (n->type == R_GROUP) {
		SetRect(&r, n->x, n->y + 6, n->x + n->w, n->y + n->h);
		DrawEdge(d, &r, EDGE_ETCHED, BF_RECT);
		SelectObject(d, r98_font(n->s.size, n->s.bold));
		SetBkColor(d, GetSysColor(COLOR_BTNFACE)); SetTextColor(d, n->s.colored ? n->s.color : GetSysColor(COLOR_BTNTEXT));
		if (n->text && *n->text) TextOut(d, n->x + 9, n->y, n->text, lstrlen(n->text));
	}
	for (k = n->kids; k; k = k->next) r98_frames(k, d);
}

static LRESULT CALLBACK r98_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	PAINTSTRUCT p;
	R98 *n;
	HWND after = HWND_TOP;
	switch (m) {
	case WM_APP: r98_look((int)w, (int)l); return 0;
	case WM_TIMER: r98_look(E_TICK, (int)w); return 0;
	case WM_SIZE: if (r98_root && r98_root->kids && !r98_busy && w != SIZE_MINIMIZED) { r98_layout(); r98_commit(r98_root, &after); } return 0;
	case WM_GETMINMAXINFO:                                  /* not smaller than what is in it */
		if (r98_root && r98_root->wm && !IsIconic(h)) {
			RECT r = { 0, 0, r98_root->wm, r98_root->hm }, now;
			POINT *q = &((MINMAXINFO *)l)->ptMinTrackSize;
			AdjustWindowRect(&r, GetWindowLong(h, GWL_STYLE), 0); GetWindowRect(h, &now);
			q->x = min(r.right - r.left, now.right - now.left); q->y = min(r.bottom - r.top, now.bottom - now.top);
		}
		return 0;
	case WM_COMMAND:
		if (r98_busy) return 0;
		if (!l) {
			if (LOWORD(w) != IDOK || GetFocus() == h || !(n = (R98 *)GetWindowLong(GetFocus(), GWL_USERDATA))) return 0;
			if (n->type == R_INPUT || n->type == R_BUTTON) PostMessage(h, WM_APP, n->type == R_INPUT ? E_ENTER : E_CLICK, n->id);
			return 0;
		}
		if (!(n = (R98 *)GetWindowLong((HWND)l, GWL_USERDATA))) return 0;
		if (n->type == R_INPUT || n->type == R_AREA) { if (HIWORD(w) == EN_CHANGE) PostMessage(h, WM_APP, E_CHANGE, n->id); }
		else if (n->type == R_LIST) { if (HIWORD(w) == LBN_SELCHANGE) PostMessage(h, WM_APP, E_CHANGE, n->id); }
		else if (n->type == R_SELECT) { if (HIWORD(w) == CBN_SELCHANGE) PostMessage(h, WM_APP, E_CHANGE, n->id); }
		else if (HIWORD(w) == BN_CLICKED) PostMessage(h, WM_APP, E_CLICK, n->id);
		return 0;
	case WM_HSCROLL: if (l && (n = (R98 *)GetWindowLong((HWND)l, GWL_USERDATA))) r98_look(E_CHANGE, n->id); return 0;
	case WM_CTLCOLORSTATIC:
		n = (R98 *)GetWindowLong((HWND)l, GWL_USERDATA);
		SetBkColor((HDC)w, GetSysColor(COLOR_BTNFACE));
		SetTextColor((HDC)w, n && n->s.colored ? n->s.color : GetSysColor(n && n->s.off ? COLOR_GRAYTEXT : COLOR_BTNTEXT));
		return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
	case WM_PAINT: BeginPaint(h, &p); if (r98_root) r98_frames(r98_root, p.hdc); EndPaint(h, &p); return 0;
	case WM_DESTROY: PostQuitMessage(0); return 0;
	}
	return DefWindowProc(h, m, w, l);
}

static int react98(HINSTANCE inst, const char *title, int w, int h)
{
	WNDCLASS c;
	MSG m;
	RECT r = { 0, 0, 0, 0 };
	DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
	InitCommonControls();
	memset(&c, 0, sizeof c);
	c.hInstance = inst; c.hCursor = LoadCursor(0, IDC_ARROW); c.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
	c.lpfnWndProc = r98_canvas; c.lpszClassName = "React98Canvas"; RegisterClass(&c);
	c.lpfnWndProc = r98_proc; c.lpszClassName = "React98"; c.hIcon = LoadIcon(inst, MAKEINTRESOURCE(1)); RegisterClass(&c);
	r98_win = CreateWindow("React98", title, style, CW_USEDEFAULT, 0, 300, 200, 0, 0, inst, 0);
	r98_root = calloc(1, sizeof *r98_root); r98_plain(); r98_root->s = r98_next;
	r98_pass(0, 0);
	r98_widths(r98_root);
	r.right = w ? w : r98_root->wn < 560 ? r98_root->wn : r98_root->wm > 560 ? r98_root->wm : 560;
	r98_heights(r98_root, r.right);
	r.bottom = h ? h : r98_root->hn;
	AdjustWindowRect(&r, style, 0);
	SetWindowPos(r98_win, 0, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER);
	r98_look(0, 0);
	ShowWindow(r98_win, SW_SHOW);
	SetFocus(GetNextDlgTabItem(r98_win, 0, 0));
	while (GetMessage(&m, 0, 0, 0) > 0) if (!(m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) && !IsDialogMessage(r98_win, &m)) { TranslateMessage(&m); DispatchMessage(&m); }
	return 0;
}
#define RUN(title, w, h) int WINAPI WinMain(HINSTANCE i, HINSTANCE p, LPSTR c, int s) { return react98(i, title, w, h); }
#endif
