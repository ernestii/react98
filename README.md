# react98

A React for C on Windows 98. Components, hooks and flexbox in one header, over the real buttons and fields of the system, and a small translator for the JSX.

![A to-do list in a Windows 98 window](docs/todo.png)

A screenshot from a real Pentium II, 450 MHz, with Windows 98 Second Edition. The program is [examples/todo.c](examples/todo.c).

```jsx
#include <react98.h>

void Counter(const char *name)
{
	int *n = useState(int, 0);
	return (
		<Row>
			<Text bold>{name}: {*n}</Text>
			<Space />
			<Button onClick={() => (*n)++}>More</Button>
			<Button disabled={*n == 0} onClick={() => { *n = 0; }}>Clear</Button>
		</Row>
	);
}

void App(void)
{
	return (
		<Column>
			<Counter name="Apples" />
			<Counter name="Pears" />
		</Column>
	);
}

RUN("Fruit", 260, 0)
```

Yes, that becomes C. Each counter keeps its own number.

It was born inside Код 98, an AI code editor for Windows 98, where TinyCC builds the programs on the same old computer: the calculator in 0.2 seconds, the flexbox example in 0.8.

## Docs

- [Getting started](docs/getting-started.md): from nothing to a window
- [Elements](docs/elements.md): every one, with its properties
- [Layout](docs/layout.md): the flexbox
- [Hooks and state](docs/hooks.md): where state lives, keys, events
- [JSX](docs/jsx.md): what becomes what
- [How it works](docs/how-it-works.md): the tree and what is touched
- [Cookbook](docs/cookbook.md): six small programs, whole

## How it works

1. **JSX becomes C.** A small translator, `jsx98`, turns `<Button onClick={() => (*n)++}>More</Button>` into `if (Button("More")) { (*n)++; }`. It writes `#line` everywhere, so compiler errors and crashes point at your JSX and not at what came out of it.
2. **`App()` says what the window should look like.** It runs again after every click, key and tick.
3. **react98 compares.** The new tree is held against the last one, and only the controls that changed are touched. They are ordinary Windows controls: `BUTTON`, `EDIT`, `LISTBOX`.
4. **Flexbox puts everything in its place**, and does it again when the window is resized.

JSX is a convenience, not a must. The same counter in plain C, without the translator:

```c
void Counter(const char *name)
{
	int *n = useState(int, 0);
	Row {
		Bold(); Text("%s: %d", name, *n);
		Space();
		if (Button("More")) (*n)++;
		Disabled(*n == 0);
		if (Button("Clear")) *n = 0;
	}
}
```

The comment at the top of [react98.h](react98.h) is the reference for this way of writing.

## What there is

**Boxes**

| | |
|---|---|
| `<Row>` `<Column>` | things side by side, or one under another |
| `<Group title="...">` | a column with a frame and a title |
| `<>...</>` | no box at all, just several things together |

**Elements**

| | |
|---|---|
| `<Text>words {value}</Text>` | `{value}` prints `int`, `unsigned`, `double`, `char` and `char *`; for a format there is `{fmt("%02d", n)}` |
| `<Button onClick={...}>` | |
| `<Input bind={buffer} max={size} onChange={...} onEnter={...} />` | one line; `max` is needed when `buffer` is neither an array nor from `useBuffer` |
| `<TextArea bind={buffer} max={size} onChange={...} />` | many lines |
| `<Checkbox bind={var} onChange={...}>` | |
| `<Radio bind={var} value={1} onChange={...}>` | |
| `<Slider bind={var} min={0} max={100} onChange={...} />` | |
| `<List items={names} count={n} bind={var} onChange={...} />` | `var` is the index, -1 is nothing; `count` is needed when `names` is not an array |
| `<Select ... />` | the same, but it drops down |
| `<Progress value={n} max={100} />` | |
| `<Canvas width={200} height={100} draw={f} data={p} onClick={...} />` | `void f(HDC d, int w, int h, void *data)` draws it; a click is at `mouse_x`, `mouse_y` |
| `<Space />` | takes the free room |
| `<Line />` | |

`bind` takes the variable itself, not its address: `bind={done}`, `bind={task->done}`, `bind={*show}`.

