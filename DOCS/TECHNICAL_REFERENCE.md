# MyLISP64 v1.5.2 — Technical Reference

A LISP interpreter for the **Commodore 64 with a REU**, written in C and compiled with Calypsi (`cc6502`/`ln6502`).

Lineage: the original is **MYLISP.pas**, in Pascal, for the Sinclair QL. A C port for the **ZX Spectrum Next** came from it, and the **MEGA65** port (MyLISP65) came from that C code. MyLISP64 starts from the MyLISP65 code. It is the same language: **not a variant**, just MyLISP on another machine.

It is meant as an engine for computer algebra: mathematical exactness takes priority over convenience, and strict lexical scope and type safety over silent coercion.

> **About this document.** Everything stated here was checked against the code or measured on a machine (VICE and a C64 Ultimate). Where something was **not** measured, it says so. The language sections (§3 to §12, except where noted) describe code that MyLISP64 inherits **unchanged** from MyLISP65; they were reviewed against the MyLISP65 reference and the regression battery passes on the C64, but every measurement was not repeated one by one on this machine.
>
> Error messages are quoted as printed by the English build.

---

## 1. Architecture

- **Lexer** — tokenises character by character: integers, rationals, floats, symbols, strings and delimiters.
- **Parser** — recursive descent; builds the tree as linked pairs in the heap. It has a depth limit (§13).
- **Evaluator** — `EvalIterativo`, **a single loop with no C recursion**, driven by an explicit task stack. The recursion depth of a LISP program **does not consume the CPU stack**, which on the 6502 is 256 bytes.
- **Heap** — 32,768 cells with a mark-sweep collector using iterative marking.
- **REPL** — read-eval-print with multi-line input.

**Almost all the large state lives in the REU**, accessed by DMA through registers `$DF01-$DF0A`: the heap, the string table, the task stack and the auxiliary stacks of the GC and of `EQUAL`. What remains in C64 RAM is the code, the symbol-table hash, the line buffers, the cell cache and the C stack.

### REU map (512 KB)

| Zone | Bytes per entry | Entries | Bytes | Starts at |
|---|---|---|---|---|
| cell heap | 8 | 32,768 | 262,144 | `0x00000` |
| string table | 64 | 255 | 16,320 | `0x40000` |
| task stack | 8 | 4,096 | 32,768 | `0x43FC0` |
| GC mark stack | 2 | 32,768 | 65,536 | `0x4BFC0` |
| `EQUAL` stack | 4 | 32,768 | 131,072 | `0x5BFC0` |
| symbol table (names) | 16 | 512 | 8,192 | `0x7BFC0` |
| **end** | | | **516,032** | `0x7DFC0` |

Since 1.5 the symbol names live in the REU (they were in RAM under the BASIC ROM). 8,256 B are left over out of the 524,288 of a 512 KB REU. **The required minimum is 512 KB**; with less, the interpreter says so and does not start. A larger REU is not used: the constants are fixed.

### C64 RAM map

| Zone | Contents |
|---|---|
| `$0801-$9FFF` | program (PRG) and static variables |
| `$A000-$B4FF` | code of the file module (`DIR`/`SAVE`/`RESTORE`), 5,376 B. It only runs with the BASIC ROM out |
| `$B500-$BFFF` | buffers at fixed addresses (2,816 B): symbol-table hash (512), input line (512), the two multi-line accumulators (512 each), GC block (256), GC string map (256), disk transfer buffer (256). The BASIC ROM is out (`$01` = `$36`) |
| `$C000-$CFFF` | C stack (`cstack`), 4,096 B |
| `$DF01-$DF0A` | REU registers |
| page 1 | 6502 hardware stack |

While the interpreter runs, `$01` is `$36` (BASIC ROM out, KERNAL and I/O in); it is restored on exit with `BYE`. The linker leaves about 5,100 B free in the program area (`$0801-$9FFF`) and about 470 B in the module area (`$A000-$B4FF`); the PRG is the two areas joined with zeros in between (`SOURCE/unir_prg.py`). The C library and `exit()` stay in the lower area: they run after the BASIC ROM is switched back in.

### Cell cache

