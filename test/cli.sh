#!/bin/sh
# jsx98 as a command: names of files, line numbers, exit codes
cd "$(dirname "$0")/.." && mkdir -p build/cli && cd build/cli || exit 1
no() { echo "cli: $1"; exit 1; }
printf '#include <react98.h>\nvoid App(void)\n{\n\treturn <Text>Hi</Text>;\n}\nRUN("a", 0, 0)\n' > ok.c
../../jsx98 ok.c out.c || no "a good program"
grep -q '^#line 4 "ok.c"$' out.c || no "#line has no name of the file"
grep -q 'prog\.c' out.c && no "prog.c is still there"
printf 'int main(void) { return 1 < 2; }\n' > plain.c
../../jsx98 plain.c out.c && cmp -s plain.c out.c || no "plain C has changed"
printf '#include <react98.h>\n\nvoid App(void) { return <Row><Text>a</Row>; }\n' > bad.c
said=$(../../jsx98 bad.c out.c 2>&1); [ $? = 1 ] || no "exit code of an error"
case $said in 'bad.c:3: error: JSX: '*) ;; *) no "the error says: $said" ;; esac
../../jsx98 missing.c out.c 2> /dev/null; [ $? = 2 ] || no "exit code without a file"
echo "cli: all tests passed"
