#!/bin/sh
# Everything in the docs that can be compiled is compiled.  What counts as what, among the ``` blocks:
#   jsx or c with RUN( in it      a whole program
#   jsx or c without it           a piece: elements, statements or functions; it is put into a program, next to the variables below
#   jsx bad                       must not go through jsx98
#   any, after <!-- jsx98 -->     what jsx98 says to the block before: compared, spaces aside; #line too, if the block has it
# TCC and MINGW are the compilers.  Without them the JSX is only translated.
cd "$(dirname "$0")/.." || exit 1
root=$PWD; dir=build/docs
rm -rf $dir; mkdir -p $dir
fail() { echo "docs: $at: $1"; [ -s said ] && cat said; exit 1; }
have() { [ -n "$1" ] && command -v "${1%% *}" > /dev/null; }

awk -v dir=$dir '
	/^<!-- jsx98 -->/ { answer = 1; next }
	/^```/ && !inside { inside = 1; file = ""; kind = substr($0, 4)
		if (answer) kind = "answer"
		if (kind ~ /^(jsx|c|jsx bad|answer)$/) { file = sprintf("%s/%03d", dir, ++n); sub(/ /, "-", kind); printf "%03d %s %s:%d\n", n, kind, FILENAME, FNR > (dir "/list"); printf "" > file }
		answer = 0; next }
	/^```/ { inside = 0; if (file) close(file); next }
	inside && file { print > file }
' README.md docs/*.md

before='#include <react98.h>
typedef struct { int id, done; char text[80]; } Task;
static Task tasks[5], *task = tasks;
static char name[40], notes[2000];
static const char *fruits[] = { "Apple", "Pear", "Plum" };
static int done, size = 2, volume = 30, pick = -1, count = 3, ready = 1, part = 40, i, n;
static void save(void) { }
static void Fruit(const char *name) { }
static void draw(HDC d, int w, int h, void *data) { }'
strip() { if grep -q '^#line' "$2"; then cat "$1"; else grep -v '^#line' "$1"; fi | tr -d ' \t\n'; }

cd $dir || exit 1
programs=0; pieces=0; answers=0; with=
have "$TCC" && with="TinyCC"; have "$MINGW" && with="$with${with:+ and }MinGW-w64"
while read -r block kind at; do
	case $kind in
	answer)
		[ "$(strip said "$block")" = "$(strip "$block" "$block")" ] || { : > wrong; cp said wrong; : > said; echo "docs: $at: jsx98 says something else:"; cat wrong; exit 1; }
		answers=$((answers + 1)); continue ;;
	jsx-bad)
		{ printf '/* react98.h */ '; cat "$block"; } > my.c
		"$root/jsx98" my.c out.c 2> said && fail "this should not be possible"
		continue ;;
	esac
	if grep -q 'RUN(' "$block"; then cp "$block" my.c; programs=$((programs + 1))
	else
		{ echo "$before"
		if grep -q '^[<{]' "$block" && ! grep -q '^{$' "$block"; then printf 'void App(void)\n{\n\treturn (\n<Column>\n'; cat "$block"; printf '</Column>\n\t);\n}\n'
		elif grep -q '^{$' "$block"; then cat "$block"; printf 'void App(void) { }\n'
		else printf 'void App(void)\n{\n'; cat "$block"; printf '}\n'; fi
		echo 'RUN("Piece", 0, 0)'; } > my.c
		pieces=$((pieces + 1))
	fi
	: > said
	"$root/jsx98" my.c out.c 2> said || fail "jsx98"
	iconv -f UTF-8 -t CP1251 out.c > ansi.c || fail "a letter that Windows-1251 does not have"
	if have "$TCC"; then (cd "$root" && $TCC -I. -Itcc -Ltcc -o "$dir/$block.exe" $dir/ansi.c -luser32 -lgdi32 -lcomctl32) > said 2>&1 && [ ! -s said ] || fail "TinyCC"; fi
	if have "$MINGW"; then $MINGW -fsyntax-only -I"$root" ansi.c > said 2>&1 && [ ! -s said ] || fail "MinGW-w64"; fi
	# What jsx98 says, for an answer that may follow
	if grep -q 'RUN(' "$block"; then cp out.c said
	else { printf '/* react98.h */ '; cat "$block"; } > my.c; "$root/jsx98" my.c more; sed '1s|^/. react98.h ./ ||' more > said; fi
done < list
if [ "$with" ]; then did="compiled with $with"; else did="translated, no compiler to go on"; fi
echo "docs: $programs programs and $pieces pieces $did, $answers answers of jsx98 compared"
