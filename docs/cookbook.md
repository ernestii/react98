# Cookbook

[react98](../README.md) | [Getting started](getting-started.md) | [Elements](elements.md) | [Layout](layout.md) | [Hooks](hooks.md) | [JSX](jsx.md) | [How it works](how-it-works.md) | **Cookbook**

Six small programs, whole. Each can be saved and built as [Getting started](getting-started.md) says. `make test` compiles all of them, and all six were started in Wine. The pictures on this page are from Wine too, so the letters, the colors and the buttons in the title bar are not those of Windows 98.

Larger ones are in [examples](../examples): a to-do list, a calculator and the flexbox. Their words are in Russian.

- [A clock](#a-clock)
- [A stopwatch](#a-stopwatch)
- [A converter](#a-converter)
- [A form](#a-form)
- [A list with a filter](#a-list-with-a-filter)
- [A drawing](#a-drawing)

## A clock

The tick only asks for another look. The time comes from Windows.

```jsx
#include <react98.h>

void App(void)
{
	SYSTEMTIME t;
	useInterval(500);
	GetLocalTime(&t);
	return (
		<Column align="center">
			<Text size={40}>{fmt("%02d:%02d:%02d", t.wHour, t.wMinute, t.wSecond)}</Text>
			<Text color={RGB(128, 128, 128)}>{fmt("%04d-%02d-%02d", t.wYear, t.wMonth, t.wDay)}</Text>
		</Column>
	);
}

RUN("Clock", 0, 0)
```

## A stopwatch

`useInterval(0)` is no timer, so a stopped one costs nothing. The time is measured with `GetTickCount`, not by counting ticks.

```jsx
#include <react98.h>

void App(void)
{
	int *running = useState(int, 0);
	DWORD *since = useState(DWORD, 0), *before = useState(DWORD, 0), ms;
	useInterval(*running ? 100 : 0);
	ms = *before + (*running ? GetTickCount() - *since : 0);
	return (
		<Column align="center">
			<Text size={40}>{fmt("%lu.%lu", ms / 1000, ms / 100 % 10)}</Text>
			<Row>
				<Button onClick={() => {
					if (*running) *before = ms; else *since = GetTickCount();
					*running = !*running;
				}}>{*running ? "Stop" : "Start"}</Button>
				<Button disabled={*running || !ms} onClick={() => { *before = 0; }}>Reset</Button>
			</Row>
		</Column>
	);
}

RUN("Stopwatch", 200, 0)
```

## A converter

Two fields that fill each other. `onChange` is only about what the user types, so they do not chase each other around.

```jsx
#include <react98.h>

static char celsius[20] = "20", fahrenheit[20] = "68";

void App(void)
{
	return (
		<Column>
			<Row>
				<Text width={70}>Celsius</Text>
				<Input bind={celsius} grow onChange={() => sprintf(fahrenheit, "%g", atof(celsius) * 9 / 5 + 32)} />
			</Row>
			<Row>
				<Text width={70}>Fahrenheit</Text>
				<Input bind={fahrenheit} grow onChange={() => sprintf(celsius, "%g", (atof(fahrenheit) - 32) * 5 / 9)} />
			</Row>
		</Column>
	);
}

RUN("Converter", 220, 0)
```

## A form

![The form: a name, a size, two groups and two buttons](wine-form.png)

*In Wine.*

The button is gray until there is a name. Labels of the same `width` make the fields stand in one line.

```jsx
#include <react98.h>

static char name[40], notes[500];
static const char *sizes[] = { "Small", "Medium", "Large" };
static int size = 1, card, gift;

void clear(void)
{
	name[0] = notes[0] = 0;
	size = 1; card = gift = 0;
}

void App(void)
{
	return (
		<Column>
			<Row>
				<Text width={40}>Name</Text>
				<Input bind={name} grow />
			</Row>
			<Row>
				<Text width={40}>Size</Text>
				<Select items={sizes} bind={size} grow />
			</Row>
			<Group title="Payment">
				<Row gap={16}>
					<Radio bind={card} value={0}>Cash</Radio>
					<Radio bind={card} value={1}>Card</Radio>
					<Space />
					<Checkbox bind={gift}>It is a gift</Checkbox>
				</Row>
			</Group>
			<Group title="Notes" grow>
				<TextArea bind={notes} grow />
			</Group>
			<Row justify="end">
				<Button onClick={clear}>Clear</Button>
				<Button disabled={!*name} onClick={() => Say(fmt("%s: %s, %s%s", name, sizes[size], card ? "card" : "cash", gift ? ", a gift" : ""))}>Order</Button>
			</Row>
		</Column>
	);
}

RUN("Order", 320, 300)
```

## A list with a filter

![The list: "pa" in the field, and Notepad, Paint and WordPad left of ten](wine-filter.png)

*In Wine.*

What is found is made anew at every look from what is in the field. There is nothing to keep in step.

```jsx
#include <react98.h>

static const char *programs[] = {
	"Calculator", "Character Map", "Explorer", "FreeCell", "Minesweeper",
	"Notepad", "Paint", "Phone Dialer", "Solitaire", "WordPad"
};
#define ALL (sizeof programs / sizeof *programs)

int has(const char *text, const char *part)
{
	int n = lstrlen(part);
	for (; *text; text++) if (!strnicmp(text, part, n)) return 1;
	return 0;
}

void App(void)
{
	static char filter[40];
	static const char *found[ALL];
	int *pick = useState(int, -1), i, n = 0;
	for (i = 0; i < ALL; i++) if (has(programs[i], filter)) found[n++] = programs[i];
	return (
		<Column>
			<Row>
				<Text>Find</Text>
				<Input bind={filter} grow onChange={() => { *pick = -1; }} />
			</Row>
			<List items={found} count={n} bind={*pick} grow />
			<Text>{n} of {ALL}{*pick >= 0 ? fmt(": %s", found[*pick]) : ""}</Text>
		</Column>
	);
}

RUN("Programs", 240, 260)
```

## A drawing

![The drawing: circles of three colors on white](wine-draw.png)

*In Wine.*

A press adds a circle, and `draw` draws all of them from the start. The `Canvas` grows in both ways: along the row by `grow`, across it by `align="stretch"` of the row.

```jsx
#include <react98.h>

typedef struct { int x, y, size, color; } Dot;
static Dot dots[300];
static int count, size = 20, color;
static const COLORREF colors[] = { RGB(0, 128, 128), RGB(128, 0, 0), RGB(255, 200, 0) };

void draw(HDC d, int w, int h, void *data)
{
	int i;
	for (i = 0; i < count; i++) {
		Dot *p = &dots[i];
		HBRUSH b = CreateSolidBrush(colors[p->color]);
		HGDIOBJ old = SelectObject(d, b);
		Ellipse(d, p->x - p->size, p->y - p->size, p->x + p->size, p->y + p->size);
		SelectObject(d, old);
		DeleteObject(b);
	}
}

void add(void)
{
	Dot dot = { mouse_x, mouse_y, size, color };
	if (count < 300) dots[count++] = dot;
}

void App(void)
{
	return (
		<Column>
			<Row>
				<Radio bind={color} value={0}>Teal</Radio>
				<Radio bind={color} value={1}>Red</Radio>
				<Radio bind={color} value={2}>Yellow</Radio>
				<Slider bind={size} min={5} max={50} grow />
			</Row>
			<Row grow align="stretch">
				<Canvas draw={draw} grow onClick={add} />
			</Row>
			<Row>
				<Text>{count} circles</Text>
				<Space />
				<Button disabled={!count} onClick={() => count--}>Undo</Button>
				<Button disabled={!count} onClick={() => { count = 0; }}>Clear</Button>
			</Row>
		</Column>
	);
}

RUN("Drawing", 360, 300)
```
