# MyLISP64 v1.5.2 — Referencia técnica

Un intérprete de LISP para el **Commodore 64 con REU**, escrito en C y compilado con Calypsi (`cc6502`/`ln6502`).

Linaje: el original es **MYLISP.pas**, en Pascal, para el Sinclair QL. De él salió un port en C para el **ZX Spectrum Next**, y de ese código, ya en C, sale el port al **MEGA65** (MyLISP65). MyLISP64 parte del código de MyLISP65. Es el mismo lenguaje: **no es una variante**, es MyLISP en otra máquina.

Está pensado como motor de álgebra computacional: prima la exactitud matemática sobre la comodidad, el ámbito léxico estricto y la seguridad de tipos sobre la coerción silenciosa.

> **Sobre este documento.** Lo que se afirma aquí se ha comprobado contra el código o midiendo en máquina (VICE y un C64 Ultimate). Donde algo **no** se ha medido, se dice. Las secciones del lenguaje (§3 a §12, salvo donde se indica) describen un código que MyLISP64 hereda **sin cambios** de MyLISP65; se han revisado contra la referencia de MyLISP65 y la batería de regresión pasa en el C64, pero no se ha repetido cada medición una a una en esta máquina.
>
> Los mensajes de error se citan como los imprime la compilación en inglés.

---

## 1. Arquitectura

- **Lexer** — tokeniza carácter a carácter: enteros, racionales, flotantes, símbolos, cadenas y delimitadores.
- **Parser** — descenso recursivo; construye el árbol como pares enlazados en el heap. Tiene un límite de profundidad (§13).
- **Evaluador** — `EvalIterativo`, **un único bucle sin recursión de C**, dirigido por una pila de tareas explícita. La profundidad de recursión de un programa LISP **no consume la pila de la CPU**, que en el 6502 es de 256 bytes.
- **Heap** — 32 768 celdas con un recolector mark-sweep de marcado iterativo.
- **REPL** — lectura-evaluación-impresión con entrada multilínea.

**Casi todo el estado grande vive en la REU**, accedida por DMA a través de los registros `$DF01-$DF0A`: el heap, la tabla de cadenas, la pila de tareas y las pilas auxiliares del GC y de `EQUAL`. En RAM del C64 quedan el código, el hash de la tabla de símbolos, los búferes de línea, la caché de celda y la pila de C.

### Mapa de la REU (512 KB)

| Zona | Bytes por entrada | Entradas | Bytes | Empieza |
|---|---|---|---|---|
| heap de celdas | 8 | 32 768 | 262 144 | `0x00000` |
| tabla de cadenas | 64 | 255 | 16 320 | `0x40000` |
| pila de tareas | 8 | 4 096 | 32 768 | `0x43FC0` |
| pila de marcado del GC | 2 | 32 768 | 65 536 | `0x4BFC0` |
| pila de `EQUAL` | 4 | 32 768 | 131 072 | `0x5BFC0` |
| tabla de símbolos (nombres) | 16 | 512 | 8 192 | `0x7BFC0` |
| **fin** | | | **516 032** | `0x7DFC0` |

Desde la 1.5 los nombres de los símbolos viven en la REU (antes estaban en RAM bajo la ROM de BASIC). Sobran 8 256 B de los 524 288 de una REU de 512 KB. **El mínimo exigido es 512 KB**; con menos, el intérprete lo dice y no arranca. Una REU de más capacidad no se aprovecha: las constantes son fijas.

### Mapa de la RAM del C64

| Zona | Contenido |
|---|---|
| `$0801-$9FFF` | programa (PRG) y variables estáticas |
| `$A000-$B4FF` | código del módulo de ficheros (`DIR`/`SAVE`/`RESTORE`), 5 376 B. Solo se ejecuta con la ROM de BASIC fuera |
| `$B500-$BFFF` | búferes por dirección fija (2 816 B): hash de la tabla de símbolos (512), línea de entrada (512), los dos acumuladores multilínea (512 cada uno), bloque del GC (256), mapa de cadenas del GC (256) y búfer de transferencia de disco (256). La ROM de BASIC está fuera (`$01` = `$36`) |
| `$C000-$CFFF` | pila de C (`cstack`), 4 096 B |
| `$DF01-$DF0A` | registros de la REU |
| página 1 | pila hardware del 6502 |

Mientras el intérprete corre, `$01` vale `$36` (ROM de BASIC fuera, KERNAL y E/S dentro); se restaura al salir con `BYE`. El enlazador deja unos 5 100 B libres en el área del programa (`$0801-$9FFF`) y unos 470 B en el área del módulo (`$A000-$B4FF`); el PRG es la unión de las dos áreas con ceros entre medias (`SOURCE/unir_prg.py`). La biblioteca de C y `exit()` se quedan en el área baja: se ejecutan después de volver a conectar la ROM de BASIC.

### Caché de celda

