/* The flexbox of react98 by numbers: every box must stand exactly where it should.  Runs in Windows, writes flex.txt */
#include <react98.h>
static int mode; static FILE *out; static int bad;
static const char *ways[] = { "start", "center", "end", "between", "around", "evenly" }, *sides[] = { "start", "center", "end", "stretch" };
static int j, a, wrap, n = 3, grow;
static char text[50] = "x", area[50] = "y"; static int pick, sel; static const char *names[] = { "one", "two" };
static void draw(HDC d, int w, int h, void *p) { }
static void Box(int w, int h) { Canvas(w, h, draw, 0); }
void App(void)
{
	int i;
	switch (mode) {
	case 0: Justify(ways[j]); Gap(10); Height(50); Row { for (i = 0; i < n; i++) Box(50, 20); } break;
	case 1: Align(sides[a]); Gap(10); Height(60); Row { Box(50, 20); Canvas(50, 0, draw, 0); Grow(1); Input(text, 50); } break;
	case 2: Wrap(wrap); Gap(10); Row { for (i = 0; i < n; i++) { if (grow) Grow(1); Box(90, 20); } } break;
	case 3: Gap(10); Row { Width(300); Input(text, 50); Width(200); List(names, 2, &sel); Input(area, 50); } break;
	case 4: Gap(10); Row { Width(300); Shrink(1); Input(text, 50); Width(300); Shrink(2); Input(area, 50); } break;
	case 5: Height(200); Align(sides[a]); Justify(ways[j]); Gap(10); Column { Box(50, 20); Box(80, 30); } break;
	case 6: Gap(0); Row { for (i = 0; i < 2; i++) Each(i) { Grow(i + 1); Button("b"); } } break;
	case 7: Gap(10); Column { Box(50, 150); List(names, 2, &sel); TextArea(area, 50); } break;
	case 8: Gap(10); Row { Text("some quite long words that do not fit into the window at all and have to go on below in the next line"); Button("Button"); } break;
	case 10: Wrap(1); Align(sides[a]); Gap(10); Row { for (i = 0; i < n; i++) Box(90, 20); } break;
	case 9: Gap(10); Row { Box(50, 20); Space(); Box(50, 20); } break;
	}
}
static R98 *kid(int i) { R98 *k = r98_root->kids->kids; while (i--) k = k->next; return r98_core(k); }
static void look(int m) { MSG q; mode = m; redraw(); while (PeekMessage(&q, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&q); DispatchMessage(&q); } }
static void at(const char *what, int i, int x, int y, int w, int h)     /* -1: any */
{
	R98 *k = kid(i); RECT r = { 0, 0, 0, 0 };
	int ok = (x < 0 || k->x == x) && (y < 0 || k->y == y) && (w < 0 || k->w == w) && (h < 0 || k->h == h);
	if (k->hwnd) { GetWindowRect(k->hwnd, &r); MapWindowPoints(0, r98_win, (POINT *)&r, 2); if (r.left != k->x || r.top != k->y || r.right - r.left != k->w) ok = 0; }
	fprintf(out, "%s %s [%d]: %d,%d %dx%d", ok ? "ok " : "BAD", what, i, k->x, k->y, k->w, k->h); if (!ok) { fprintf(out, "  want %d,%d %dx%d", x, y, w, h); bad++; } fprintf(out, "\n");
}
#define OK(x) { int good = (x) != 0; fprintf(out, "%s %s\n", good ? "ok " : "BAD", #x); bad += !good; }
static VOID CALLBACK go(HWND w, UINT m, UINT id, DWORD t)
{
	RECT c, r; int i;
	KillTimer(w, id); GetClientRect(r98_win, &c); OK(c.right == 420 && c.bottom == 300);    /* 400 x 280 inside */
	/* three of 50 with gaps of 10: 170, 230 are free; in the middle of a height of 50 */
	j = 0; look(0); at("start", 0, 10, 25, 50, 20); at("start", 2, 130, 25, 50, 20);
	j = 1; look(0); at("center", 0, 125, 25, 50, 20); at("center", 1, 185, 25, 50, 20);
	j = 2; look(0); at("end", 2, 360, 25, 50, 20);
	j = 3; look(0); at("between", 0, 10, 25, 50, 20); at("between", 1, 185, 25, 50, 20); at("between", 2, 360, 25, 50, 20);
	j = 4; look(0); at("around", 0, 48, 25, 50, 20); at("around", 1, 184, 25, 50, 20);
	j = 5; look(0); at("evenly", 0, 67, 25, 50, 20); at("evenly", 1, 184, 25, 50, 20); at("evenly", 2, 301, 25, 50, 20);
	n = 1; j = 3; look(0); at("between, alone", 0, 10, 25, 50, 20); n = 0; look(0); n = 3;
	a = 0; look(1); at("align start", 0, 10, 10, 50, 20); at("grow", 2, 130, 10, 280, -1);
	a = 1; look(1); at("align center", 0, 10, 30, 50, 20); a = 2; look(1); at("align end", 0, 10, 50, 50, 20);
	a = 3; look(1); at("stretch, own height", 0, 10, 10, 50, 20); at("stretch", 1, 70, 10, 50, 60); at("stretch a field", 2, 130, 10, 280, 60);
	n = 9; wrap = 1; grow = 0; look(2); at("wrap", 3, 310, 10, 90, 20); at("wrap", 4, 10, 40, 90, 20); at("wrap", 8, 10, 70, 90, 20);
	grow = 1; look(2); at("wrap, grow", 0, 10, 10, 92, 20); at("wrap, grow", 3, 317, 10, 93, 20); at("wrap, grow", 8, 10, 70, 400, 20);
	grow = 0; wrap = 0; look(2); at("no wrap", 4, 410, -1, 90, 20);
	n = 5; wrap = 1; a = 1; look(10); at("wrap, center", 0, 10, 125, 90, 20); at("wrap, center", 4, 10, 155, 90, 20); a = 2; look(10); at("wrap, end", 4, 10, 270, 90, 20); a = 3; look(10); at("wrap, stretch", 4, 10, 155, 90, 20); a = 0; look(10); at("wrap, start", 4, 10, 40, 90, 20);
	look(3); at("own widths stay", 0, 10, -1, 300, -1); at("own widths stay", 1, 320, -1, 200, -1); at("the free one gives", 2, 530, -1, 40, -1);
	look(4); at("shrink 1", 0, 10, -1, 230, -1); at("shrink 2", 1, 250, -1, 160, -1);
	j = 1; a = 1; look(5); at("column center", 0, 185, 80, 50, 20); at("column center", 1, 170, 110, 80, 30);
	j = 2; a = 2; look(5); at("column end", 1, 330, 180, 80, 30); j = 3; a = 0; look(5); at("column between", 1, 10, 180, 80, 30);
	look(6); OK(kid(0)->x == 10 && kid(1)->x == 10 + kid(0)->w && kid(1)->x + kid(1)->w == 410 && kid(1)->w > kid(0)->w + 50);      /* keys do not hide grow */
	look(7); OK(kid(1)->h < 110 && kid(1)->h >= 40 && kid(2)->y + kid(2)->h == 290 && kid(0)->h == 150);                             /* too much: the lists give */
	look(8); OK(kid(0)->h > kid(0)->th && kid(1)->x + kid(1)->w <= 410 && kid(1)->w >= 75 && r98_root->kids->hn >= kid(0)->h);
	look(9); at("space", 2, 360, -1, 50, 20);
	look(8); SetWindowPos(r98_win, 0, 0, 0, 10, 10, SWP_NOMOVE | SWP_NOZORDER); GetClientRect(r98_win, &c); OK(c.right == r98_root->wm && c.right >= 20 + 10 + 75 + kid(0)->tm);
	OK(kid(1)->x + kid(1)->w <= c.right); GetWindowRect(r98_win, &r); SetWindowPos(r98_win, 0, 0, 0, 800, 600, SWP_NOMOVE | SWP_NOZORDER); look(8); OK(kid(0)->h == kid(0)->th);
	for (i = 0; i < 400; i++) { n = i % 10; j = i % 6; a = i % 4; wrap = i & 1; grow = i / 3 & 1; SetWindowPos(r98_win, 0, 0, 0, 100 + i * 7 % 600, 80 + i * 13 % 500, SWP_NOMOVE | SWP_NOZORDER); look(i % 10); }
	fprintf(out, bad ? "%d BAD\n" : "flex: all fine\n", bad); fclose(out); PostQuitMessage(0);
}
int WINAPI WinMain(HINSTANCE i, HINSTANCE p, LPSTR c, int s) { out = fopen("flex.txt", "w"); SetTimer(0, 0, 300, go); return react98(i, "Flex", 420, 300); }
