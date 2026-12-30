# ouroboros 輪

<img align="left" width="214" src="img/rings.gif" alt="two square rings of 16 cells sharing one black cell. the rings turn, and new numbers are written into the black cell">

a very small computer that doesn't exist.

it has two rings, `a` and `b`. each has 16 cells, and they share one: the black cell in the middle. it's called the crossing, or `x`.

that makes 31 cells. there is no other memory.

this repo has the machine and an assembler for it, both in c.

<br clear="left">

## turning keeps 回

<img align="left" width="214" src="img/turn.png" alt="a row of cells before and after a turn: every number moves one place, and 4 replaces 5 in the black cell">

turn a ring and all its numbers move along. a new one arrives at `x`.

the old one is now next door, at `a:1`. turn back to get it again.

<br clear="left">

## writing eats 食

<img align="left" width="214" src="img/write.png" alt="a snake with an open mouth about to eat the number 5, while 9 waits above to take its place">

you can only write at `x`. whatever was there is gone.

want to keep it? turn first, then write.

<br clear="left">

## a program 例

count from 3 to 1:

<img width="478" src="img/count.gif" alt="the program running one line at a time. the counter waits in a:1 while x becomes the digit to send. the screen shows 321">

the counter waits in `a:1` while `x` is busy being a digit.

## try it 動

you need a c compiler.

```sh
cc -o nob nob.c
./nob
./build/asm examples/hello.asm build/hello.rom
./build/ouroboros build/hello.rom
```

press ctrl+d to stop. there are more programs in [examples](examples).

## all the words 語

| | |
|---|---|
| `turn a, 1` | turn a ring. -1 goes the other way |
| `lit 9` | x becomes 9 |
| `get a:1` | x becomes a copy of a:1 |
| `sto a:1` | a:1 becomes a copy of x |
| `add` `sub` `mul` `div` `and` `lt` | x with a cell, or with a number from 0 to 255 |
| `jmp loop` | go to loop |
| `jnz loop` | go to loop if x isn't 0 |
| `call name` | run a function. x waits for it in b:1 |
| `ret` | go back. b:1 becomes x |
| `wait` | sleep until a key comes, then x becomes the key |
| `send 0` | send x to the console |
| `load text` | x becomes the word at text + x |
| `str "hi\n"` | text, with a 0 at the end |
| `dw 5, 10` | plain numbers |