Cada acceso a una celda del heap es una transferencia DMA. Para no hacer una por acceso, hay **una caché de una celda** con bit de sucia: leer o escribir otra celda devuelve la anterior a la REU si estaba sucia. Las rutinas de acceso (`reu_celda_fetch` / `reu_celda_stash`) están en ensamblador (`reu_celda.s`). Medido con un banco de pruebas en PC (no incluido en el repositorio): ampliar la caché compra poco (16 celdas: −26 % de lecturas; 128 celdas: −41 %).

---

## 2. Límites del sistema

| límite | valor | qué pasa al alcanzarlo |
|---|---|---|
| celdas del heap | **32 768** | `ERR: out of memory`, la evaluación se corta y la sesión continúa |
| símbolos distintos | **512** | `ERR: out of memory`; se consumen ACUMULATIVAMENTE durante la sesión |
| longitud de símbolo | **15** | se trunca **en silencio** |
| cadenas simultáneas | **255** | `ERR: out of memory` al crear la siguiente |
| longitud de cadena | **63** | se trunca en silencio |
| caracteres por expresión | **500** | `ERR: expression too long`, la entrada se descarta |
| enteros | ±2 147 483 647 | `ERR: overflow` (§4) |
| `EVAL` anidado | **6** | `ERR: eval nested too deeply` (§13) |
| paréntesis anidados | **32** (contador 64) | `ERR: expression too deeply nested` (§13) |
| tareas simultáneas (profundidad de recursión) | **4 096** | `ERR: out of memory` |

Dos avisos que la práctica ha cobrado:

**Los símbolos no se liberan nunca.** El GC compacta la tabla de cadenas pero no toca la de símbolos, de modo que cargar tres ficheros seguidos SUMA sus símbolos. Tras cargar la batería de regresión, `CAS.LSP` y `PCAS.LSP`, `(STATUS)` marca 241 de 512 símbolos.

**15 caracteres significativos, y el truncado es silencioso.** `CALCULATE-SUMS` y `CALCULATE-SUMR` son el mismo símbolo.

No hay tabla de flotantes aparte: cada `TFLOAT` va empaquetado en su propia celda.

> **Diferencia con MyLISP65:** la pila de tareas baja de 8 192 a **4 096** entradas para que todo quepa en 512 KB. Tras `PCAS.LSP` el pico medido es 128, así que el margen es de más de 30×.

---

## 3. Tipos de datos

| tipo interno | descripción | literal |
|---|---|---|
| `TINT` | entero de 32 bits con signo | `42`, `-7` |
| `TRAT` | racional exacto, siempre reducido | `1/3`, `-5/2` |
| `TFLOAT` | coma flotante IEEE-754 de **32 bits** | `3.0`, `-2.5` |
| `TSYM` | símbolo | `X`, `MY-FUN?` |
| `TSTRING` | cadena entre comillas | `"fichero.lsp"` |
| `TPAIR` | par `(car . cdr)` | `(1 2 3)` |
| `TCLOSURE` | función con su entorno capturado | — |
| `TNIL` | lista vacía / falso | `NIL`, `()` |

`T` y `NIL` son celdas reales, siempre vivas en el heap. `NIL` es la celda 0.

**El flotante no es el del Next.** Bajo z88dk ocupaba 6 bytes; bajo Calypsi es IEEE-754 de 32 bits (4 bytes), unos **7 dígitos significativos**. Un programa que dependa de la precisión decimal exacta del Next puede dar otro resultado. Es una diferencia de plataforma, no de lenguaje.

Un `TRAT` no guarda numerador y denominador dentro de la celda: guarda un índice a un `TPAIR` que los contiene. **Cada racional cuesta 4 celdas**.

El tamaño de celda es de 8 bytes (el código lo da por hecho; la batería de regresión pasa, lo que lo valida de forma indirecta).

---

## 4. El sistema numérico: aritmética exacta

**Principio: MyLISP nunca promociona un entero a flotante por su cuenta.** Un CAS que convierte `13` en `13.000001` produce resultados algebraicos incorrectos que se propagan sin avisar. El coma flotante es un tipo de ENTRADA que se pide de forma explícita, nunca una salida automática.

### Los tres tipos y sus reglas

**Entero.** Rango ±2 147 483 647. Si una operación se sale, se obtiene `ERR: overflow` **antes** de producir el número erróneo.

**Racional.** Lo produce `/` cuando la división de dos valores exactos no sale entera. Siempre normalizado: reducido por el MCD, signo en el numerador y **colapsado a entero cuando el denominador queda en 1**. Por eso hay exactamente UNA representación de cada valor, y por eso `EQUAL` puede compararlos.

**Flotante.** Aparece solo si el literal lleva punto decimal. En cuanto un operando es flotante, toda la operación lo es.

```lisp
(/ 1 3)          ; -> 1/3
(/ 4 6)          ; -> 2/3        reducido
(/ 10 2)         ; -> 5          colapsa a entero
4/8              ; -> 1/2        el literal también se reduce
(/ 10 -3)        ; -> -10/3      el signo va al numerador
(+ 1/2 1/3)      ; -> 5/6
(+ 1/3 1/3 1/3)  ; -> 1          colapsa
(* 3 1/3)        ; -> 1
(+ 1 1/2)        ; -> 3/2        enteros y racionales se mezclan sin ceremonia
(+ 1/2 0.5)      ; -> 1.0        un flotante contamina toda la operación
```