Every access to a heap cell is a DMA transfer. To avoid one per access, there is a **one-cell cache** with a dirty bit: reading or writing another cell writes the previous one back to the REU if it was dirty. The access routines (`reu_cell_fetch` / `reu_cell_stash`, in the source `reu_celda_fetch` / `reu_celda_stash`) are in assembly (`reu_celda.s`). Measured with a PC test bench (not included in the repository): enlarging the cache buys little (16 cells: −26 % of reads; 128 cells: −41 %).

---

## 2. System limits

| limit | value | what happens when reached |
|---|---|---|
| heap cells | **32,768** | `ERR: out of memory`, evaluation is cut off, the session continues |
| distinct symbols | **512** | `ERR: out of memory`; they are consumed CUMULATIVELY during the session |
| symbol length | **15** | truncated **silently** |
| simultaneous strings | **255** | `ERR: out of memory` when creating the next one |
| string length | **63** | truncated silently |
| characters per expression | **500** | `ERR: expression too long`, the input is discarded |
| integers | ±2,147,483,647 | `ERR: overflow` (§4) |
| nested `EVAL` | **6** | `ERR: eval nested too deeply` (§13) |
| nested parentheses | **32** (counter 64) | `ERR: expression too deeply nested` (§13) |
| simultaneous tasks (recursion depth) | **4,096** | `ERR: out of memory` |

Two warnings that practice has charged for:

**Symbols are never freed.** The GC compacts the string table but does not touch the symbol table, so loading three files in a row ADDS their symbols. After loading the regression battery, `CAS.LSP` and `PCAS.LSP`, `(STATUS)` shows 241 of 512 symbols.

**15 significant characters, and truncation is silent.** `CALCULATE-SUMS` and `CALCULATE-SUMR` are the same symbol.

There is no separate float table: each `TFLOAT` is packed into its own cell.

> **Difference from MyLISP65:** the task stack drops from 8,192 to **4,096** entries so that everything fits in 512 KB. After `PCAS.LSP` the measured peak is 128, so the margin is more than 30×.

---

## 3. Data types

| internal type | description | literal |
|---|---|---|
| `TINT` | 32-bit signed integer | `42`, `-7` |
| `TRAT` | exact rational, always reduced | `1/3`, `-5/2` |
| `TFLOAT` | **32-bit** IEEE-754 floating point | `3.0`, `-2.5` |
| `TSYM` | symbol | `X`, `MY-FUN?` |
| `TSTRING` | quoted string | `"fichero.lsp"` |
| `TPAIR` | pair `(car . cdr)` | `(1 2 3)` |
| `TCLOSURE` | function with its captured environment | — |
| `TNIL` | empty list / false | `NIL`, `()` |

`T` and `NIL` are real cells, always alive in the heap. `NIL` is cell 0.

**The float is not the Next's float.** Under z88dk it took 6 bytes; under Calypsi it is 32-bit IEEE-754 (4 bytes), about **7 significant digits**. A program that depends on the exact decimal precision of the Next may give a different result. It is a platform difference, not a language difference.

A `TRAT` does not store numerator and denominator inside the cell: it stores an index to a `TPAIR` that holds them. **Each rational costs 4 cells.**

The cell size is 8 bytes (the code assumes it; the regression battery passes, which validates it indirectly).

---

## 4. The numeric system: exact arithmetic

**Principle: MyLISP never promotes an integer to a float on its own.** A CAS that turns `13` into `13.000001` produces incorrect algebraic results that propagate without warning. Floating point is an INPUT type that you ask for explicitly, never an automatic output.

### The three types and their rules

**Integer.** Range ±2,147,483,647. If an operation goes out of range, you get `ERR: overflow` **before** the wrong number is produced.

**Rational.** Produced by `/` when the division of two exact values is not an integer. Always normalised: reduced by the GCD, sign in the numerator and **collapsed to an integer when the denominator becomes 1**. That is why there is exactly ONE representation of each value, and why `EQUAL` can compare them.

**Float.** Appears only if the literal has a decimal point. As soon as one operand is a float, the whole operation is.

```lisp
(/ 1 3)          ; -> 1/3
(/ 4 6)          ; -> 2/3        reduced
(/ 10 2)         ; -> 5          collapses to integer
4/8              ; -> 1/2        the literal is reduced too
(/ 10 -3)        ; -> -10/3      the sign goes to the numerator
(+ 1/2 1/3)      ; -> 5/6
(+ 1/3 1/3 1/3)  ; -> 1          collapses
(* 3 1/3)        ; -> 1
(+ 1 1/2)        ; -> 3/2        integers and rationals mix without ceremony
(+ 1/2 0.5)      ; -> 1.0        a float contaminates the whole operation
```

