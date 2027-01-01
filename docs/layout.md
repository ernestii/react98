# Layout

[react98](../README.md) | [Getting started](getting-started.md) | [Elements](elements.md) | **Layout** | [Hooks](hooks.md) | [JSX](jsx.md) | [How it works](how-it-works.md) | [Cookbook](cookbook.md)

There are no coordinates. Things stand in rows and columns, and react98 finds the sizes, as flexbox does in CSS. To get a feel for it, run [examples/flexbox.c](../examples/flexbox.c) and pull the window by its corner:

![The flexbox example: nine buttons in two lines](flexbox.png)

*On the real Windows 98.*

## Rows and columns

```jsx
<Column gap={10}>
	<Row>
		<Text>Name</Text>
		<Input bind={name} grow />
	</Row>
	<Row justify="end">
		<Button>OK</Button>
	</Row>
</Column>
```

| | if not said | |
|---|---|---|
| `gap` | 6 | room between the things in a box |
| `pad` | 10 for the window, 9 for a `Group`, 0 for `Row` and `Column` | room inside, on all four sides |

The window itself is a column. If there is only one box in it, that box gets the whole height.

## Along the box: justify

What to do with the room that is left, when nobody in the box grows into it.

```text
start     [A][B][C]. . . . . .
center    . . . [A][B][C]. . .
end       . . . . . . [A][B][C]
between   [A]. . . [B]. . . [C]
around    . [A]. . [B]. . [C] .
evenly    . . [A]. . [B]. . [C]. .
```

`start` if not said. In a `Row` it goes from left to right, in a `Column` from top to bottom. CSS's own words, `flex-start` and `space-between` and so on, mean the same.

## Across the box: align

`start`, `center`, `end` or `stretch`. If not said, each kind does what usually looks right:

| | |
|---|---|
| in a `Row` | everything in the middle of the height, but boxes, `List` and `TextArea` as tall as the line |
| in a `Column` | everything as wide as the column, but `Button`, `Checkbox`, `Radio` and `Canvas` as wide as they are, on the left |

`stretch` stretches all of them, except what has its own `height` in a `Row` or `width` in a `Column`. With `start`, `center` and `end` nothing is stretched. A `Line` in a `Column` always is.

There is no property for one child to stand differently from the others. Put it into a box of its own.

## Who gets the room: grow

```jsx
<Row>
	<Input bind={name} grow={2} />
	<Select items={fruits} bind={pick} grow={1} />
</Row>
```

First everybody gets the size they ask for. Then what is left is shared by the numbers: two parts to the field, one to the list. So the sizes themselves will not be 2 to 1, only what was added. `grow` without a number is 1, and 0 if not said.

`<Space />` is nothing at all with `grow={1}`. Put it before a button, and the button goes to the right.

## Who gives it back: shrink

When there is too little room, everybody who can gets smaller, and the larger ones give more. Nobody goes below their least:

| | asks for | least width | height | least height |
|---|---|---|---|---|
| `Text` | its words in one line | the longest word | its lines | the same |
| `Button` | its words and 20, or 75 | the same | its words and 10 | the same |
| `Checkbox` `Radio` | the label and 22 | the same | the label and 3 | the same |
| `Input` | 120 | 40 | one line and 8 | the same |
| `TextArea` | 200 | 60 | 5 lines and 8 | 2 lines and 8 |
| `Slider` | 150 | 50 | 28 | the same |
| `Progress` | 150 | 30 | 16 | the same |
| `List` | 150 | 50 | 110 | 40 |
| `Select` | 140 | 50 | 21 | the same |
| `Line` | 10 | the same | 2 | the same |
| `Canvas` | 0 | 20 | 0 | 20 |
| `Group` | what is in it, or its title and 20 | the same rule | what is in it and 12 for the title | |

`width` and `height` replace what an element asks for, and then it does not shrink: `shrink` is 1 if not said, and 0 along the way in which a size was given. Say it yourself to change that:

```jsx
<Row>
	<Input bind={name} width={300} shrink />
	<Text shrink={0}>These words stay in one line</Text>
</Row>
```

Like in CSS, `shrink={2}` gives twice as much as `shrink={1}` of the same size.

## The next line: wrap

```jsx
<Row wrap gap={4}>
	{for (i = 0; i < count; i++) <Button key={i}>{i + 1}</Button>}
</Row>
```

A `Row` with `wrap` goes on below when the next thing does not fit. Every line is then a row of its own: `grow`, `justify` and `align` work inside it. `gap` is also the room between the lines.

## The size of the window

`RUN(title, width, height)` is the size inside the frame. With 0 it is found from what is in the window: as wide as everything asks for, but not more than 560 unless it can't be less, and then as tall as that makes it.

The user can't make the window smaller than the least of what is in it. You can: if the numbers in `RUN` are too small, they are still obeyed, and things are cut off at the edge. If more comes in while the program runs, the window does not grow by itself.

There are no boxes that scroll. For a long list of words there is `List`, for a long text `TextArea`.

## How the sizes are found

Three walks over the tree:

1. **From the leaves up: widths.** What everything asks for, and the least it can do with.
2. **Down and up again: heights.** Every box shares its real width among what is in it, and only then is it known how many lines the words take. So heights come after widths.
3. **Down: places.** Columns share their height the same way, and everything gets its `x`, `y`, width and height.

It is done after every event and whenever the window changes its size. [test/flex.c](../test/flex.c) checks the results by coordinates.

Next: [Hooks](hooks.md).
