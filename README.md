# MyLISP64

A LISP-1 interpreter for the **Commodore 64 with a REU** (RAM Expansion Unit, 512 KB or more).

MyLISP64 is a port of [MyLISP](https://github.com/dfernande132/MyLISP), which was written in
Pascal for the Sinclair QL and later ported to C for the ZX Spectrum Next and the MEGA65
(MyLISP65). This is that C code brought to the C64 — **the same language**, not a variant.

It is built as an engine for computer algebra: it favours mathematical exactness over
convenience, strict lexical scope, and type safety over silent coercion.

**The CAS written for MyLISP runs on MyLISP64 without a single change.** `CAS.LSP` in
`EXAMPLES/` is the same file, byte for byte, that runs on the QL, the Next and the MEGA65 — see
[MyLISP-CAS](https://github.com/dfernande132/MyLISP-CAS).

![MyLISP64 running on a C64](SCREENSHOT/banner.png)

---

## Requirements

- A Commodore 64 (or a C64 Ultimate, or VICE) with a **REU of at least 512 KB**. Without a REU the
  interpreter says so and returns to BASIC.
- A disk drive on device 8. The disk image is a `.d64`.

Tested on VICE and on a **C64 Ultimate**. **Not tested on a real 1541 drive or a real REU.**

---

## Quick start

Mount `MYLISP64.D64` in drive 8 and:

```
LOAD"MYLISP64",8
RUN
```

At the `>` prompt, load any example with the interpreter's own `LOAD` — not BASIC's:

```lisp
(LOAD "SORT.LSP")
(LOAD "CAS.LSP")
(LOAD "PCAS.LSP")     ; needs CAS.LSP loaded first
```

Every expression in the file is evaluated and its result printed:

![Loading ORDEN.LSP](SCREENSHOT/load.png)

`(DIR)` lists the `.LSP` and `.MLS` files on the disk; `(SAVE "NAME.MLS")` writes an image of the
whole session and `(RESTORE "NAME.MLS")`, typed at the prompt, brings it back. `HELP` shows the built-in
reference, `(STATUS)` reports heap, symbol and string usage and the CPU speed, and `BYE` exits
to BASIC. `HELP`, `TURBO` and `BYE` are typed without parentheses — they are commands, not LISP
forms.

A session: `(STATUS)`, `(CLEAN)`, then a recursive factorial defined across three lines and called:

![STATUS, CLEAN, and defining and calling a recursive factorial](SCREENSHOT/defun.png)

Note the `..` continuation prompt: an expression can span as many lines as it needs, and is
only parsed once the parentheses balance.

`HELP` prints the reference from `HELP.INI`, a page at a time:

![The HELP command](SCREENSHOT/HELP.png)

---

## Speed, and the TURBO command

A C64 runs at 1 MHz and every cell access goes through the REU, so big programs are slow on a
stock machine.

The start-up screen shows the CPU speed, **measured** by a short timing loop rather than assumed.
On a C64 Ultimate, the `TURBO` command raises it to 64 MHz when the Ultimate's turbo mode is set to
*Turbo Enable Bit* or *U64 Turbo Registers*. In *Manual* mode the speed is fixed by the Ultimate's
menu and a program cannot change it; `TURBO` says so. The speed is left as it is when you exit.

---

## What's in this repository

```
MYLISP64.PRG    the interpreter, ready to run
MYLISP64.D64    disk image with the interpreter, the data files and every example
BANNER.INI      the start-up logo, as editable text
HELP.INI        the text shown by the HELP command
EXAMPLES/       the example programs, as plain .LSP text
DOCS/           technical reference
SOURCE/         the interpreter's source code, Makefile and linker script
SCREENSHOT/     screenshots used in this page
```

The `.LSP` files in `EXAMPLES/` are byte for byte the same as the ones inside the disk image.

### If you use MYLISP64.PRG on your own disk

The logo and the help text live **on the disk**, not inside the binary. Copy `BANNER.INI` and
`HELP.INI` next to `MYLISP64.PRG` and everything works as on the supplied image. Without them
the interpreter still runs normally — it just prints its name as plain text instead of the logo,
and `HELP` reports the missing file.

Both are ordinary text and you are meant to edit them. Two rules: keep the line endings as
they are (**CR**, the Commodore convention — a Windows editor that saves CRLF will double
every line), and keep the marker in column 0. A line starting with `#` is block art, where
each `#` becomes a solid cell and `~` switches to the accent colour; `*` makes the whole line
a section heading; `=` makes it a title. The marker itself is never printed.

The screen is the C64's native **40 columns**.

---

## Building from source

`SOURCE/` holds everything needed to build `MYLISP64.PRG`: the C sources, one assembler file
(`reu_celda.s`, the two hot paths of the REU access), the `Makefile`, the linker script
`c64-mylisp64.scm` and two small Python scripts (`unir_prg.py`, which joins the linker's two
output files into the PRG, and `libres.py`, which reports the free bytes). It is built with the
**Calypsi 6502 tools (5.18)** — `cc6502`, `as6502`, `ln6502` — which are not included — and
Python 3.

```
make                 English messages (default)
make IDIOMA=es       Spanish messages
make PERFIL=1        adds diagnostics to (STATUS): disk, GC and REU timing and transfers
make clean
```

After linking, `ln6502.lst` gives the size per object and how full the program regions are, and
`libres.py` prints the free bytes. The linker script puts `cstack` (4096 bytes) alone in
`$C000-$CFFF`. The code of the disk module (`DIR`, `SAVE`, `RESTORE`) is placed in a second area,
`$A000-$B4FF`, and the line and disk buffers sit in `$B500-$BFFF`: that is the RAM under the BASIC
ROM, so the interpreter switches BASIC out on start-up and back in on exit. The `prg` output format
accepts only one program area, so the linker writes two raw files and `unir_prg.py` makes the PRG. Without a REU of at least 512 KB it prints a message and returns to BASIC. `DOCS/TECHNICAL_REFERENCE.md`
describes the memory map.

The interpreter is built from this source only: `SOURCE/` contains no test harnesses.

---

## Included examples

| file | what it does |
|---|---|
| `CAS.LSP` | a computer algebra system written in LISP — the reason the interpreter exists ([its own repository](https://github.com/dfernande132/MyLISP-CAS)) |
| `PCAS.LSP` | exercises the CAS chapter by chapter. Load `CAS.LSP` first |
| `DERIVA.LSP` | symbolic differentiation |
| `SORT.LSP` | selection sort over lists |
| `ORDEN.LSP` | higher-order functions: MAP, FILTER, folds |
| `BASIC.LSP` | a tour of the basic primitives |
| `TICTACTOE.LSP` | interactive tic-tac-toe; the machine plays a real strategy |

---

## How it works

A C64 has 64 KB. The interpreter's state is far bigger than that, so it lives in the REU, which the
program reaches by DMA through the registers at `$DF01-$DF0A`.

- **A 32,768-cell heap in the REU**, with the string table, the task stack and the garbage
  collector's stacks beside it, and (since 1.5) the symbol names: 516,032 bytes of the 512 KB.
  Only the code, a few fixed buffers (`$B500-$BFFF`) and the C stack (`$C000-$CFFF`) are in the
  C64's own RAM; the BASIC ROM is switched out while the interpreter runs and switched back in
  when you `BYE`.
- **A one-cell cache** in front of the REU, written in assembly, so repeated access to the same cell
  costs no transfer.
- **An iterative evaluator.** A LISP program's recursion depth lives in an explicit task stack
  (4,096 entries) in the REU, not on the 6502's 256-byte hardware stack. Deep recursion is limited
  by the heap, not by the CPU.
- **Mark-sweep garbage collection** with iterative marking, running silently between
  expressions.
- **Exact rational arithmetic.** `(/ 1 3)` is `1/3`, not `0`. Results are always reduced, and
  collapse back to an integer when the denominator is 1. Arithmetic overflow is detected and
  reported rather than wrapping silently.
- **Files are read from a D64 through the KERNAL**, line by line, so `(LOAD "CAS.LSP")` works
  from the interpreter itself.

Limits: 32,768 cells, 512 symbols of 15 significant characters, 255 strings of 63, and 500
characters per expression. Nested `EVAL` is limited to 6 levels and the parser to 64 units (32 nested levels of
parentheses) — limits inherited from the MEGA65 version, where they were measured; on the C64 they
have been checked to be reached without a crash, but not measured again. Each reports an error instead of
failing. `DOCS/` has the details.

Built with the [Calypsi](https://www.calypsi.cc/) C compiler (`cc6502` / `ln6502`) — not cc65.

---

## Documentation

[`DOCS/TECHNICAL_REFERENCE.md`](DOCS/TECHNICAL_REFERENCE.md) — the full technical reference:
memory model, data types, the numeric system, special forms, the garbage collector, `LOAD`,
depth limits and diagnostics, the C64 Ultimate turbo, and a complete primitive reference.

Everything in it was checked against the source or measured by running it, and where something
was not measured, it says so.

---

## Changelog

**v1.5.2** — smaller interpreter, two disk fixes and one in the reader. The C `stdio` library is no longer linked and the built-in
names and messages are stored more compactly, which frees about 5 KB of the interpreter's own code space; the
language, its functions and the limits (the LISP heap lives in the REU) are the same, and images saved with
1.5.1 still restore. Fixed: `SAVE` inside a file being loaded could stop the `LOAD` without any error, and on a
1581 `DIR` could do the same. A `LOAD` now closes its file around a `DIR` or a `SAVE` and reopens it afterwards,
so those calls take a little longer inside a file. The `RESTORE` prompt-only message now fits on one line of the
40-column screen (`ERR: RESTORE only works at the prompt`), and an integer out of range in the source now reads
`LEX ERR: overflow`. Also fixed: a `;` comment on any line but the last of a multi-line expression discarded
the rest of the expression, so a `LOAD` reported `Expected )`.

**v1.5.1** — fixes found by an audit of the 1.5 core. The garbage collector could corrupt strings: after a
collection, a live string could be overwritten by another and read back with the wrong text; strings are now
compacted in index order. Running out of memory (cells, symbols, strings or task stack) no longer ends the
session: it prints `ERR: out of memory` and returns to the prompt, where before the interpreter left for BASIC
or stopped answering. Redefining a global (`DEFINE`, `DEFUN`) now reuses its binding instead of piling up a new
one, so thousands of redefinitions no longer exhaust the heap, and a redefinition that fails for lack of memory
keeps the previous definition. `DEFINE`, `DEFUN` and `LET` reject a name that is not a symbol
(`ERR: expected symbol`), `COND` and `LET` reject malformed clauses and bindings (`ERR: malformed form`), `1/0`
is a read error (`LEX ERR: zero denominator`), and an error on the last line of a file no longer cancels the
expression that called `LOAD`. No change in the language otherwise; the limits are the same.

**v1.5** — brings the C64 port to the common 1.5 language of the other MyLISP ports:
`(CAR NIL)` and `(CDR NIL)` give `NIL`; `RANDOM` and `SEED` (xorshift32, the same sequence as the
other ports: after `(SEED 1)`, three `(RANDOM 100)` give 69, 89, 61); `READ` and `READ-LINE` read
from the keyboard; `SAVE` and `RESTORE` write and restore an image of the whole session (heap,
symbols, strings), with a checksum and a check that every reference falls inside the image; and
`DIR` lists the `.LSP` and `.MLS` files with their blocks. Inside the interpreter, the symbol names
moved to the REU, with a one-byte hash in RAM, to free room for the new code; the disk module
lives in `$A000-$B4FF`, which needs the two-file link described under *Building from source*.

**v1.1** — the parser now walks list elements in a loop instead of recursing once per element, so
the length of a list no longer counts against the nesting limit. In 1.0 any flat list of ~54 or more
elements failed with `Expression too deeply nested`. The limit now counts 2 units per level of
parentheses and is 64 (32 nested levels). Nothing that loaded in 1.0 stops loading. Checked on the
machine itself: the regression battery, the new long-list tests and the depth tests, including the
parser at its limit inside nested `EVAL`s.

**v1.0** — first release for the Commodore 64. Complete interpreter: iterative evaluator, GC,
exact rational arithmetic, `LOAD` from disk, `HELP`, and the `TURBO` command for the C64 Ultimate.
Passes the regression battery on the machine itself, and the depth tests give the expected
results.

---

## Development note

MyLISP is my own work — originally in Pascal for the Sinclair QL, then ported by me to C for
the ZX Spectrum Next. The C64 port started from the MEGA65 code. For it I worked with Claude
(Anthropic) on the memory architecture — fitting the interpreter into the C64's address space
with its state in the REU — on the disk and turbo handling, and on generating and running the
tests.

To be specific about what that means: **`DOCS/TECHNICAL_REFERENCE.md` was written by Claude**,
from the source code and from measurements taken on the machine, and I reviewed and validated it.

The LISP implementation itself — the language, its semantics and its design — is mine, carried
over from the QL and the Next.

---

## Related

- [MyLISP](https://github.com/dfernande132/MyLISP) — the original, for the Sinclair QL.
- [MyLISP-CAS](https://github.com/dfernande132/MyLISP-CAS) — the computer algebra system,
  which runs unchanged on every port.

---

## Licence

[MIT](LICENSE.txt). You may use, copy, modify and distribute the interpreter and its source,
privately or commercially, provided the copyright notice and licence text are kept. **Programs
you write in MyLISP64 are entirely yours** — the licence claims nothing over them.

Bug reports and comments are welcome.