### `/` versus `DIV`/`MOD`

| | result | type |
|---|---|---|
| `(/ 10 3)` | `10/3` | exact rational |
| `(/ 10 2)` | `5` | integer |
| `(/ 1.0 3)` | `0.3333` | float |
| `(DIV 10 3)` | `3` | integer quotient, truncated toward zero |
| `(MOD 10 3)` | `1` | remainder, with the sign of the dividend |
| `(DIV -10 3)` | `-3` | |
| `(MOD -10 3)` | `-1` | |

`DIV` and `MOD` accept **integers only**. `(DIV 1/2 2)` is an error.

**`(/ x)` with a single argument returns `x`, not `1/x`.** Behaviour inherited from the original; it is noted, not changed.

### Equality: `=`, `EQUAL` and `EQ`

| | result | criterion |
|---|---|---|
| `(= 3 3.0)` | `T` | same numeric value, ignores type |
| `(= 1/2 0.5)` | `T` | |
| `(= 1/3 0.3333)` | `NIL` | **the comparison is exact**: it does not go through floating point |
| `(EQUAL 3 3.0)` | `NIL` | different types |
| `(EQUAL 4/8 2/4)` | `T` | both normalise to `1/2` |
| `(EQUAL (+ 1/2 1/2) 1)` | `T` | the result collapsed to an integer |
| `(EQ 'X 'X)` | `T` | same interned symbol |
| `(EQ 1 1)` | **`NIL`** | different cells: `EQ` is not for numbers |

The comparators `< > <= >=` compare exactly, by cross multiplication, without going through floating point. If the cross product goes out of range they give `ERR: overflow` instead of silently falling back to floats.

### Overflow

```lisp
(* 100000 100000)      ; -> ERR: overflow
(+ 2147483647 1)       ; -> ERR: overflow
(+ 1/100000 1/99999)   ; -> ERR: overflow
(< 'A 3)               ; -> ERR: expected integer
```

Rationals overflow much sooner than integers, because adding two fractions multiplies denominators. The implementation reduces **before** multiplying to delay it, but the range is still 32 bits.

---

## 5. Syntax

### Identifiers

Letters, digits and `-`, `?`, `!`, `<` in any position except the first. **Only the first 15 characters are significant.**

```lisp
MY-FUNCTION   ; valid
PAIR?         ; valid (convention: predicates end in ?)
STR<          ; valid (convention: comparators end in <)
3X            ; invalid: cannot start with a digit
```

### Strings, comments and rational literals

```lisp
"cas.lsp"      ; string; 63 characters at most
; comment to end of line, valid in the REPL and in LOAD
1/3            ; rational literal
4/8            ; stored already reduced, as 1/2
```

---

## 6. Immutability

**There is no `SETQ` and no way to modify an existing binding.** It is a design decision, not a gap. `DEFINE` always ADDS a new binding to the global environment; if you define the same symbol twice, the second hides the first in lookups, but the original cell is not touched.

For mutable state, the idiomatic form is an accumulator parameter:

```lisp
(DEFUN SUM-LIST (L ACC)
  (IF (NULL L) ACC
      (SUM-LIST (CDR L) (+ ACC (CAR L)))))
(SUM-LIST '(1 2 3 4 5) 0)   ; -> 15
```

And if you really need a counter, hiding by `DEFINE` works (this is how the regression battery counts failures):

```lisp
(DEFINE FAILURES 0)
(DEFINE FAILURES (+ FAILURES 1))
```

It costs a global binding each time, so it is not for hot loops.

---

## 7. Lexical scope and closures

`LAMBDA` captures the environment at the moment it is created:

```lisp
(DEFINE make-adder (LAMBDA (n) (LAMBDA (x) (+ x n))))
(DEFINE add5 (make-adder 5))
(add5 10)   ; -> 15
```

`(DEFUN F (X) body)` is exactly `(DEFINE F (LAMBDA (X) body))`.

**The values of a `LET` are evaluated in the OUTER environment**, not in terms of one another:

```lisp
(LET ((A 1) (B A)) B)   ; -> ERR: unbound: A
```

**Single namespace (Lisp-1).** Variables and functions share one environment, so defining a variable with the name of a primitive hides it:

