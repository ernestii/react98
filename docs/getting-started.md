# Getting started

[react98](../README.md) | **Getting started** | [Elements](elements.md) | [Layout](layout.md) | [Hooks](hooks.md) | [JSX](jsx.md) | [How it works](how-it-works.md) | [Cookbook](cookbook.md)

A program goes through two steps: `jsx98` turns its JSX into C, and a C compiler makes the .exe. Here is a program to start with. Save it as `hello.c`:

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

`App` says what is in the window. `RUN` makes the `WinMain`: a title, a width and a height, where 0 means as big as it needs.

## On Windows 98

1. Get TinyCC 0.9.27 for Windows, `tcc-0.9.27-win32-bin.zip`, from [its download page](https://download.savannah.gnu.org/releases/tinycc/), and unpack it. Put its folder in the `PATH`, or write the whole path instead of `tcc` below.
2. Get this repository there, and go to its folder in an MS-DOS window.
3. Build the translator. Once is enough:

   ```bat
   tcc src\jsx98.c src\jsx.c src\str.c -o jsx98.exe
   ```

4. Build the program:

   ```bat
   jsx98 hello.c out.c
   tcc -I. -Itcc -Ltcc out.c -o hello.exe -luser32 -lgdi32 -lcomctl32
   ```

5. Run `hello.exe`.

`-I.` finds `react98.h`. `-Itcc` and `-Ltcc` find the two small files that TinyCC's own package lacks. TinyCC sees the `WinMain` and makes a program without an MS-DOS window.

Write the program in Notepad and all is well: it saves text in the system's own code page, and that is what the strings of a program must be in. The `examples` here are in UTF-8 with Russian words, so they have to be converted to Windows-1251 first.

## On a Mac, for Windows 98

You need a TinyCC that runs on your computer and writes programs for Windows. It comes out of its source, `tcc-0.9.27.tar.bz2` on the same page:

```sh
cd tcc-0.9.27
printf '#define TCC_VERSION "0.9.27"\n#define TCC_LIBTCC1 "libtcc1-32.a"\n' > config.h
cc -O1 -w -DONE_SOURCE -DTCC_TARGET_PE -DTCC_TARGET_I386 tcc.c -o i386-win32-tcc
```

The headers and libraries are in the .zip for Windows from above. Unpack it and point `-B` at it:

```sh
make jsx98
./jsx98 hello.c out.c
i386-win32-tcc -B/path/to/unpacked/tcc -I. -Itcc -Ltcc out.c -o hello.exe -luser32 -lgdi32 -lcomctl32
```

If there are letters outside of ASCII in your strings, put `iconv -f UTF-8 -t CP1251 out.c > ansi.c` between the two.

`make examples98 TCC="i386-win32-tcc -B/path/to/unpacked/tcc"` builds all the examples this way, and the two tests that run in Windows.

## On a Mac, for the Windows of today

With MinGW-w64, `brew install mingw-w64`:

```sh
make jsx98
./jsx98 hello.c out.c
i686-w64-mingw32-gcc -I. -mwindows out.c -o hello.exe -luser32 -lgdi32 -lcomctl32
```

or `make examples` for the examples. Programs made this way do not start on Windows 98: Homebrew's MinGW-w64 links them to the newer C library, and 98 has only `msvcrt.dll`. The 32 bits are not a choice, react98 keeps pointers in `GetWindowLong`.

## What was run where

| | |
|---|---|
| Programs and the flexbox test on a real Windows 98 SE | yes, with the same TinyCC 0.9.27. The programs were built there by Код 98, which calls the translator and the compiler for you |
| The commands for Windows 98 above, typed by hand | in Wine, set to Windows 98. Not on the real one yet |
| Both ways of building on a Mac | yes, and the programs were run in Wine |
| Linux | not tried. `jsx98` is plain C, so there is little to go wrong |

Next: [Elements](elements.md).
