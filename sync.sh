#!/bin/sh
# react98 grows inside Code 98.  This takes its files from there, ../code98 or the folder given:  ./sync.sh [folder]
set -e
cd "$(dirname "$0")"
from=${1:-../code98}
cp "$from/kit/react98.h" react98.h
cp "$from/src/jsx.c" src/jsx.c
cp "$from/examples/3.c" examples/todo.c
cp "$from/examples/4.c" examples/calculator.c
cp "$from/examples/5.c" examples/flexbox.c
# The tests know the examples by their names there
sed 's|examples/3\.c|examples/todo.c|g' "$from/test/jsx.c" > test/jsx.c
sed 's|, see test/react\.sh||' "$from/test/react.c" > test/react.c
cp "$from/test/flex.c" test/flex.c
chmod 644 react98.h src/jsx.c examples/*.c test/*.c
echo "taken from $from"