```lisp
(DEFINE LIST 5)
(LIST 1 2 3)   ; -> ERROR: 5 is not a function
```

---

## 8. Special forms

| form | evaluation |
|---|---|
| `(QUOTE e)` or `'e` | does not evaluate `e` |
| `(IF test then)` | no else branch, returns `NIL` if the test is false |
| `(IF test then else)` | evaluates only the chosen branch |
| `(COND (t1 e1) ...)` | first true test; `NIL` if none |
| `(AND ...)` | short-circuits at the first `NIL`; `(AND)` is `T` |
| `(OR ...)` | short-circuits at the first non-`NIL`; `(OR)` is `NIL` |
| `(PROGN ...)` | everything in order, returns the last |
| `(LET ((v e) ...) body)` | the `e`s in the current environment, the body in the new one |
| `(LAMBDA (args) body)` | creates the closure without evaluating the body |
| `(DEFINE sym val)` | evaluates `val`, adds a global binding |
| `(DEFUN f (args) body)` | sugar for `DEFINE` + `LAMBDA` |
| `(LOAD "file")` | does not evaluate the name; reads and evaluates the file (§11) |
| `(EVAL e)` | evaluates `e` and evaluates the result again in the global environment |
| `(STATUS)` | state of tables, peaks and CPU speed (§13). Returns `VOID` |
| `(CLEAN)` | immediate collection, printing before and after. Returns `VOID` |
| `(NEW)` | resets the interpreter, asking for confirmation. Returns `VOID` |
| `(SYMBOLS)` | lists the user's symbols. Returns `VOID` |

`(SYMBOLS)` lists the most recent first and **also shows hidden bindings**: if you did `DEFINE X` twice, `X` appears twice.

---

## 9. Memory and garbage collection

### The heap

32,768 cells in the REU. Each cell takes **8 bytes**: a tag, a mark and six of payload: two cell indices for a pair, a 32-bit integer, the packed float, or the three indices of a closure, which fit exactly. There is no dynamic allocation from an operating system: the heap is all there is.

Next to it, the string table (255 entries of 63 characters) and the symbol table (512 names of 15, with a one-byte hash per name in C64 RAM), both in the REU.

### The collector

Mark-sweep with **iterative marking** (its own stack in the REU, not C recursion). The sweep and the mark clearing work in blocks of 32 cells. It triggers only between expressions —in the REPL and during a `LOAD` alike— when the heap passes 80 % occupancy, or when the string table passes 80 % of its own.

**The automatic GC is completely silent.** It prints nothing. To see what it did, `(STATUS)` keeps how many times it has run and how much it freed the last time.

`(CLEAN)` **does** speak: it prints before and after, because the user typed it on purpose.

The roots are: `NIL`, `T`, the global environment and **the evaluator's task stack**. The last one is what makes `(CLEAN)` safe in the middle of an evaluation.

### Exhaustion

Running out of cells, of symbols or strings, or of task stack raises `HeapError` and `ErrorFlag` and the evaluation in progress is cut off in an orderly way. Since 1.5.1 all three causes give the same message, `ERR: out of memory`, and the interpreter does not close: at the prompt it empties the task stack, clears the error flags, runs the GC and the session continues. A `LOAD` is aborted and the message appears once at the prompt, after `Load complete.`. With the symbol or string table full, every expression that needs a new one gives the error again; those that use existing ones still work.

---

## 10. The REPL

**Multi-line input.** If open parentheses remain at the end of a line, `..` appears and the continuation is awaited. Lines accumulate until they balance.

**500-character limit** on the accumulated expression, the same in the REPL and in `LOAD`. Beyond that: `ERR: expression too long`, and what was accumulated is discarded.

**`BYE`** at the prompt exits and returns to BASIC (`$01` is restored). Typed in the middle of a multi-line expression it is ordinary text, not a command.

**`HELP`** at the prompt prints the built-in reference, pausing every screen. Like `BYE`, it is a command and not a LISP form: no parentheses, no return value, and it cannot appear inside an expression. The text comes from `HELP.INI` on the disk, so it takes no program memory and can be edited without recompiling; if the file is missing, `HELP` says so. The start-up logo works the same way with `BANNER.INI`.

**`TURBO`**, another command without parentheses, raises the CPU speed on a C64 Ultimate (§14).

**Native 40-column screen**, no 80-column mode.