### `/` frente a `DIV`/`MOD`

| | resultado | tipo |
|---|---|---|
| `(/ 10 3)` | `10/3` | racional exacto |
| `(/ 10 2)` | `5` | entero |
| `(/ 1.0 3)` | `0.3333` | flotante |
| `(DIV 10 3)` | `3` | cociente entero, truncado hacia cero |
| `(MOD 10 3)` | `1` | resto, con el signo del dividendo |
| `(DIV -10 3)` | `-3` | |
| `(MOD -10 3)` | `-1` | |

`DIV` y `MOD` aceptan **solo enteros**. `(DIV 1/2 2)` es un error.

**`(/ x)` con un solo argumento devuelve `x`, no `1/x`.** Comportamiento heredado del original; se anota, no se cambia.

### Igualdad: `=`, `EQUAL` y `EQ`

| | resultado | criterio |
|---|---|---|
| `(= 3 3.0)` | `T` | mismo valor numérico, ignora el tipo |
| `(= 1/2 0.5)` | `T` | |
| `(= 1/3 0.3333)` | `NIL` | **la comparación es exacta**: no pasa por coma flotante |
| `(EQUAL 3 3.0)` | `NIL` | tipos distintos |
| `(EQUAL 4/8 2/4)` | `T` | ambos normalizan a `1/2` |
| `(EQUAL (+ 1/2 1/2) 1)` | `T` | el resultado colapsó a entero |
| `(EQ 'X 'X)` | `T` | mismo símbolo internado |
| `(EQ 1 1)` | **`NIL`** | celdas distintas: `EQ` no es para números |

Los comparadores `< > <= >=` comparan de forma exacta, por multiplicación cruzada, sin pasar por coma flotante. Si el producto cruzado se sale de rango dan `ERR: overflow` en vez de recurrir en silencio a flotantes.

### Desbordamiento

```lisp
(* 100000 100000)      ; -> ERR: overflow
(+ 2147483647 1)       ; -> ERR: overflow
(+ 1/100000 1/99999)   ; -> ERR: overflow
(< 'A 3)               ; -> ERR: expected integer
```

Los racionales se desbordan mucho antes que los enteros, porque sumar dos fracciones multiplica denominadores. La implementación reduce **antes** de multiplicar para retrasarlo, pero el rango sigue siendo de 32 bits.

---

## 5. Sintaxis

### Identificadores

Letras, dígitos y `-`, `?`, `!`, `<` en cualquier posición salvo la primera. **Solo los 15 primeros caracteres son significativos.**

```lisp
MY-FUNCTION   ; válido
PAIR?         ; válido (convención: los predicados acaban en ?)
STR<          ; válido (convención: los comparadores acaban en <)
3X            ; inválido: no puede empezar por dígito
```

### Cadenas, comentarios y literales racionales

```lisp
"cas.lsp"      ; cadena; 63 caracteres como máximo
; comentario hasta fin de línea, válido en el REPL y en LOAD
1/3            ; literal racional
4/8            ; se guarda ya reducido, como 1/2
```

---

## 6. Inmutabilidad

**No hay `SETQ` ni forma de modificar un enlace existente.** Es una decisión de diseño, no un hueco. `DEFINE` siempre AÑADE un enlace nuevo en el entorno global; si defines dos veces el mismo símbolo, el segundo oculta al primero en las búsquedas, pero la celda original no se toca.

Para estado mutable, la forma idiomática es un parámetro acumulador:

```lisp
(DEFUN SUM-LIST (L ACC)
  (IF (NULL L) ACC
      (SUM-LIST (CDR L) (+ ACC (CAR L)))))
(SUM-LIST '(1 2 3 4 5) 0)   ; -> 15
```

Y si de verdad hace falta un contador, sirve el ocultamiento por `DEFINE` (así cuenta fallos la batería de regresión):

```lisp
(DEFINE FAILURES 0)
(DEFINE FAILURES (+ FAILURES 1))
```

Cuesta un enlace global cada vez, así que no es para bucles calientes.

---

## 7. Ámbito léxico y clausuras

`LAMBDA` captura el entorno en el momento de crearse:

```lisp
(DEFINE make-adder (LAMBDA (n) (LAMBDA (x) (+ x n))))
(DEFINE add5 (make-adder 5))
(add5 10)   ; -> 15
```

`(DEFUN F (X) cuerpo)` es exactamente `(DEFINE F (LAMBDA (X) cuerpo))`.

**Los valores de un `LET` se evalúan en el entorno EXTERIOR**, no en términos unos de otros:

```lisp
(LET ((A 1) (B A)) B)   ; -> ERR: unbound: A
```

**Espacio de nombres único (Lisp-1).** Variables y funciones comparten entorno, así que definir una variable con el nombre de una primitiva la oculta:

```lisp
(DEFINE LIST 5)
(LIST 1 2 3)   ; -> ERROR: 5 is not a function
```

---

## 8. Formas especiales

