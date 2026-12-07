#ifndef RACIONAL_H
#define RACIONAL_H

#include "heap_ops.h"

/* =========================================================================
 * MyLISP64 - Aritmetica exacta con racionales
 * =========================================================================
 *
 * POR QUE EXISTE
 * -----------------------------------------------------------------------
 * El tag TRAT y los literales como 1/3 no bastan: si EsNumerico() fuera
 * solo `TINT || TFLOAT`, un racional quedaria FUERA de las cuatro
 * operaciones y de los cinco comparadores (se podria escribir, guardar,
 * imprimir y comparar con EQUAL, y nada mas: `(+ 1/3 1/3)` daria "se
 * esperaba entero" y `(/ 1 3)` daria 0). Este modulo hace que
 * `(/ 1 3)` sea 1/3 y que la fraccion se reduzca por el MCD.
 *
 * EL MODELO
 * -----------------------------------------------------------------------
 * Un valor exacto es SIEMPRE un par (num, den) con den > 0. Un entero es
 * el caso den == 1, no un tipo aparte: eso hace que la mezcla de enteros
 * y racionales no necesite ni un solo caso especial en la aritmetica.
 *
 * Toda operacion devuelve el resultado NORMALIZADO: reducido por el MCD,
 * con el signo en el numerador, y colapsado a TINT cuando den == 1. Esa
 * es la razon de que `(EQUAL 1/2 2/4)` de T y de que `(EQUAL (+ 1/2 1/2) 1)`
 * tambien: hay UNA sola representacion de cada valor, asi que la igualdad
 * estructural que ya existia sigue valiendo sin tocarla.
 *
 * DESBORDAMIENTO
 * -----------------------------------------------------------------------
 * Los racionales desbordan MUCHISIMO antes que los enteros: sumar dos
 * fracciones multiplica denominadores, y en Calypsi `long` son 32 bits.
 * Cada operacion devuelve 0 si el resultado no cabe, y el llamante
 * levanta `ERR: desbordamiento` -- y se aplica tambien
 * a la aritmetica entera.
 *
 * Un CAS que devuelve un numero incorrecto sin avisar es el peor modo de
 * fallo posible.
 * ========================================================================= */

typedef struct {
    long num;
    long den;   /* SIEMPRE > 0 tras normalizar */
} Racional;

/* El mayor entero representable. El lexer ya rechaza literales por encima
 * (LEXERR_INT_OVERFLOW), asi que -2147483648 nunca entra por ahi y no hay
 * que tratar el caso asimetrico del complemento a dos. */
#define RACIONAL_MAXLONG 2147483647L

/* --- Enteros con deteccion de desbordamiento ---------------------------
 * Devuelven 1 si el resultado cabe (y lo dejan en *r), 0 si no.
 * La multiplicacion usa un camino rapido: si ambos operandos caben en
 * 15 bits el producto cabe seguro (46340^2 = 2 147 395 600 < MAXLONG) y
 * no hace falta la division de comprobacion, que en un 6502 es cara. */
int entero_sumar(long a, long b, long *r);
int entero_restar(long a, long b, long *r);
int entero_multiplicar(long a, long b, long *r);

/* --- Racionales --------------------------------------------------------
 * Todas devuelven 1 si el resultado cabe, 0 si desbordo. La division
 * devuelve 0 TAMBIEN si el divisor es cero: quien llama distingue los dos
 * casos mirando el divisor antes, porque los mensajes son distintos. */
int racional_sumar(const Racional *a, const Racional *b, Racional *r);
int racional_restar(const Racional *a, const Racional *b, Racional *r);
int racional_multiplicar(const Racional *a, const Racional *b, Racional *r);
int racional_dividir(const Racional *a, const Racional *b, Racional *r);

/* Compara a con b sin pasar por coma flotante. Deja -1, 0 o 1 en *signo.
 * Devuelve 0 si el producto cruzado desborda -- no se cae a float en
 * silencio a proposito: un comparador que a veces es exacto y a veces no
 * es peor que uno que avisa. */
int racional_comparar(const Racional *a, const Racional *b, int *signo);

/* Normaliza en el sitio: reduce por el MCD y pone el signo en el
 * numerador. No falla nunca (reducir solo puede achicar). */
void racional_normalizar(Racional *r);

/* --- Puente con el heap ------------------------------------------------ */

/* Lee una celda TINT o TRAT a un Racional. Devuelve 0 para cualquier otro
 * tag, TFLOAT incluido: el flotante NO es un valor exacto y mezclarlo aqui
 * seria justo la promocion silenciosa que MyLISP no hace. */
int racional_de_celda(CellIdx c, Racional *r);

/* Crea la celda de un valor exacto: normaliza, y devuelve un TINT si el
 * denominador queda en 1. Es la UNICA forma correcta de construir un
 * racional -- MakeRat() de heap_ops.c es el constructor crudo y no
 * normaliza nada. */
CellIdx racional_a_celda(const Racional *r);
CellIdx MakeRacional(long n, long d);

/* Valor aproximado, solo para cuando la operacion ya se sabe flotante. */
float racional_como_float(const Racional *r);

#endif
