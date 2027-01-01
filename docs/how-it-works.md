# How it works

[react98](../README.md) | [Getting started](getting-started.md) | [Elements](elements.md) | [Layout](layout.md) | [Hooks](hooks.md) | [JSX](jsx.md) | **How it works** | [Cookbook](cookbook.md)

Everything is in [react98.h](../react98.h). Here is a map of it.

## The tree

`App` makes a tree. Every element and box is a node: its type, its words or its number, its style, its place. A node that is a real control also knows its window, `HWND`. A box keeps the state of the hooks called in it.

The tree is not thrown away after a look. When `App` runs again, each call looks for the node that stood here last time.

## The comparison

It is done while `App` runs, box by box. For each element react98 takes the first node in the same box that

- was not taken in this look yet,
- has the same type, a `Button` for a `Button`,
- and the same key, or none.

If there is one, it is used again, with its control and all its state. If not, a new one is made. When the box ends, the nodes nobody asked for are removed, with their controls, state and timers.

So without keys the third `Text` is the third `Text`. If one comes in before it, the words move on by one, which costs little. For a field where somebody is typing, or for state, it matters who is who, and that is what [keys](hooks.md#where-state-lives-and-keys) are for.

A node remembers the words, the number and the style it had last time. What is different is marked.

## What is touched

After the last run sizes and places are found ([Layout](layout.md)), and then the tree is walked once more. Only for what is different there is a call to Windows:

| what changed | what is called |
|---|---|
| new | `CreateWindowEx` |
| words | `SetWindowText`, or the items of a list anew |
| a number | `BM_SETCHECK`, `TBM_SETPOS`, `LB_SETCURSEL`, `CB_SETCURSEL`, `PBM_SETPOS` |
| `size`, `bold` | `WM_SETFONT` |
| `disabled` | `EnableWindow` |
| `color` | `InvalidateRect` |
| the place or the size | `SetWindowPos` |
| gone | `DestroyWindow` |

`react98_touched` says how many controls that was. In [test/react.c](../test/react.c) pressing a button that changes one number touches one control, and a look where nothing changed touches none. A `Canvas` is an exception: it is drawn anew at every look, and not counted.

The controls are those of the system:

| | |
|---|---|
| `Text`, `Line` | `STATIC` |
| `Button`, `Checkbox`, `Radio` | `BUTTON` |
| `Input`, `TextArea` | `EDIT` |
| `List` | `LISTBOX` |
| `Select` | `COMBOBOX` |
| `Slider` | `msctls_trackbar32` |
| `Progress` | `msctls_progress32` |
| `Canvas` | react98's own class |

`Row`, `Column` and `Space` are not windows at all, only numbers. The frame of a `Group` is drawn by the main window.

Tab goes from control to control in the order of the tree, as in any dialog box: the messages go through `IsDialogMessage`.

## From a click to a picture

A control tells the main window that something happened. The window does not act at once: it posts a message to itself, so the control can finish first. Then comes the look:

1. `App` with the event. The node it is about answers 1, and its handler runs.
2. `App` without an event, again if an effect was 1.
3. Sizes, places, changes in the real controls.

Why twice: in the first run a handler at the bottom may change what was already said at the top. The second run sees everything as it is now. It also means that nobody has to tell react98 what changed.

## Why errors point at the JSX

The compiler never sees your JSX, only the C that came out of it. But that C is full of `#line 9 "hello.c"`, which tells the compiler to believe that the next line is line 9 of `hello.c`. It uses these numbers in its errors. With `-g` it also writes them next to the addresses in the .exe, and a debugger that looks up the address of a crash gets a line of your JSX. Код 98 does that.

Handlers have a `#line` of their own, so in an element of several lines you get the line of the handler and not of the element.

## Limits that are in the code

| | |
|---|---|
| windows of a program | 1 |
| fonts, by size and boldness | 16, after that the first one is used |
| events that wait | 32 |
| looks in a row because of `useEffect` | 10 |
| letters in a `Text` | 1023 |
| letters in a label, a title, a value | 255 |

Next: [Cookbook](cookbook.md).