Because of the 40 columns, some error messages are shorter than in other MyLISP ports, so that they fit on one line: `ERR: RESTORE only works at the prompt` (elsewhere `... only works typed at the prompt`), and in the Spanish build the `RESTORE`, `RESTORE`/`SAVE` file name, corrupt image and file not found messages. A very long piece of data appended to a message can still wrap.

---

## 11. `LOAD` and the disk

```lisp
(LOAD "cas.lsp")   ; name in quotes
(LOAD 'MYLIB)      ; or as a symbol, without quotes
```

**The name is converted to upper case** before opening: in PETSCII upper case coincides with ASCII (`$41-$5A`), so an upper-case name is the correct directory name.

**Drive 8**, through the KERNAL (OPEN/CHKIN/CHRIN/READST/CLRCHN). The name goes **bare**, without Commodore's `,S,R` convention. Tested with **D64** images on the emulated drive of a C64 Ultimate. **It has not been tested with a real 1541.** There is no D81 image: for the C64 the format is D64 only.

`LOAD` reads **line by line** (a single `CHKIN`/`CLRCHN` per line, not per byte), accumulating until the parentheses balance, and evaluates each complete expression, printing the result exactly as the REPL does. Line-by-line reading brought the load of `CAS.LSP` down from about 13 s to about 10 s; the IEC bus runs at ~1 KB/s and it does not go lower without another design.

Three differences from the REPL:

1. **An error does not stop the load.** It is shown and the next expression is evaluated. The only thing that aborts is heap exhaustion.
2. **Two expressions on the same line are an error**, not silently ignored.
3. **`LOAD` is NOT re-entrant.** A file loaded with `LOAD` cannot contain another `LOAD`: it gives `ERR: nested LOAD`. `EVAL` does work inside a loaded file.

The collector runs during a `LOAD`, between expressions, with the same 80 % threshold.

---

## 12. Quick primitive reference

### Lists

| function | result |
|---|---|
| `(CAR l)` | first element. `(CAR NIL)` is `NIL` (since 1.5); **`ERR: expected list`** for any other atom |
| `(CDR l)` | rest. `(CDR NIL)` is `NIL`; same error for other atoms |
| `(CONS x y)` | new pair. `(CONS 1 2)` prints `(1 . 2)` |
| `(LIST ...)` | list of the arguments. `(LIST)` is `NIL` |
| `(APPEND a b)` | concatenates; `a` is rebuilt, `b` is shared |

### Predicates

| function | result |
|---|---|
| `(ATOM x)` | `T` if not a pair. `(ATOM '())` is `T` |
| `(NULL x)` | `T` only for `NIL`. `(NULL 0)` is `NIL` |
| `(NOT x)` | `T` if it is `NIL` |
| `(NUMBERP x)` | `T` for `TINT`, `TRAT` and `TFLOAT` |
| `(SYMBOLP x)` | `T` for symbols |
| `(LISTP x)` | `T` for pairs and for `NIL` |
| `(EQ x y)` | same symbol or same cell. **`(EQ 1 1)` is `NIL`** |
| `(EQUAL x y)` | same structure and same exact type |

### Arithmetic and comparison

| function | notes |
|---|---|
| `(+ ...)` | variadic. `(+)` is `0` |
| `(- ...)` | variadic. `(- x)` negates |
| `(* ...)` | variadic. `(*)` is `1` |
| `(/ ...)` | exact: gives a rational if it does not divide. `(/ x)` returns `x` |
| `(DIV a b)` | truncated integer quotient. Integers only |
| `(MOD a b)` | remainder, with the sign of `a`. Integers only |
| `(= a b)` | numeric value; exact between exact types |
| `(< a b)` `(> a b)` `(<= a b)` `(>= a b)` | binary, not variadic |

`DIV` and `MOD` with a zero divisor give `ERR: division by zero`.

### Output and text

| function | notes |
|---|---|
| `(PRINT x)` | with quotes on strings and a newline. Returns `x` |
| `(DISPLAY x)` | without quotes and **without a newline**. Returns `VOID`, which the REPL does not print |
| `(NEWLINE)` | newline, no arguments |
| `(SYMNAME s)` | symbol to string. The result is truncated to 15 characters |
| `(STR< a b)` | alphabetical order. Accepts strings and symbols |
| `(STRCAT a b)` | concatenates, converting to text. Truncates to 63 |

### Random numbers and input (since 1.5)