| forma | evaluación |
|---|---|
| `(QUOTE e)` o `'e` | no evalúa `e` |
| `(IF test then)` | sin rama else, devuelve `NIL` si el test es falso |
| `(IF test then else)` | evalúa solo la rama elegida |
| `(COND (t1 e1) ...)` | primer test verdadero; `NIL` si ninguno |
| `(AND ...)` | cortocircuita en el primer `NIL`; `(AND)` es `T` |
| `(OR ...)` | cortocircuita en el primer no-`NIL`; `(OR)` es `NIL` |
| `(PROGN ...)` | todo en orden, devuelve lo último |
| `(LET ((v e) ...) cuerpo)` | las `e` en el entorno actual, el cuerpo en el nuevo |
| `(LAMBDA (args) cuerpo)` | crea la clausura sin evaluar el cuerpo |
| `(DEFINE sym val)` | evalúa `val`, añade un enlace global |
| `(DEFUN f (args) cuerpo)` | azúcar de `DEFINE` + `LAMBDA` |
| `(LOAD "fichero")` | no evalúa el nombre; lee y evalúa el fichero (§11) |
| `(EVAL e)` | evalúa `e` y vuelve a evaluar el resultado en el entorno global |
| `(STATUS)` | estado de tablas, picos y velocidad de CPU (§13). Devuelve `VOID` |
| `(CLEAN)` | recolección inmediata, imprimiendo antes y después. Devuelve `VOID` |
| `(NEW)` | reinicia el intérprete pidiendo confirmación. Devuelve `VOID` |
| `(SYMBOLS)` | lista los símbolos del usuario. Devuelve `VOID` |

`(SYMBOLS)` lista los más recientes primero y **muestra también los enlaces ocultos**: si has hecho `DEFINE X` dos veces, `X` aparece dos veces.

---

## 9. Memoria y recolección de basura

### El heap

32 768 celdas en la REU. Cada celda ocupa **8 bytes**: una etiqueta, una marca y seis de carga útil: dos índices de celda para un par, un entero de 32 bits, el flotante empaquetado, o los tres índices de una clausura, que caben justos. No hay asignación dinámica del sistema operativo: el heap es todo lo que hay.

A su lado, la tabla de cadenas (255 entradas de 63 caracteres) y la tabla de símbolos (512 nombres de 15, con un byte de hash por nombre en la RAM del C64), ambas en la REU.

### El recolector

Mark-sweep con **marcado iterativo** (pila propia en la REU, no recursión de C). El barrido y la limpieza de marcas trabajan por bloques de 32 celdas. Se dispara solo entre expresiones —en el REPL y durante un `LOAD` por igual— cuando el heap pasa del 80 % de ocupación, o cuando la tabla de cadenas pasa del 80 % de la suya.

**El GC automático es completamente silencioso.** No imprime nada. Para ver qué ha hecho, `(STATUS)` guarda cuántas veces ha corrido y cuánto liberó la última vez.

`(CLEAN)` **sí habla**: imprime el antes y el después, porque el usuario lo escribió a propósito.

Son raíces: `NIL`, `T`, el entorno global y **la pila de tareas del evaluador**. Esto último es lo que hace seguro `(CLEAN)` en mitad de una evaluación.

### Agotamiento

Si se agotan las celdas, las tablas de símbolos o de cadenas o la pila de tareas, se levantan `HeapError` y `ErrorFlag` y la evaluación en curso se corta de forma ordenada. Desde la 1.5.1 las tres causas dan el mismo mensaje, `ERR: out of memory`, y el intérprete no se cierra: en el prompt vacía la pila de tareas, borra las señales de error, ejecuta el GC y la sesión continúa. Un `LOAD` se aborta y el mensaje sale una vez en el prompt, después de `Load complete.`. Con la tabla de símbolos o de cadenas llena, cada expresión que necesite uno nuevo da el error otra vez; las que usan símbolos existentes siguen funcionando.

---

## 10. El REPL

**Entrada multilínea.** Si al final de una línea quedan paréntesis abiertos, aparece `..` y se espera la continuación. Las líneas se acumulan hasta que se equilibran.

**Límite de 500 caracteres** en la expresión acumulada, igual en el REPL y en `LOAD`. Pasado eso: `ERR: expression too long`, y lo acumulado se descarta.

**`BYE`** en el prompt sale y vuelve a BASIC (se restaura `$01`). Escrito en mitad de una expresión multilínea es texto normal, no un comando.

**`HELP`** en el prompt imprime la referencia incorporada, con pausa cada pantalla. Como `BYE`, es un comando y no una forma LISP: sin paréntesis, sin valor de retorno, y no puede aparecer dentro de una expresión. El texto sale de `HELP.INI` en el disco, de modo que no ocupa memoria de programa y se puede editar sin recompilar; si falta el fichero, `HELP` lo dice. El logotipo de arranque funciona igual con `BANNER.INI`.

**`TURBO`**, otro comando sin paréntesis, sube la velocidad de CPU en un C64 Ultimate (§14).

**Pantalla de 40 columnas nativas**, sin modo de 80.

