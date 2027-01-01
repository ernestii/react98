# JSX

[react98](../README.md) | [Getting started](getting-started.md) | [Elements](elements.md) | [Layout](layout.md) | [Hooks](hooks.md) | **JSX** | [How it works](how-it-works.md) | [Cookbook](cookbook.md)

`jsx98 IN.c OUT.c` reads C with JSX in it and writes C. It knows no C: it finds the elements, turns them into calls, and leaves everything else as it was. A file where the word `react98.h` does not occur, or without any JSX, comes out unchanged.

It exits with 0, with 1 when something is wrong with the JSX, and with 2 when it can't read or write a file.

## What becomes what

All of this is what `jsx98` really writes, with the spaces tidied up and without its `#line`s. A test compares them.

An element is a call. Its properties are calls before it:

```jsx
<Text color={RGB(128, 128, 128)}>{done} of {count}</Text>
```
<!-- jsx98 -->
```c
{
	Color(RGB(128, 128, 128));
	Text("%s of %s", r98_str(done), r98_str(count));
}
```

A handler is what follows an `if`. The arrow is there because you are used to it, and means nothing:

```jsx
<Button onClick={() => count++}>More</Button>
```
<!-- jsx98 -->
```c
{
	if (Button("More")) { count++; }
}
```

Hence a handler sees all the variables around it, and it runs right there. `{() => { a(); b(); }}` is several statements, and the name of a function alone is a call of it:

```jsx
<Input bind={name} onEnter={save} />
```
<!-- jsx98 -->
```c
{
	int r98_e = Input((name), sizeof (name));
	if (r98_e == ENTER) { save(); }
	if (r98_e == CHANGED) { }
}
```

A box is a block:

```jsx
<Row justify="end" gap={4}>
	<Button>OK</Button>
</Row>
```
<!-- jsx98 -->
```c
{
	Gap(4);
	Justify("end");
	Row {
		{ if (Button("OK")) { } }
	}
}
```

Conditions and loops stay what they are in C:

```jsx
<Column>
	{count == 0 && <Text>Nothing here</Text>}
	{ready ? <Line /> : "Wait"}
	{for (i = 0; i < count; i++) <Text key={i}>{fruits[i]}</Text>}
</Column>
```
<!-- jsx98 -->
```c
{
	Column {
		if (count == 0) { { Text("Nothing here"); } }
		if (ready) { { Line(); } } else { Text("%s", r98_str("Wait")); }
		{ for (i = 0; i < count; i++) { Each(i) { Text("%s", r98_str(fruits[i])); } } }
	}
}
```

## Values

`{value}` prints by its type:

| | |
|---|---|
| `char *` | the text. 0 prints nothing |
| `char` | the letter |
| `int`, `short`, `long` and other whole numbers | as an `int` |
| `unsigned`, `unsigned long` | without a sign |
| `double`, `float` | as `%g`: six digits, no zeros at the end |

For anything else there is `fmt`, as `printf`: `{fmt("%02d:%02d", minutes, seconds)}`. One value is at most 255 letters. Other pointers and whole structures can't be printed.

After `&&` there has to be an element. For words write `{ready ? "Ready" : ""}`, because `{ready && "Ready"}` is a number in C.

## Words

As in React: the ends of lines and the spaces around them become one space, and there is none at the start and the end. `{" "}` is a space where you need one. `&lt;` `&gt;` `&amp;` `&quot;` and `&nbsp;` work, though the last is an ordinary space. `%` is just a percent sign.

```jsx
<Text>
	100% of {name},
	{" "}and no more
</Text>
```
<!-- jsx98 -->
```c
{ Text("100%% of %s, and no more", r98_str(name)); }
```

Words right inside a box become a `Text` of their own.

Comments are `{/* like this */}` between elements, and `/* like this */` among the properties.

## Your own components

A function that returns `void`, with a name that starts with a capital letter. What you write on it goes to the function in the order of its parameters, whatever the names:

```jsx
<Fruit key={2} name="Pears" />
```
<!-- jsx98 -->
```c
{ Each(2) { Fruit("Pears"); } }
```

If the file has a type with the same name and `Props` at the end, the names count, the order does not, and what is missing is 0:

```jsx
typedef struct { const char *title; int wide; } CardProps;

void Card(CardProps p)
{
	return <Group title={p.title}><Text size={p.wide ? 20 : 11}>{p.title}</Text></Group>;
}

void Page(void)
{
	return <Card title="One" wide />;
}
```
<!-- jsx98 -->
```c
typedef struct { const char *title; int wide; } CardProps;

void Card(CardProps p)
{
	{ { Group(fmt("%s", r98_str(p.title))) { { Size(p.wide ? 20 : 11); Text("%s", r98_str(p.title)); } } } return; }
}

void Page(void)
{
	{ { Card((CardProps){ .title = "One", .wide = 1 }); } return; }
}
```

The function has to be declared before it is used, as everything in C.

## #line

Before each piece there is a line for the compiler that says where it came from. This is the whole of `hello.c` from [Getting started](getting-started.md):

```jsx
#include <react98.h>

void App(void)
{
	int *n = useState(int, 0);
	return (
		<Column>
			<Text>Pressed {*n} times</Text>
			<Button onClick={() => (*n)++}>Press</Button>
		</Column>
	);
}

RUN("Hello", 200, 0)
```
<!-- jsx98 -->
```c
#include <react98.h>

void App(void)
{
	int *n = useState(int, 0);
	{ 
#line 7 "my.c"
{ Column {
#line 8 "my.c"
{ Text("Pressed %s times", r98_str(*n)); }
#line 9 "my.c"
{ if (Button("Press")) {
#line 9 "my.c"
(*n)++;} }} } return; }
#line 11 "my.c"

}

RUN("Hello", 200, 0)
```

(The file was called `my.c` here.) Write `*m` instead of `*n` in the eighth line, and TinyCC says so:

```text
my.c:8: error: 'm' undeclared
```

With `tcc -g` the same numbers go into the .exe for a debugger.

## When the JSX is wrong

`jsx98` says it in the form compilers use, `file:line: error:`, so an editor can jump there. The words are in Russian.

```jsx bad
<Row>
	<button>A</button>
</Row>
```
<!-- jsx98 -->
```text
my.c:2: error: JSX: имена элементов начинаются с большой буквы: <Row>, <Button>
```

The names of elements begin with a capital letter.

```jsx bad
<Row justify="middle" />
```
<!-- jsx98 -->
```text
my.c:1: error: JSX: justify бывает start, center, end, between, around, evenly, а здесь "middle"
```

`justify` can be one of these, and here it is "middle". In `justify={variable}` nothing is checked, and an unknown word is as good as none.

```jsx bad
<Checkbox>Ready</Checkbox>
```
<!-- jsx98 -->
```text
my.c:1: error: JSX: нужно свойство bind={...} у Checkbox
```

`Checkbox` needs the property `bind`.

## What it can't do

- Your own components can't have anything between their tags.
- After `return` there is an element, or an element in brackets. `return ready && <Line />` does not work: put it into a box, or write `if (!ready) return;` before it, but after the hooks.
- An element is not a value. It can't be kept in a variable or given to a function.
- No `{...props}`, no `style`, no `className`, no `map`. A loop is a `for`.
- A property is in `"quotes"` or in `{brackets}`, and there are at most 24 of them.
- Words that end in a letter or a digit can't stand right before an element in a box: `<Row>Name <Input bind={name} /></Row>` is taken for "less than". Write `<Text>Name</Text>`.
- A percent sign in `{"quotes"}` inside of words is not safe: `{"50%"}`. Write it as it is, 50%.
- Never leave a box with `return`, `break` or `goto`. A `continue` or `break` of your own loop inside the box is fine.

Next: [How it works](how-it-works.md).
