/* Everything react98.h has, driven by messages, with the results written down.  Runs in Windows */
#include <react98.h>
static int mode, born, gone, effects; static FILE *out;
static int sel = 1, pick = -1, slide = 3, check, radio, order[5] = { 1, 2, 3, 4, 5 }, n = 3, hide, last_changed;
static char area[200] = "a\r\nb", field[20] = "hi";
static void draw(HDC d, int w, int h, void *p) { Rectangle(d, 2, 2, w - 2, h - 2); }
static int *counts[10];
static void Item(int id) { int *c = useState(int, id * 100); counts[id] = c; Row { Text("item %d: %d", id, *c); if (Button("+%d", id)) (*c)++; } }
void App(void)
{
	static const char *names[] = { "one", "two", "three" };
	int *top = useState(int, 7), i;
	double *half = useState(double, 0.5);
	POINT *pt = useState(POINT, 3, 4);
	if (useEffect(slide)) effects++;
	if (pt->x != 3 || pt->y != 4 || *half != 0.5 || *top < 7) fprintf(out, "BAD state\n");
	Row {
		Group("Left") {
			if (!hide) { if (Input(field, 20) == ENTER) lstrcpy(field, "entered"); }
			Checkbox("check", &check); Radio("r0", &radio, 0); Radio("r1", &radio, 1);
			if (Slider(&slide, 0, 10)) last_changed = 1;
			if (List(names, 3, &sel)) last_changed = 2;
			if (Select(names, 3, &pick)) last_changed = 3;
			Progress(slide, 10);
		}
		Grow(1);
		Column {
			for (i = 0; i < n; i++) Each(order[i]) Item(order[i]);
			Line(); Bold(); Size(20); Color(RGB(0, 0, 255)); Text("Big %d", *top);
			if (Button("Top")) ++*top;
			if (Canvas(120, 40, draw, 0)) last_changed = mouse_x;
			TextArea(area, 200);
			Text("touched %d", 0);
		}
	}
}
static HWND find(const char *cls, const char *text) { HWND h = 0; char b[100]; while ((h = FindWindowEx(r98_win, h, cls, 0))) { GetWindowText(h, b, 100); if (!text || !strcmp(b, text)) return h; } return 0; }
static void pump(void) { MSG m; while (PeekMessage(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessage(&m); } }
static void click(const char *t) { HWND h = find("Button", t); if (!h) { fprintf(out, "no button %s\n", t); return; } SendMessage(h, WM_LBUTTONDOWN, 1, 0x50005); SendMessage(h, WM_LBUTTONUP, 0, 0x50005); pump(); }
#define OK(x) fprintf(out, "%s %s\n", (x) ? "ok " : "BAD", #x)
static VOID CALLBACK go(HWND w, UINT m, UINT id, DWORD t)
{
	HWND h, a, b; char s[300]; int i;
	KillTimer(w, id);
	OK(find("Static", "item 2: 200")); click("+2"); click("+2"); OK(*counts[2] == 202 && find("Static", "item 2: 202")); OK(react98_touched == 1);
	a = find("Static", "item 2: 202"); order[0] = 3; order[2] = 1; redraw(); pump(); OK(find("Static", "item 2: 202") == a && *counts[2] == 202);     /* turned around: nothing is lost */
	h = find("Static", "item 1: 100"); order[0] = 2; n = 1; redraw(); pump(); OK(!IsWindow(h) && IsWindow(a) && !find("Static", "item 3: 300"));
	n = 3; order[0] = 1; order[1] = 2; order[2] = 3; redraw(); pump(); OK(find("Static", "item 1: 100") && *counts[2] == 202 && find("Static", "item 2: 202") == a);
	click("check"); OK(check && SendMessage(find("Button", "check"), BM_GETCHECK, 0, 0) == 1); click("check"); OK(!check && !SendMessage(find("Button", "check"), BM_GETCHECK, 0, 0));
	click("r1"); OK(radio == 1 && SendMessage(find("Button", "r1"), BM_GETCHECK, 0, 0) == 1 && !SendMessage(find("Button", "r0"), BM_GETCHECK, 0, 0));
	h = find("Edit", "hi"); SetFocus(h); SendMessage(h, WM_CHAR, '!', 0); pump(); OK(!strcmp(field, "hi!"));
	SendMessage(r98_win, WM_COMMAND, IDOK, 0); pump(); GetWindowText(h, s, 99); OK(!strcmp(field, "entered") && !strcmp(s, "entered"));
	hide = 1; redraw(); pump(); OK(!IsWindow(h)); hide = 0; redraw(); pump(); OK(find("Edit", "entered"));
	b = find("msctls_trackbar32", 0); SendMessage(b, TBM_SETPOS, 1, 8); SendMessage(r98_win, WM_HSCROLL, 0, (LPARAM)b); pump(); OK(slide == 8 && last_changed == 1 && effects == 2);
	b = find("ListBox", 0); OK(SendMessage(b, LB_GETCURSEL, 0, 0) == 1 && SendMessage(b, LB_GETCOUNT, 0, 0) == 3); SendMessage(b, LB_SETCURSEL, 2, 0); SendMessage(r98_win, WM_COMMAND, MAKELONG(0, LBN_SELCHANGE), (LPARAM)b); pump(); OK(sel == 2);
	b = find("ComboBox", 0); OK(SendMessage(b, CB_GETCURSEL, 0, 0) == -1); pick = 1; redraw(); pump(); OK(SendMessage(b, CB_GETCURSEL, 0, 0) == 1);
	click("Top"); OK(find("Static", "Big 8"));
	SendMessage(find("React98Canvas", 0), WM_LBUTTONDOWN, 1, MAKELONG(33, 5)); pump(); OK(last_changed == 33);
	OK(find("Edit", "a\r\nb"));
	i = react98_touched; redraw(); pump(); OK(react98_touched == 0);          /* nothing changed: nothing touched */
	for (i = 0; i < 300; i++) { n = i % 4; redraw(); pump(); } OK(find("Static", "item 3: 300"));
	fprintf(out, "done\n"); fclose(out); if (!strstr(GetCommandLine(), "stay")) PostQuitMessage(0);
}
int WINAPI WinMain(HINSTANCE i, HINSTANCE p, LPSTR c, int s) { out = fopen("react.txt", "w"); SetTimer(0, 0, 500, go); return react98(i, "Test", 0, 0); }