**Properties of every box and element** (your own components take only `key`, the rest goes to them as it is)

| | |
|---|---|
| `key={id}` | for things made in a loop, and for a component with hooks that can come and go |
| `width` `height` | in pixels |
| `grow` | a share of the room that is left |
| `shrink` | a share of the room that is missing. By itself it is 1 for fields, lists and texts, and 0 for anything with a `width` or `height`. Buttons never get smaller than their words |
| `pad` `gap` | room inside a box, and between what is in it |
| `bold` `size` `color={RGB(...)}` | letters |
| `disabled` | |

**Properties of boxes**

| | |
|---|---|
| `justify` | `start` `center` `end` `between` `around` `evenly`: along the box |
| `align` | `start` `center` `end` `stretch`: across it |
| `wrap` | a `<Row>` that is too long goes on in the next line |

**Hooks**

| | |
|---|---|
| `int *n = useState(int, 0);` | any type, structs too: `useState(POINT, 3, 4)` |
| `char *b = useBuffer(200);` | bytes that stay |
| `if (useInterval(1000)) ...` | true at every tick, in milliseconds |
| `if (useEffect(number)) ...` | true once at the start, and whenever the number changes |

Also: `Say("text")` shows a message, `redraw()` asks for one more look, `RUN(title, width, height)` is the `WinMain`. A zero there means as big as it needs.

Handlers are statements that see the variables around them: `{() => (*n)++}`, `{() => { a(); b(); }}` or just `{save}`. Between tags, `{ }` takes a value, `{yes && <Tag />}`, `{yes ? <A /> : <B />}` or a whole `for` loop with JSX in it.

![Flexbox on Windows 98: nine buttons, justify between, align center, wrap](docs/flexbox.png)

[examples/flexbox.c](examples/flexbox.c): turn the knobs and pull the window by its corner.

## Build

On Windows 98, with TinyCC 0.9.27:

```bat
tcc src\jsx98.c src\jsx.c src\str.c -o jsx98.exe

jsx98 my.c out.c
tcc -I. -Itcc -Ltcc out.c -o my.exe -luser32 -lgdi32 -lcomctl32
```

On a Mac:

```sh
make             # jsx98, the translator
make test        # its tests, and every program in the docs
make examples    # the examples with MinGW-w64, for the Windows of today
make examples98 TCC="/path/to/i386-win32-tcc -B/path/to/unpacked/tcc"     # and with TinyCC, for Windows 98
```

[Getting started](docs/getting-started.md) has every step, where to get what, and what was tried where.

`make examples98` also makes two tests, `build/tcc/react.exe` and `build/tcc/flex.exe`. Run them in Windows: they go through the elements and hooks, check the flexbox by coordinates, and write `react.txt` and `flex.txt`.

## What it can't do

- Your own components cannot have anything between their tags. Give it to them as properties.
- Properties go to your component in the order of the function's parameters, whatever they are called. If there is a type called `CardProps`, `<Card name="x" />` becomes `Card((CardProps){ .name = "x" })` and the names count.
- No scrolling boxes. What does not fit gets smaller while it can, and the window will not go below that.
- No margins, percents or absolute places. No menus, no pictures except what you draw on a `<Canvas>`, and one window for a program.
- Call hooks at the top of a component, always in the same order. Never leave JSX with `return`, `break` or `goto`.
- `useEffect` watches one number and has no cleanup.
- Long words are cut: 1023 letters for a `<Text>`, 255 for a label and for one `{value}`.
- Everything is ANSI, and the fonts are asked for with the Cyrillic character set.
- The translator only looks at files that mention `react98.h`. Its error messages are in Russian: `bad.c:3: error: JSX: закрывается не тот элемент, открыт был Text`. The file and the line are clear in any language.

## What is where

| | |
|---|---|
| `react98.h` | the library |
| `src/jsx.c` | JSX into C |
| `src/jsx98.c` `str.c` `app.h` | the command around it |
| `tcc/` | what TinyCC lacks |
| `examples/` `docs/` | programs, and the rest of the words |
| `test/` | `docs.sh` compiles what is in the docs |
| `sync.sh` | takes the newest files from Код 98, where react98 is being made |

## License

MIT, see [LICENSE](LICENSE).
