#ifndef EVAL_ITERATIVO_H
#define EVAL_ITERATIVO_H

#include "heap_ops.h"

/* Evaluador iterativo: evalua SIN recursion de C -- toda la
   "profundidad" vive en la pila de tareas (pila_tareas.h, en la REU),
   no en la pila de C. */
CellIdx EvalIterativo(CellIdx exprInicial, CellIdx envInicial);

/* Invalida la cache de simbolos especiales (ver Simbolo() en
   eval_iterativo.c) -- necesario cada vez que se reinterna todo desde
   cero (NEW), porque los indices de simbolo pueden cambiar y la cache
   seguiria devolviendo los viejos, ya invalidos. */
void EvalIterativoReset(void);

/* -------------------------------------------------------------------
 * GUARD DE PROFUNDIDAD DE REENTRADA
 * -------------------------------------------------------------------
 * EvalIterativo() no consume pila de C por nivel de LISP: para eso
 * existe la pila de tareas en la REU. Pero SI se puede reentrar a si
 * misma, y entonces cada reentrada cuesta un marco de C entero. Hay dos
 * caminos, los dos reales:
 *
 *   1. El builtin (EVAL x). AplicarBuiltin() llama a Eval(), que es
 *      EvalIterativo(). Como el argumento llega ya evaluado, la
 *      profundidad la fija el DATO, no el texto del programa:
 *      (EVAL '(EVAL '(EVAL ...))) anida tanto como el usuario quiera.
 *   2. DoLoad(), que evalua las expresiones del fichero llamando a
 *      Eval(). Aporta UN nivel como mucho -- el LOAD anidado ya lo
 *      corta la bandera 'cargando' de load.c.
 *
 * Era la unica ruta de recursion sin acotar: el parser
 * (PROFUNDIDAD_MAXIMA) y el printer (PROFUNDIDAD_MAXIMA_PRINT) tienen el
 * suyo, el marcado del GC es iterativo con pila en la REU y EQUAL usa
 * EQSTACK. Y el manual de Calypsi avisa de que una pila insuficiente
 * "corrompe otros datos" SIN dar error: el modo de fallo no es un
 * mensaje, es basura silenciosa.
 *
 * La asimetria manda: pasarse por abajo da un mensaje de error visible y
 * recuperable; pasarse por arriba da corrupcion silenciosa de memoria.
 * Ante la duda, bajo.
 *
 * El tope efectivo es la VARIABLE EvalTope y no la constante, asi que se
 * puede cambiar sin recompilar. (STATUS) publica el pico alcanzado, asi
 * que si alguna vez sale "eval 6/6" hay dato para decidir.
 *
 * ORIGEN DEL 6 (medido en MEGA65 con Xemu, no re-medido en el C64):
 * cada nivel de reentrada costaba 713 bytes de cstack EXACTOS (cinco
 * puntos, recta perfecta):
 *
 *     usados = 713 x profundidad - 1181
 *
 *     profundidad 3   958 B   23%   (uso real con REGRESS)
 *     profundidad 6  3097 B   76%   <- este tope
 *     profundidad 7  3810 B   93%   (el maximo que todavia cabe)
 *     profundidad 8  4523 B  110%   -> DESBORDA
 *
 * El cstack es de 4096 bytes tambien en el C64, pero la cifra de 713
 * depende del codigo generado y no debe darse por valida aqui sin
 * medirla. El modo de fallo es el peor posible: un desbordamiento de
 * cstack reescribe datos o programa sin dar ningun error.
 *
 * Por que 6 y no 7, que es el maximo que cabe en esa medicion: los 999
 * bytes que sobran a profundidad 6 son el colchon del CASO COMBINADO no
 * medido -- imprimir una estructura profunda desde dentro de un eval
 * profundo. El printer cuesta ~82 bytes por nivel y su tope de 32 le
 * permite ~2900 el solo.
 *
 * RIESGO ABIERTO: los 713 se midieron por el camino del builtin EVAL. La
 * reentrada por LOAD arrastra ademas los buferes de fichero y puede
 * costar mas por nivel; esa serie no esta medida. */
#define PROFUNDIDAD_EVAL_MAXIMA 6

/* Tope efectivo, calibrable en caliente. Cuesta dos bytes. */
extern int EvalTope;

/* Diagnostico: reentradas simultaneas maximas vistas desde el ultimo
 * EvalIterativoReset(). Lo publica (STATUS) para poder calibrar
 * EvalTope con un numero medido en vez de a ojo. */
extern int EvalProfundidadMaxima;

#endif