Por las 40 columnas, algunos mensajes de error son más cortos que en otros ports de MyLISP, para que quepan en una línea: `ERR: RESTORE only works at the prompt` (en los demás, `... only works typed at the prompt`), y en la compilación en español los de `RESTORE`, nombre de fichero de `RESTORE`/`SAVE`, imagen corrupta y fichero no encontrado. Un dato muy largo añadido a un mensaje todavía puede partir la línea.

---

## 11. `LOAD` y el disco

```lisp
(LOAD "cas.lsp")   ; nombre entre comillas
(LOAD 'MYLIB)      ; o como símbolo, sin comillas
```

**El nombre se pasa a mayúsculas** antes de abrir: en PETSCII las mayúsculas coinciden con ASCII (`$41-$5A`), así que un nombre en mayúsculas es el nombre de directorio correcto.

**Unidad 8**, a través del KERNAL (OPEN/CHKIN/CHRIN/READST/CLRCHN). El nombre va **desnudo**, sin la convención `,S,R` de Commodore. Probado con imágenes **D64** en la unidad emulada de un C64 Ultimate. **No se ha probado con una 1541 real.** No hay imagen D81: para el C64 el formato es solo D64.

`LOAD` lee **línea a línea** (un único `CHKIN`/`CLRCHN` por línea, no por byte), acumulando hasta que los paréntesis se equilibran, y evalúa cada expresión completa, imprimiendo el resultado exactamente como el REPL. La lectura por línea bajó la carga de `CAS.LSP` de unos 13 s a unos 10 s; el IEC corre a ~1 KB/s y de ahí no baja sin otro diseño.

Tres diferencias con el REPL:

1. **Un error no detiene la carga.** Se muestra y se evalúa la siguiente expresión. Lo único que aborta es el agotamiento del heap.
2. **Dos expresiones en la misma línea son un error**, no se ignoran en silencio.
3. **`LOAD` NO es reentrante.** Un fichero cargado con `LOAD` no puede contener otro `LOAD`: da `ERR: nested LOAD`. `EVAL` sí funciona dentro de un fichero cargado.

El recolector corre durante un `LOAD`, entre expresiones, con el mismo umbral del 80 %.

---

## 12. Referencia rápida de primitivas

### Listas

| función | resultado |
|---|---|
| `(CAR l)` | primer elemento. `(CAR NIL)` es `NIL` (desde la 1.5); **`ERR: expected list`** para cualquier otro átomo |
| `(CDR l)` | resto. `(CDR NIL)` es `NIL`; mismo error para otros átomos |
| `(CONS x y)` | par nuevo. `(CONS 1 2)` imprime `(1 . 2)` |
| `(LIST ...)` | lista con los argumentos. `(LIST)` es `NIL` |
| `(APPEND a b)` | concatena; `a` se reconstruye, `b` se comparte |

### Predicados

| función | resultado |
|---|---|
| `(ATOM x)` | `T` si no es un par. `(ATOM '())` es `T` |
| `(NULL x)` | `T` solo para `NIL`. `(NULL 0)` es `NIL` |
| `(NOT x)` | `T` si es `NIL` |
| `(NUMBERP x)` | `T` para `TINT`, `TRAT` y `TFLOAT` |
| `(SYMBOLP x)` | `T` para símbolos |
| `(LISTP x)` | `T` para pares y para `NIL` |
| `(EQ x y)` | mismo símbolo o misma celda. **`(EQ 1 1)` es `NIL`** |
| `(EQUAL x y)` | misma estructura y mismo tipo exacto |

### Aritmética y comparación

| función | notas |
|---|---|
| `(+ ...)` | variádica. `(+)` es `0` |
| `(- ...)` | variádica. `(- x)` niega |
| `(* ...)` | variádica. `(*)` es `1` |
| `(/ ...)` | exacta: da un racional si no divide. `(/ x)` devuelve `x` |
| `(DIV a b)` | cociente entero truncado. Solo enteros |
| `(MOD a b)` | resto, con el signo de `a`. Solo enteros |
| `(= a b)` | valor numérico; exacta entre tipos exactos |
| `(< a b)` `(> a b)` `(<= a b)` `(>= a b)` | binarios, no variádicos |

`DIV` y `MOD` con divisor cero dan `ERR: division by zero`.

### Salida y texto

| función | notas |
|---|---|
| `(PRINT x)` | con comillas en las cadenas y salto de línea. Devuelve `x` |
| `(DISPLAY x)` | sin comillas y **sin salto de línea**. Devuelve `VOID`, que el REPL no imprime |
| `(NEWLINE)` | salto de línea, sin argumentos |
| `(SYMNAME s)` | símbolo a cadena. El resultado se trunca a 15 caracteres |
| `(STR< a b)` | orden alfabético. Acepta cadenas y símbolos |
| `(STRCAT a b)` | concatena convirtiendo a texto. Trunca a 63 |

### Aleatorios y entrada (desde la 1.5)

