# make             jsx98, the translator, for this computer
# make test        its tests, and the programs in the docs: with TinyCC and MinGW-w64, if they are there
# make examples    the examples as .exe files, with MinGW-w64: for Windows of today
# make examples98  the same with TinyCC: for Windows 98.  TCC= is a TinyCC 0.9.27 that makes Windows programs
#                  react.exe and flex.exe are tests: run them in Windows, they write react.txt and flex.txt
CC     ?= cc
CFLAGS ?= -O2
WARN    = -std=gnu99 -Wall -Wno-misleading-indentation
MINGW  ?= i686-w64-mingw32-gcc
TCC    ?= i386-win32-tcc
LIBS    = -luser32 -lgdi32 -lcomctl32
NAMES   = todo calculator flexbox

jsx98: src/jsx98.c src/jsx.c src/str.c src/app.h
	$(CC) $(CFLAGS) $(WARN) -o $@ src/jsx98.c src/jsx.c src/str.c

test: jsx98
	@mkdir -p build
	$(CC) -g $(WARN) -fsanitize=address,undefined -o build/jsxtest test/jsx.c src/jsx.c src/str.c
	build/jsxtest
	test/cli.sh
	TCC="$(TCC)" MINGW="$(MINGW)" test/docs.sh

examples: $(NAMES:%=build/gcc/%.exe)
examples98: $(NAMES:%=build/tcc/%.exe) build/tcc/react.exe build/tcc/flex.exe

# JSX into C, then UTF-8 into Windows-1251: strings on Windows 98 are in the ANSI code page
build/c/%.c: examples/%.c jsx98
	@mkdir -p build/c
	./jsx98 $< build/c/$*.utf8
	iconv -f UTF-8 -t CP1251 build/c/$*.utf8 > $@
build/c/react.c build/c/flex.c: build/c/%.c: test/%.c
	@mkdir -p build/c
	iconv -f UTF-8 -t CP1251 $< > $@

build/gcc/%.exe: build/c/%.c react98.h
	@mkdir -p build/gcc
	$(MINGW) -Os -s -I. -mwindows -o $@ $< $(LIBS)
build/tcc/%.exe: build/c/%.c react98.h tcc/commctrl.h tcc/comctl32.def
	@mkdir -p build/tcc
	$(TCC) -I. -Itcc -Ltcc -o $@ $< $(LIBS)

clean:
	rm -rf build jsx98 jsx98.exe
.PHONY: test examples examples98 clean
.PRECIOUS: build/c/%.c