| function | notes |
|---|---|
| `(RANDOM n)` | integer from `0` to `n-1`; `n` must be an integer from 1 to 2,147,483,647 (`ERR: RANDOM needs an integer > 0`). xorshift32 generator |
| `(SEED n)` | fixes the sequence (integer; `0` becomes `1`). Returns `VOID`. The initial seed is 2,463,534,242; after `(SEED 1)`, three `(RANDOM 100)` give 69, 89, 61 |
| `(READ)` | reads one expression from the **keyboard** (prompt `? `, it may span lines) and returns it **without evaluating it**. It reads the keyboard even inside a `LOAD`. Lines with only a comment are skipped. At the end of the input: `ERR: end of input` |
| `(READ-LINE)` | reads one line of free text from the keyboard as a list of words and numbers: separators are space and ``, . ; : ! ? " ( )``; 1 to 9 digits (with an optional `-`) are integers, anything else is an upper-case symbol truncated to 15. An empty line gives `NIL`. The line may be up to 500 characters; **beyond that the keys are ignored without a message** |

### Files and images (since 1.5)

| function | notes |
|---|---|
| `(DIR)` | lists the `.LSP` and `.MLS` files of the disk in drive 8, in directory order, with their blocks, and the free blocks at the end. Returns `VOID` |
| `(SAVE "F.MLS")` | writes an **image** of the whole state (heap, symbols, strings, global environment) as a sequential file. Typed alone at the prompt it **collects garbage first**; it refuses with `ERR: not enough disk space` if the image does not fit (the free-space test counts an existing file of the same name as new space). Inside an expression or with a computed name it saves without collecting. An existing file of that name is replaced. Returns `T` |
| `(RESTORE "F.MLS")` | replaces the whole state with the image. **Only typed at the prompt**: inside a function, a file or a `LOAD` it gives `ERR: RESTORE only works at the prompt`. Returns `T` |

The names are converted to upper case and may be 1 to 16 characters without `, : * ? = @ "`. Both print `Saving NAME` / `Restoring NAME` and `Done.`.

**Image format.** 30 + 8·cells + 16·symbols + 64·strings bytes: a 28-byte header (`MYLS`, format 1, version 1.5, the compiled limits, cells, symbols and strings in use, `GlobalEnv`, `T`), the cells (8 bytes, marks cleared), the symbol names, the strings and a 16-bit checksum. All cells handed out are saved, free ones included.

**`RESTORE` is validated in one pass.** The header is checked before touching anything: a file that is not an image, or one made with other limits, gives `ERR: not a valid image` and the current state is untouched. After that the state is replaced as the data are read (every reference must fall inside the image) and the checksum is checked at the end; if anything fails the memory is reset as after `(NEW)` and it says `ERR: corrupt image; memory reset`.

**Limits.** A write error in the middle of a `SAVE` leaves an incomplete file (the old one has already been replaced). `SAVE`'s write path and the DOS error channel were tested **in an emulator only**: not on a real 1541 and not yet on the real hardware of a C64 Ultimate. `DIR` and `SAVE` can run inside a `LOAD`: the loader closes its file, does the operation, reopens it and skips what it had already read, so each such call takes longer the further into the file it is (`RESTORE` there gives its prompt-only error and the load goes on). If the file cannot be reopened (the disk was changed), it says `ERR: disk error` and the rest of the file is not evaluated.

`STRCAT` accepts strings, symbols, integers and rationals (`(STRCAT "a" 1/2)` gives `"a1/2"`). **It does not accept floats**: it gives `ERR: expected symbol/str`.

---

## 13. Depth limits and diagnostics

Three traversals consume the C stack, and all three are bounded. An insufficient stack **corrupts memory without warning**, so these limits are not cosmetic.

| traversal | limit | what consumes it |
|---|---|---|
| parser | 64 | parenthesis nesting (each level costs 2 units; list length does not count since 1.1) |
| printer | 32 | nesting of the structure being printed |
| evaluator re-entry | **6** | nested `(EVAL '(EVAL ...))`, and `LOAD` |