| función | notas |
|---|---|
| `(RANDOM n)` | entero de `0` a `n-1`; `n` debe ser entero de 1 a 2 147 483 647 (`ERR: RANDOM needs an integer > 0`). Generador xorshift32 |
| `(SEED n)` | fija la secuencia (entero; `0` se convierte en `1`). Devuelve `VOID`. La semilla inicial es 2 463 534 242; tras `(SEED 1)`, tres `(RANDOM 100)` dan 69, 89, 61 |
| `(READ)` | lee una expresión del **teclado** (prompt `? `, puede ocupar varias líneas) y la devuelve **sin evaluar**. Lee del teclado también dentro de un `LOAD`. Las líneas que solo tienen un comentario se saltan. Al acabarse la entrada: `ERR: end of input` |
| `(READ-LINE)` | lee una línea de texto libre del teclado como lista de palabras y números: separan el espacio y ``, . ; : ! ? " ( )``; de 1 a 9 dígitos (con `-` opcional) son enteros, lo demás es un símbolo en mayúsculas truncado a 15. Línea vacía: `NIL`. La línea admite hasta 500 caracteres; **pasado ese tope las teclas se ignoran sin avisar** |

### Ficheros e imágenes (desde la 1.5)

| función | notas |
|---|---|
| `(DIR)` | lista los ficheros `.LSP` y `.MLS` del disco de la unidad 8, en el orden del directorio, con sus bloques, y al final los bloques libres. Devuelve `VOID` |
| `(SAVE "F.MLS")` | escribe una **imagen** de todo el estado (heap, símbolos, cadenas, entorno global) como fichero secuencial. Tecleado solo en el prompt **recolecta basura antes**; se niega con `ERR: not enough disk space` si la imagen no cabe (el cálculo cuenta un fichero existente del mismo nombre como espacio nuevo). Dentro de una expresión o con nombre calculado guarda sin recolectar. Un fichero existente con ese nombre se sustituye. Devuelve `T` |
| `(RESTORE "F.MLS")` | sustituye todo el estado por la imagen. **Solo tecleado en el prompt**: dentro de una función, un fichero o un `LOAD` da `ERR: RESTORE only works at the prompt`. Devuelve `T` |

Los nombres se pasan a mayúsculas y pueden tener de 1 a 16 caracteres sin `, : * ? = @ "`. Ambas imprimen `Saving NOMBRE` / `Restoring NOMBRE` y `Done.` (en la compilación en español, `Guardando`, `Recuperando` y `Hecho.`).

**Formato de la imagen.** 30 + 8·celdas + 16·símbolos + 64·cadenas bytes: una cabecera de 28 bytes (`MYLS`, formato 1, versión 1.5, los límites de la compilación, celdas, símbolos y cadenas en uso, `GlobalEnv`, `T`), las celdas (8 bytes, marcas a cero), los nombres de los símbolos, las cadenas y una suma de comprobación de 16 bits. Se guardan todas las celdas entregadas, también las libres.

**`RESTORE` se valida en una sola pasada.** La cabecera se comprueba antes de tocar nada: un fichero que no es una imagen, o hecho con otros límites, da `ERR: not a valid image` y el estado actual queda intacto. Después el estado se sustituye según se lee (toda referencia debe caer dentro de la imagen) y la suma se comprueba al final; si algo falla, la memoria se reinicia como tras `(NEW)` y dice `ERR: corrupt image; memory reset`.

**Límites.** Un error de escritura a mitad de un `SAVE` deja un fichero incompleto (el anterior ya se había sustituido). La escritura de `SAVE` y el canal de errores del DOS se probaron **solo en un emulador**: no en una 1541 real ni todavía en el hardware real de un C64 Ultimate. `DIR` y `SAVE` pueden ejecutarse dentro de un `LOAD`: el cargador cierra su fichero, hace la operación, lo reabre y salta lo que ya había leído, así que cada llamada tarda más cuanto más avanzado está el fichero (un `RESTORE` ahí da su error de «solo en el prompt» y la carga continúa). Si no puede reabrirlo (se ha cambiado el disco), dice `ERR: disk error` y el resto del fichero no se evalúa.

`STRCAT` acepta cadenas, símbolos, enteros y racionales (`(STRCAT "a" 1/2)` da `"a1/2"`). **No acepta flotantes**: da `ERR: expected symbol/str`.

---

## 13. Límites de profundidad y diagnóstico

Tres recorridos consumen la pila de C, y los tres están acotados. Una pila insuficiente **corrompe memoria sin avisar**, así que estos límites no son cosméticos.

| recorrido | límite | qué lo consume |
|---|---|---|
| parser | 64 | anidamiento de paréntesis (cada nivel cuesta 2 unidades; la longitud de las listas no cuenta, desde la 1.1) |
| impresor | 32 | anidamiento de la estructura que se imprime |
| reentrada del evaluador | **6** | `(EVAL '(EVAL ...))` anidado, y `LOAD` |

