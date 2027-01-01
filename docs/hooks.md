# Hooks and state

[react98](../README.md) | [Getting started](getting-started.md) | [Elements](elements.md) | [Layout](layout.md) | **Hooks** | [JSX](jsx.md) | [How it works](how-it-works.md) | [Cookbook](cookbook.md)

`App` runs again after every event, so its ordinary variables are forgotten every time. What has to stay can be a `static` variable, which is fine when there is one of it. A hook gives every place on the screen its own.

## useState

```c
int *n = useState(int, 0);
double *half = useState(double, 0.5);
POINT *at = useState(POINT, 3, 4);
```

A type and its first value, and you get a pointer. The value stays where it is, so change it through the pointer: `(*n)++`, `at->x = 10`. In `bind` write `bind={*n}`.

Any type will do except an array. For that there is the next one.

## useBuffer

```jsx
void Field(const char *label)
{
	char *text = useBuffer(40);
	return (
		<Row>
			<Text width={60}>{label}</Text>
			<Input bind={text} grow />
		</Row>
	);
}
```

So many bytes, zeros at first. `Input` and `TextArea` know how large it is.

## useInterval

```c
int *seconds = useState(int, 0);
if (useInterval(1000)) (*seconds)++;
```

1 at every tick, so many milliseconds apart. 0 stops it, another number starts it anew: `useInterval(*running ? 100 : 0)`.

A tick is not a clock. Windows 98 counts in steps of 55 ms, and when the program is busy a tick comes late, or several become one. To know how much time has passed, ask `GetTickCount()`.

## useEffect

```c
int *page = useState(int, 1);
if (useEffect(*page)) save();
```

1 the first time, and then whenever the number is not what it was. It is one whole number, and there is nothing to clean up after it. After an effect `App` runs once more, as the effect may have changed something.

## The order of hooks

A hook has no name. react98 knows it by its turn: the first one called in a box, the second one, and so on. Therefore:

- call them at the top of a component, before any `return`;
- never inside an `if` or a loop;
- the same ones in the same order, every time.

If the order changes, a hook gets the memory of another one, which may even be too small for it. Nothing checks this.

## Where state lives, and keys

State belongs to **the box that the hook was called in**. A component makes no box of its own, so at its top that is the box it stands in. Two counters in one column keep their numbers in that column: the first hook is the first counter's, the second is the second's.

That is fine until one of them goes away. Then the other becomes the first, and finds the wrong number. `key` helps: it puts a box around the component, known by that number, and the state lives in there.

```jsx
#include <react98.h>

void Counter(const char *name)
{
	int *n = useState(int, 0);
	return <Row><Text>{name}: {*n}</Text><Button onClick={() => (*n)++}>More</Button></Row>;
}

void App(void)
{
	static int show = 1;
	return (
		<Column>
			<Checkbox bind={show}>Apples</Checkbox>
			{show && <Counter key={1} name="Apples" />}
			<Counter key={2} name="Pears" />
		</Column>
	);
}

RUN("Keys", 200, 0)
```

Without the keys, hiding the apples would give their number to the pears. With them the pears keep theirs. The apples start from zero when they are back: when a box goes, its state goes with it, and its timers stop.

So give a `key`

- to everything made in a loop, if it can move or go: `key={task->id}`, a number that belongs to the thing and not to its place;
- to a component with hooks that is not always there.

Keys are whole numbers from 0 up. Two things with the same key in one box are told apart only by their order.

## Events, and the second look

What happens after a click:

1. **`App` runs to hear about it.** This time `Button` is 1 for the one that was pressed, and its `onClick` runs. All the others are 0.
2. **`App` runs again to see what there is now.** No events this time. If a `useEffect` was 1, it runs once more, up to ten times in a row.
3. What came out is compared with the window, and the window is changed.

So `App` runs at least twice for every event, and it has to be harmless to run. Change things in handlers, in `if (useInterval(...))` and in `if (useEffect(...))`, and not just like that on the way.

There is no `setState`. You change a variable, and the second look sees it.

If something changes from outside, in a message you handle yourself for example, call `redraw()`.

While a handler is busy or `Say` is on the screen, up to 32 new events wait for their turn. The rest are lost.

Next: [JSX](jsx.md).