The C stack is **4,096 bytes** (`$C000-$CFFF`). **The per-level costs (parser ~8 B, printer ~82 B, evaluator 713 B) were measured on the MEGA65 and the limits were inherited as they are; they have not been re-measured on the C64.** What was verified on the C64 with 1.0 is that the parser reached its limit (55/55) and the evaluator its own (6/6) without hanging, and that the printer reached 31 of 32. In 1.1 the parser limit is 64 (the parser walks lists in a loop instead of recursively); it was chosen to sit ~20 % below the 80 that survived on the MEGA65. Verified on the C64: `PDEEP` (32 levels, counter 64/64) loads and returns 33; `PDEEP33` (33 levels) gives the error; and 32 levels loaded from inside 4 nested `EVAL`s does not hang the machine either.

The recursion of a LISP program is **not** in this table: it lives in the REU task stack, with 4,096 entries.

`(STATUS)` publishes all of this: heap occupancy, symbols (`n/512`), strings (`n/255`), the number of times the GC has run, the session peaks (parser, printer, evaluator and tasks) and the CPU speed. The peak lines are split to fit in 40 columns. After the regression battery, `CAS.LSP` and `PCAS.LSP`, on the C64:

| measure | value |
|---|---|
| heap | 66 % |
| symbols | 241 / 512 |
| strings | 70 / 255 |
| parser peak | 18 / 64 |
| printer peak | 31 |
| evaluator peak | 6 / 6 |
| task peak | 128 / 4,096 |
| GC runs | 11 |

**All peaks are SESSION maxima**, not current values, and only `(NEW)` resets them. The 64/64 and 6/6 come from the depth tests (`PDEEP33`, `EV5`…), which force the limits on purpose.

### Depth tests (expected behaviour, measured on the C64)

| test | result |
|---|---|
| `EV1`–`EV4` | correct |
| `EV5`–`EV7`, `EDEEP`, `WORST` | `ERR: eval nested too deeply` |
| `PDEEP33` | `ERR: expression too deeply nested` |
| `PRDEEP` | correct, printer peak 31/32 |
| `CLEANSTRESS` | correct |
| `GUARD.LSP` | correct (the five deep-`EVAL` cases give an error and it does not hang) |

Through `LOAD`, `EVn` uses n+2 levels of evaluator re-entry, which is why `EV5` already fails with the limit at 6.

**One combined case remains unmeasured.** The limits were measured each on its own. Printing a deeply nested structure from inside deeply nested `EVAL`s adds the two costs, and the sum could exceed 4,096 B even though neither exceeds its own limit. **It has not been measured on the C64.** No real program has come near it.

The real ceiling of the 6502's 256 B hardware stack with the parser limit raised has not been measured either.

---

## 14. Speed and the `TURBO` command

The C64 runs at 1 MHz. On a **C64 Ultimate** the CPU can be sped up to 64 MHz. MyLISP64 measures the CPU speed at start-up and shows it on the start-up screen (`CPU: n MHz`), and `(STATUS)` repeats it.

### The speed measurement

A loop counts iterations during 6 jiffies (~0.1 s) and divides by a 1 MHz base. **That base (`BASE_1MHZ` = 1159) is a derived value, not a documented constant**: it came from a probe measurement and from adjusting the program so that it showed 64 when running at 64 MHz. It has been verified to show 1, 24 and 64 MHz where appropriate. It is an estimate of relative speed, not a stopwatch; it does not distinguish PAL from NTSC.

### The `TURBO` command

`TURBO` acts according to the turbo mode configured in the C64 Ultimate's menu:

| menu mode | what `TURBO` does | measured |
|---|---|---|
| Manual | nothing: the program cannot change the speed, the menu sets it. `TURBO` reports this | `$D030` and `$D031` read `$FF` |
| Turbo Enable Bit | `$D030` ← 1 (if it does not rise, `$D031` index 15) | ×63 |
| U64 Turbo Registers | `$D07A` ← 0, then `$D031` ← index 15 (bit 7 at 0) | ×63.7 |

In Registers mode, writing `$D031` alone, from cold, does **not** change the speed: `$D07A` must be written first. The speed is **left as it is on exit**: it is not restored. Bit 7 of `$D031` is not used (it disables *badlines*, ~+6 %), by design decision.

The 1541 Ultimate documentation (`config/turbo_mode`) does not say what the state is after reset, nor whether the menu applies without software writes; the recipes above are what was **measured** on the test machine, not what is documented. The observed speed indices follow the table of the U64 Elite-II model (15 → 64 MHz); this has not been verified on other models.

### Measured times

All on a C64 Ultimate:

| test | 1 MHz | 64 MHz (Manual mode) |
|---|---|---|
| `REGRESS.LSP` | ~53 s | — |
| `PCAS.LSP` | ~25 min | **1 min 8 s** |
| pure-computation test (`PERFIL.LSP`) | ~4 min | ~10 s |

In `REGRESS.LSP` at 1 MHz, with the diagnostic build (`make PERFIL=1`): disk 2-5 %, evaluation ≈50 %, parsing ≈30 %, printing ≈9 %, GC 0 (it never ran). REU access is DMA and the dominant cost is the number of transfers per cell: `REGRESS.LSP` makes about 16,000 cell reads and 4,200 writes. Counted with that PC test bench using the same code, and it matches what was measured.

> An interpretation error during testing led to the belief that the REU DMA did not scale with turbo. In fact, "Turbo Registers" mode was not really accelerating. With turbo effective, the REU is not the bottleneck at 64 MHz.

---

## 15. Programming notes

### Symbols versus strings

| | symbol | string |
|---|---|---|
| maximum length | 15 | 63 |
| table | 512 entries | 255 entries |
| the GC | **never frees them** | frees and compacts them |
| self-evaluates to | its value (or an error) | itself |

**Rule of thumb:** symbols for labels, test names and identifiers. Strings only for text longer than 15 characters or meant for `LOAD`.

The classic mistake is using strings as test labels:

```lisp
(CHECK "sum test" (+ 1 2) 3)   ; BAD: each call uses an entry of the string table
(CHECK 'sum-test  (+ 1 2) 3)   ; GOOD
```

### `DISPLAY` versus `PRINT`

| | `PRINT` | `DISPLAY` |
|---|---|---|
| strings | with quotes | without quotes |
| newline | always | never |
| value returned | the value (visible in the REPL) | `VOID` |
| for | debugging, seeing the exact type | output to the user |

```lisp
(DISPLAY "result: ") (DISPLAY (+ 2 3)) (NEWLINE)   ; result: 5
```

### Deep recursion

It is cheap: it does not consume CPU stack. The real limit is the heap (and 4,096 tasks).

```lisp
(DEFUN count (n) (IF (= n 0) 0 (+ 1 (count (- n 1)))))
(count 500)   ; no problem
```

What is expensive is accumulating structure: 32,768 cells run out sooner than it seems if each level builds lists. **Mind the speed at 1 MHz**: every cell is a DMA transfer, and large programs such as `PCAS.LSP` take tens of minutes; use `TURBO` on a C64 Ultimate if you have one.

### Sorting symbols

```lisp
(STR< 'ALFA 'BETA)   ; -> T   directly, without creating the intermediate string
```

`STR<` accepts symbols, so going through `SYMNAME` only spends an entry of the string table.

---

## 16. Notes for whoever touches the code

**Building.** `make` in `SOURCE/` with Calypsi 5.18 (`--target=c64`) and Python 3; `make IDIOMA=es` for the Spanish messages. Since 1.5 the linker writes two raw files (`mylisp64.raw` for `$0801-$9FFF` and `programHi.raw` for `$A000-$B4FF`, the memory `programHi` of `c64-mylisp64.scm`) and `unir_prg.py` joins them into the PRG, because the `prg` output format does not accept two program areas. The file-module code goes to that second area with `#pragma clang section text="code_io"`. `make PERFIL=1` adds diagnostic counters (disk, GC and REU jiffies) that are not part of the normal build. The cell access routines are in assembly (`reu_celda.s`) because with `-O2` Calypsi's *cross call* turns the shifts into `JSR`s and makes them unusable.

**A PC test bench cannot see the compiler or the hardware.** It was used during development (compiling with gcc and the REU simulated as an array) to validate the logic; that simulation is not part of the published code. For anything that depends on `cc6502` or on the C64, the only judge is VICE or the real machine.

**The BASIC ROM is switched off** during the session (`$01` = `$36`). It is restored before the final `return` of `main()`; `BYE` returns to BASIC. Everything above `$A000` (the module code and the buffers) is only valid while it is off, so nothing that runs after that `return` (C library, `exit()`, their variables) may live there. RUN/STOP+RESTORE was tested with BASIC out and works.

**Without a REU the interpreter does not start**: it detects it, says so and returns to BASIC (tested).

**Untested:** a real 1541; a REU that is not 512 KB or larger (the required minimum is 512 KB); the combined stack case (§13).