La pila de C es de **4 096 bytes** (`$C000-$CFFF`). **Los costes por nivel (parser ~8 B, impresor ~82 B, evaluador 713 B) se midieron en el MEGA65 y los topes se han heredado tal cual; no se han vuelto a medir en el C64.** Lo que sí se comprobó en el C64 con la 1.0 es que el parser llegaba a su tope (55/55) y el evaluador al suyo (6/6) sin colgarse, y que el impresor llegaba a 31 de 32. En la 1.1 el tope del parser es 64 (el parser recorre las listas en un bucle, no recursivamente); se eligió por quedar ~20 % por debajo de los 80 que sobrevivieron en el MEGA65. Comprobado en el C64: `PDEEP` (32 niveles, contador 64/64) carga y devuelve 33; `PDEEP33` (33 niveles) da el error; y 32 niveles cargados desde dentro de 4 `EVAL` reentrados tampoco cuelga la máquina.

La recursión de un programa LISP **no** está en esta tabla: vive en la pila de tareas de la REU, con 4 096 entradas.

`(STATUS)` publica todo esto: ocupación del heap, símbolos (`n/512`), cadenas (`n/255`), veces que ha corrido el GC, los picos de sesión (parser, impresor, evaluador y tareas) y la velocidad de CPU. Las líneas de picos están partidas para caber en 40 columnas. Tras la batería de regresión, `CAS.LSP` y `PCAS.LSP`, en el C64:

| medida | valor |
|---|---|
| heap | 66 % |
| símbolos | 241 / 512 |
| cadenas | 70 / 255 |
| pico del parser | 18 / 64 |
| pico del impresor | 31 |
| pico del evaluador | 6 / 6 |
| pico de tareas | 128 / 4 096 |
| ejecuciones del GC | 11 |

**Todos los picos son máximos de SESIÓN**, no valores actuales, y solo `(NEW)` los reinicia. El 64/64 y el 6/6 salen de las pruebas de profundidad (`PDEEP33`, `EV5`…), que fuerzan los topes a propósito.

### Pruebas de profundidad (comportamiento esperado, medido en el C64)

| prueba | resultado |
|---|---|
| `EV1`–`EV4` | correcto |
| `EV5`–`EV7`, `EDEEP`, `WORST` | `ERR: eval nested too deeply` |
| `PDEEP33` | `ERR: expression too deeply nested` |
| `PRDEEP` | correcto, pico del impresor 31/32 |
| `CLEANSTRESS` | correcto |
| `GUARD.LSP` | correcto (los cinco casos de `EVAL` profundo dan error y no se cuelga) |

Por `LOAD`, `EVn` gasta n+2 niveles de reentrada del evaluador, de ahí que `EV5` ya falle con el tope en 6.

**Queda un caso combinado sin medir.** Los límites se midieron cada uno por separado. Imprimir una estructura muy anidada desde dentro de `EVAL`s muy anidados suma los dos costes, y la suma podría superar los 4 096 B aunque ninguno exceda su tope. **No se ha medido en el C64.** Ningún programa real se ha acercado a eso.

Tampoco se ha medido el techo real de la pila hardware de 256 B del 6502 con el tope del parser subido.

---

## 14. Velocidad y el comando `TURBO`

El C64 corre a 1 MHz. En un **C64 Ultimate** la CPU se puede acelerar hasta 64 MHz. MyLISP64 mide la velocidad de CPU al arrancar y la muestra en la pantalla de inicio (`CPU: n MHz`), y `(STATUS)` la repite.

### La medida de velocidad

Un bucle cuenta vueltas durante 6 jiffies (~0,1 s) y divide por una base de 1 MHz. **Esa base (`BASE_1MHZ` = 1159) es un valor derivado, no una constante documentada**: salió de la medida de una sonda y de ajustar el programa para que mostrara 64 al ir a 64 MHz. Se ha comprobado que muestra 1, 24 y 64 MHz donde corresponde. Es una estimación de velocidad relativa, no un cronómetro; no distingue PAL de NTSC.

### El comando `TURBO`

`TURBO` actúa según el modo de turbo que tenga configurado el C64 Ultimate en su menú:

| modo del menú | qué hace `TURBO` | medido |
|---|---|---|
| Manual | nada: el programa no puede cambiar la velocidad, la fija el menú. `TURBO` lo avisa | `$D030` y `$D031` leen `$FF` |
| Turbo Enable Bit | `$D030` ← 1 (si no sube, `$D031` índice 15) | ×63 |
| U64 Turbo Registers | `$D07A` ← 0, luego `$D031` ← índice 15 (bit 7 a 0) | ×63,7 |

En el modo Registers, escribir `$D031` sola, en frío, **no** cambia la velocidad: hay que escribir antes `$D07A`. Se **deja la velocidad como esté al salir**: no se restaura. No se usa el bit 7 de `$D031` (desactiva los *badlines*, ~+6 %), por decisión de diseño.

La documentación de la 1541 Ultimate (`config/turbo_mode`) no dice cuál es el estado tras el reset ni si el menú se aplica sin escrituras de software; las recetas anteriores son lo **medido** en la máquina de pruebas, no lo documentado. Los índices de velocidad observados siguen la tabla del modelo U64 Elite-II (15 → 64 MHz); no se ha verificado en otros modelos.

### Tiempos medidos

Todos en un C64 Ultimate:

