# Elements

[react98](../README.md) | [Getting started](getting-started.md) | **Elements** | [Layout](layout.md) | [Hooks](hooks.md) | [JSX](jsx.md) | [How it works](how-it-works.md) | [Cookbook](cookbook.md)

Everything that can stand in a window. Each is given in JSX and as the C it becomes, which you can also write yourself. An unknown property is an error, and so is a tag in small letters.

## Properties everything has

| property | in C, before the element | |
|---|---|---|
| `width={n}` `height={n}` | `Width(n)` `Height(n)` | in pixels |
| `grow={n}` `shrink={n}` | `Grow(n)` `Shrink(n)` | see [Layout](layout.md) |
| `disabled={yes}` | `Disabled(yes)` | gray, and can't be pressed |
| `bold={yes}` | `Bold()` | |
| `size={n}` | `Size(n)` | height of the letters in pixels, 11 if not said. Up to 13 it is MS Sans Serif, above that Arial |
| `color={RGB(r, g, b)}` | `Color(c)` | letters of `Text`, `Checkbox`, `Radio` and the title of a `Group` (`Checkbox` and `Radio` were seen in color only in Wine). Buttons and fields keep the colors of the system |
| `pad={n}` `gap={n}` | `Pad(n)` `Gap(n)` | for boxes, see [Layout](layout.md) |
| `key={n}` | `Each(n) { ... }` | a whole number from 0 up, see [Hooks](hooks.md#where-state-lives-and-keys) |

A property without a value is 1: `<Text bold>` is `<Text bold={1}>`.

They are about the element itself and do not go down to what is inside: `<Row disabled>` does not disable its buttons, and `<Group bold>` makes only its title bold. Your own components take only `key`. Anything else written on them goes to your function.

In C these are calls, and they are about the next element or box only.

## Text

```jsx
<Text bold>{name}: {count} of {n}</Text>
```

Words that do not fit go on in the next line. What `{ }` can print is in [JSX](jsx.md#values). At most 1023 letters.

In C: `Text(format, ...)`, as `printf`.

## Button

```jsx
<Button onClick={() => count++}>More</Button>
```

`onClick` runs when it is pressed, with the mouse, Space or Enter. At least 75 pixels wide, as buttons were.

In C: `Button(format, ...)` gives 1 once, when it was pressed.

## Input

```jsx
<Input bind={name} onChange={() => { ready = 0; }} onEnter={save} />
```

One line of text, kept in your own array of `char`. By the time `onChange` or `onEnter` runs, the new text is already in it. Change the array yourself, and the field shows it.

| | |
|---|---|
| `bind` | the array. Needed |
| `max` | its size in bytes. Not needed for an array or for memory from `useBuffer`, needed for any other pointer |
| `onChange` | at every change |
| `onEnter` | at Enter |

In C: `Input(buffer, size)` gives `CHANGED`, `ENTER` or 0.

## TextArea

```jsx
<TextArea bind={notes} grow />
```

Many lines, with a scroll bar. Lines end in `\r\n`. `bind`, `max` and `onChange` are as in `Input`. Enter makes a new line, so there is no use in `onEnter`.

In C: `TextArea(buffer, size)` gives `CHANGED` or 0.

## Checkbox

```jsx
<Checkbox bind={task->done} onChange={save}>{task->text}</Checkbox>
```

`bind` is an `int`, 1 or 0. It has already turned when `onChange` runs.

In C: `Checkbox(label, &var)` gives `CHANGED` or 0. The label is ready text here, not a format: `Checkbox(fmt("Task %d", n), &done)`.

## Radio

```jsx
<Row>
	<Radio bind={size} value={1}>Small</Radio>
	<Radio bind={size} value={2}>Large</Radio>
</Row>
```

Those with the same variable belong together, wherever they stand. `bind` and `value` are needed, `onChange` is not.

In C: `Radio(label, &var, value)` gives `CHANGED` or 0.

## Slider

```jsx
<Slider bind={volume} min={0} max={100} onChange={save} />
```

From `min` to `max`, 0 and 100 if not said, both within the 16 bits of a `short`. `onChange` runs all the way while it is being dragged.

In C: `Slider(&var, min, max)` gives `CHANGED` or 0.

## List

```jsx
<List items={fruits} bind={pick} grow />
```

| | |
|---|---|
| `items` | an array of `const char *`. Needed |
| `count` | how many. Not needed if `items` is an array and all of it is to be shown |
| `bind` | an `int`: which one is picked, from 0. -1 is none. Needed |
| `onChange` | another one was picked |

In C: `List(items, count, &var)` gives `CHANGED` or 0.

## Select

```jsx
<Select items={fruits} count={2} bind={pick} onChange={save} />
```

The same as `List`, but it drops down.

In C: `Select(items, count, &var)`.

## Progress

```jsx
<Progress value={part} max={200} />
```

`max` is 100 if not said.

In C: `Progress(value, max)`.

## Canvas

```jsx
<Canvas width={200} height={100} draw={draw} data={tasks} onClick={() => { n = mouse_x; }} />
```

A place to draw on. Your function gets a clean white picture, and it is shown when you are done, so nothing flickers:

```c
void circle(HDC d, int w, int h, void *data)
{
	Ellipse(d, 0, 0, w, h);
}
```

| | |
|---|---|
| `draw` | `void f(HDC d, int w, int h, void *data)`. Needed |
| `data` | any pointer, comes to `draw` as it is. 0 if not said |
| `width` `height` | without them and without `grow` it has no size at all |
| `onClick` | the left button went down, at `mouse_x`, `mouse_y` from its corner |

It is drawn anew after every event, so keep `draw` quick, and give back the pens and brushes you make.

In C: `Canvas(w, h, draw, data)` gives 1 when it was pressed.

## Space and Line

```jsx
<Row>
	<Button>Left</Button>
	<Space />
	<Button>Right</Button>
</Row>
```

`<Space />` takes all the room that is left. With a `width`, `height` or `grow` it takes that. `<Line />` is the etched line, always horizontal.

In C: `Space()`, `Line()`.

## Boxes

```jsx
<Group title="Size" grow>
	<Row gap={10} justify="end">
		<Button>OK</Button>
		<Button>Cancel</Button>
	</Row>
</Group>
```

| | |
|---|---|
| `<Row>` | side by side |
| `<Column>` | one under another |
| `<Group title="...">` | a `Column` with a frame |
| `<>...</>` | no box, only brackets |

They also take `justify` and `align`, and a `Row` takes `wrap`: [Layout](layout.md).

In C: `Row { }`, `Column { }`, `Group("Size") { }`. Each of these is a `for` loop inside, so never leave one with `return`, `break` or `goto`.

## Not an element, but useful

| | |
|---|---|
| `Say(text)` | a message with an OK button |
| `redraw()` | asks for one more look, for when something changed outside of an event |
| `fmt(format, ...)` | text on the spot, as `sprintf`. At most 255 letters. There are 16 places for such texts, shared with every `{value}`, and then the first one is used again |
| `mouse_x` `mouse_y` | where the `Canvas` was pressed |
| `react98_touched` | how many real controls the last look changed |

Next: [Layout](layout.md).