| prueba | 1 MHz | 64 MHz (modo Manual) |
|---|---|---|
| `REGRESS.LSP` | ~53 s | — |
| `PCAS.LSP` | ~25 min | **1 min 8 s** |
| prueba de cálculo puro (`PERFIL.LSP`) | ~4 min | ~10 s |

En `REGRESS.LSP` a 1 MHz, con la compilación de diagnóstico (`make PERFIL=1`): disco 2-5 %, evaluación ≈50 %, análisis sintáctico ≈30 %, impresión ≈9 %, GC 0 (no llegó a correr). El acceso a la REU es DMA y el coste dominante es el número de transferencias por celda: `REGRESS.LSP` hace unas 16 000 lecturas y 4 200 escrituras de celda. Contado con ese banco de pruebas en PC con el mismo código y coincide con lo medido.

> Un error de interpretación durante las pruebas hizo creer que el DMA de la REU no escalaba con el turbo. Era que el modo "Turbo Registers" no estaba acelerando de verdad. Con el turbo efectivo, la REU no es el cuello de botella a 64 MHz.

---

## 15. Notas de programación

### Símbolos frente a cadenas

| | símbolo | cadena |
|---|---|---|
| longitud máxima | 15 | 63 |
| tabla | 512 entradas | 255 entradas |
| el GC | **nunca los libera** | los libera y compacta |
| se autoevalúa a | su valor (o un error) | sí misma |

**Regla práctica:** símbolos para etiquetas, nombres de prueba e identificadores. Cadenas solo para texto de más de 15 caracteres o destinado a `LOAD`.

El error clásico es usar cadenas como etiquetas de prueba:

```lisp
(CHECK "sum test" (+ 1 2) 3)   ; MAL: cada llamada gasta una entrada de la tabla de cadenas
(CHECK 'sum-test  (+ 1 2) 3)   ; BIEN
```

### `DISPLAY` frente a `PRINT`

| | `PRINT` | `DISPLAY` |
|---|---|---|
| cadenas | con comillas | sin comillas |
| salto de línea | siempre | nunca |
| valor devuelto | el valor (visible en el REPL) | `VOID` |
| para | depurar, ver el tipo exacto | salida al usuario |

```lisp
(DISPLAY "result: ") (DISPLAY (+ 2 3)) (NEWLINE)   ; result: 5
```

### Recursión profunda

Es barata: no consume pila de CPU. El límite real es el heap (y 4 096 tareas).

```lisp
(DEFUN count (n) (IF (= n 0) 0 (+ 1 (count (- n 1)))))
(count 500)   ; sin problema
```

Lo caro es acumular estructura: 32 768 celdas se acaban antes de lo que parece si cada nivel construye listas. **Ojo con la velocidad a 1 MHz**: cada celda es una transferencia DMA, y programas grandes como `PCAS.LSP` tardan decenas de minutos; usa `TURBO` en un C64 Ultimate si lo tienes.

### Ordenar símbolos

```lisp
(STR< 'ALFA 'BETA)   ; -> T   directamente, sin crear la cadena intermedia
```

`STR<` acepta símbolos, así que pasar por `SYMNAME` solo gasta una entrada de la tabla de cadenas.

---

## 16. Notas para quien toque el código

**Compilación.** `make` en `SOURCE/` con Calypsi 5.18 (`--target=c64`) y Python 3; desde la 1.5 el enlazador escribe dos ficheros raw (`mylisp64.raw` para `$0801-$9FFF` y `programHi.raw` para `$A000-$B4FF`, la memoria `programHi` de `c64-mylisp64.scm`) y `unir_prg.py` los une en el PRG, porque el formato de salida `prg` no admite dos áreas de programa. El código del módulo de ficheros va a esa segunda área con `#pragma clang section text="code_io"`. `make IDIOMA=es` para los mensajes en español. `make PERFIL=1` añade contadores de diagnóstico (jiffies de disco, GC y REU) que no entran en la compilación normal. Las rutas de acceso a celda están en ensamblador (`reu_celda.s`) porque con `-O2` el *cross call* de Calypsi convierte los desplazamientos en `JSR` y las hace inservibles.

**Un banco de pruebas en PC no ve el compilador ni el hardware.** Durante el desarrollo se usó (compilando con gcc y la REU simulada como un array) para validar la lógica; esa simulación no forma parte del código publicado. Para lo que dependa de `cc6502` o del C64, el único juez es VICE o la máquina real.

**La ROM de BASIC se desactiva** durante la sesión (`$01` = `$36`). Se restaura antes del `return` final de `main()`; `BYE` devuelve a BASIC. Todo lo que está por encima de `$A000` (el código del módulo y los búferes) solo vale mientras esté fuera, así que nada de lo que se ejecuta tras ese `return` (biblioteca de C, `exit()`, sus variables) puede vivir ahí. RUN/STOP+RESTORE se probó con BASIC fuera y funciona.

**Sin REU el intérprete no arranca**: lo detecta, lo dice y vuelve a BASIC (probado).

**Sin probar:** una 1541 real; una REU que no sea de 512 KB o más (el mínimo exigido es 512 KB); el caso combinado de pila (§13).
